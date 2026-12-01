#include "game/Game.h"
#include "core/Audio.h"
#include "core/Input.h"
#include "core/Time.h"
#include "ui/Text.h"
#include "world/MapGen.h"
#include "world/TextureGen.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

namespace
{

const char* kWorldVert = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec4 aColor;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vFragPos;
out vec3 vNormal;
out vec2 vTexCoord;
out vec4 vColor;

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vFragPos = worldPos.xyz;
    vNormal = mat3(uModel) * aNormal;
    vTexCoord = aTexCoord;
    vColor = aColor;
    gl_Position = uProjection * uView * worldPos;
}
)";

const char* kWorldFrag = R"(
#version 330 core
in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoord;
in vec4 vColor;

uniform sampler2D uTexture;
uniform int uUseTexture;
uniform float uEmissive;
uniform vec3 uViewPos;
uniform vec3 uLightDir;

uniform int uNumPointLights;
uniform vec3 uPointLightPos[24];
uniform vec3 uPointLightColor[24];
uniform float uPointLightRadius[24];

uniform vec3 uSunColor;
uniform vec3 uAmbientColor;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogSpan;

out vec4 FragColor;

void main()
{
    if (uEmissive > 0.6)
    {
        vec4 col = (uUseTexture == 1) ? texture(uTexture, vTexCoord) : vColor;
        FragColor = col;
        return;
    }

    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(uLightDir);

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 lighting = uAmbientColor + uSunColor * (diff * 0.72);

    for (int i = 0; i < uNumPointLights; ++i)
    {
        vec3 toLight = uPointLightPos[i] - vFragPos;
        float d = length(toLight);
        float rad = uPointLightRadius[i];
        if (d < rad && d > 0.001)
        {
            float atten = 1.0 - (d / rad);
            atten = atten * atten;
            float pDiff = max(dot(norm, toLight / d), 0.0) * 0.7 + 0.3;
            lighting += uPointLightColor[i] * (atten * pDiff * 0.85);
        }
    }

    vec3 viewDir = normalize(uViewPos - vFragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 16.0);
    vec3 specular = uSunColor * (spec * 0.18);

    vec4 baseColor = (uUseTexture == 1) ? (texture(uTexture, vTexCoord) * vColor) : vColor;

    vec3 finalRgb = baseColor.rgb * lighting + specular + baseColor.rgb * uEmissive;

    float dist = length(uViewPos - vFragPos);
    float fogFactor = clamp((dist - uFogStart) / max(1.0, uFogSpan), 0.0, 0.66);

    FragColor = vec4(mix(finalRgb, uFogColor, fogFactor), baseColor.a);
}
)";

const char* kEntityVert = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec4 aColor;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vFragPos;
out vec3 vNormal;
out vec2 vTexCoord;
out vec4 vColor;

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vFragPos = worldPos.xyz;
    vNormal = normalize(mat3(uModel) * aNormal);
    vTexCoord = aTexCoord;
    vColor = aColor;
    gl_Position = uProjection * uView * worldPos;
}
)";

const char* kEntityFrag = R"(
#version 330 core
in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoord;
in vec4 vColor;

uniform int uUseTexture;
uniform float uEmissive;
uniform vec3 uViewPos;
uniform vec3 uLightDir;
uniform vec3 uSunColor;
uniform vec3 uAmbientColor;

out vec4 FragColor;

void main()
{
    if (uEmissive >= 0.95)
    {
        FragColor = vColor;
        return;
    }

    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(uLightDir);

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 lighting = uAmbientColor + uSunColor * (diff * 0.65);

    vec3 viewDir = normalize(uViewPos - vFragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = uSunColor * (spec * 0.32);

    vec3 finalRgb = vColor.rgb * lighting + specular + vColor.rgb * uEmissive;
    FragColor = vec4(finalRgb, vColor.a);
}
)";

} // namespace

Game::Game()
{
}

Game::~Game()
{
    Enemy::shutdownSharedMeshes();
    Audio::shutdown();
}

bool Game::init()
{
    if (!mWindow.init(1280, 720, "FPS Shooter"))
    {
        return false;
    }

    Input::init(mWindow.getHandle());
    Time::init();
    Audio::init();
    mHighScores.load();

    if (!mWorldShader.loadFromSource(kWorldVert, kWorldFrag))
    {
        std::cerr << "Failed to compile world shader\n";
        return false;
    }
    if (!mEntityShader.loadFromSource(kEntityVert, kEntityFrag))
    {
        std::cerr << "Failed to compile entity shader\n";
        return false;
    }

    if (!mRenderer2D.init())
    {
        std::cerr << "Failed to initialize 2D renderer\n";
        return false;
    }
    Text::init();

    mPlayer.init();
    Enemy::initSharedMeshes();
    TextureManager::get().init();

    loadMap(mCurrentMapId);

    return true;
}

void Game::loadMap(MapId id)
{
    mCurrentMapId = id;
    MapGen::generate(mMap, mCurrentMapId);
    mMapRenderer.build(mMap);

    mPlayer.reset(mMap.getPlayerSpawn());
    mEnemyManager.reset(mMap, mDifficulty, 6);
    mPickups.clear();
    mParticles.clear();
    mTracers.clear();
    mDecals.clear();
    mScreenFX.reset();
    mMatchTimer = 0.0f;
}

void Game::run()
{
    while (!mWindow.shouldClose())
    {
        Time::update();
        float dt = Time::getDeltaTime();

        Input::newFrame();
        mWindow.pollEvents();

        update(dt);
        render();

        mWindow.swapBuffers();
    }
}

void Game::handlePlayerShooting()
{
    Weapon* weapon = mPlayer.getActiveWeapon();
    if (!weapon) return;

    bool trigger = weapon->getDef().isAutomatic ?
                   Input::isMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT) :
                   Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);

    if (trigger && weapon->canShoot())
    {
        weapon->shoot();
        mScreenFX.addScreenShake(weapon->getDef().recoilKick * 0.10f);

        Camera& cam = mPlayer.getCamera();
        glm::vec3 origin = cam.getEyePosition();
        glm::vec3 fwd = cam.getForward();

        float spread = weapon->getDef().spread;
        if (mPlayer.isMoving())    spread *= 2.0f;
        if (!mPlayer.isGrounded()) spread *= 3.2f;
        if (mPlayer.isCrouching()) spread *= 0.60f;
        if (mPlayer.isADS())       spread *= 0.60f;

        fwd += cam.getRight() * Math::randomFloat(-spread, spread);
        fwd += cam.getUp() * Math::randomFloat(-spread, spread);
        fwd = glm::normalize(fwd);

        glm::vec3 muzzle = origin + cam.getForward() * 0.55f + cam.getRight() * (mPlayer.isADS() ? 0.08f : 0.22f) - cam.getUp() * 0.16f;

        constexpr float kMaxRange = 150.0f;
        glm::vec3 wallHitPoint(0.0f);
        glm::vec3 wallHitNormal(0.0f, 1.0f, 0.0f);
        float wallDist = kMaxRange;
        bool hitWall = mMap.raycast(origin, fwd, kMaxRange, wallHitPoint, wallHitNormal, &wallDist);

        float enemyDist = wallDist;
        glm::vec3 hitPoint = hitWall ? wallHitPoint : (origin + fwd * kMaxRange);
        bool headshot = false;
        bool hitShield = false;
        EnemyType killedType = EnemyType::Scout;
        bool killed = false;

        float falloff = (weapon->getType() == WeaponType::Spectre) ? 0.72f : 0.85f;
        bool hitEnemy = mEnemyManager.checkRayHit(
            origin, fwd, wallDist,
            weapon->getDef().damageBody, weapon->getDef().damageHead, falloff,
            enemyDist, hitPoint, headshot, hitShield, killedType, killed
        );

        if (hitEnemy)
        {
            mScreenFX.triggerHitMarker(headshot);
            Audio::play(headshot ? SoundEffect::HeadshotDink : SoundEffect::HitMarker, headshot ? 0.90f : 0.65f);

            mParticles.spawn(hitPoint, -fwd, hitShield ? 0 : 1, headshot ? 12 : 6);

            if (killed)
            {
                mPlayer.addKill(headshot);
                Audio::play(SoundEffect::KillChime, 0.85f);

                mPlayer.heal(30);
                mPlayer.addAmmo(30);

                mParticles.spawnEliminationBurst(mPlayer.getPosition(), glm::vec4(0.2f, 0.95f, 0.4f, 1.0f), 15);

                const char* typeNames[] = {"SCOUT", "ENFORCER", "SENTINEL", "SNIPER"};
                std::string kName = typeNames[static_cast<int>(killedType)];
                mScreenFX.triggerKillNotification(kName + " DEFEATED (+HP & +AMMO REFILLED)", headshot);

                if (mPlayer.getKills() >= mTargetKills)
                {
                    mLastSummary = mHighScores.submitVictory(
                        mCurrentMapId, mDifficulty, mMatchTimer,
                        mPlayer.getKills(), mPlayer.getHeadshotKills()
                    );
                    if (mLastSummary.isNewBestTime || mLastSummary.isNewHighScore)
                    {
                        Audio::play(SoundEffect::NewRecord, 0.95f);
                    }
                    mState = GameState::Victory;
                    mWindow.setCursorCaptured(false);
                }
            }
        }
        else if (hitWall)
        {
            hitPoint = wallHitPoint;
            mParticles.spawn(hitPoint, wallHitNormal, 1, 5);
            mParticles.spawn(hitPoint, wallHitNormal, 2, 2);
            mDecals.addDecal(hitPoint, wallHitNormal, 0.08f);
        }

        glm::vec4 tracerColor(0.0f, 0.95f, 0.95f, 1.0f);
        mTracers.addTracer(muzzle, hitPoint, tracerColor, 0.04f, 0.16f);
    }
}

void Game::update(float dt)
{
    if (Input::isKeyPressed(GLFW_KEY_V))
    {
        Audio::toggleMute();
    }

    GameState prevState = mState;
    MapId prevMap = mCurrentMapId;
    Difficulty prevDiff = mDifficulty;

    mMenu.update(dt, mState, mCurrentMapId, mDifficulty, mPlayer);

    // Changing map or difficulty starts a fresh fair timed run
    if (mCurrentMapId != prevMap || mDifficulty != prevDiff)
    {
        mEnemyManager.setDifficulty(mDifficulty);
        loadMap(mCurrentMapId);
    }

    if (prevState != mState)
    {
        if (mState == GameState::Playing)
        {
            mWindow.setCursorCaptured(true);
            if (prevState == GameState::MainMenu || prevState == GameState::GameOver || prevState == GameState::Victory)
            {
                loadMap(mCurrentMapId);
            }
        }
        else
        {
            mWindow.setCursorCaptured(false);
        }
    }

    if (mState == GameState::Playing)
    {
        mMatchTimer += dt;

        mPlayer.update(dt, mMap);

        // Spawn dropped magazine particle in world space when reload ejects mag
        if (Weapon* w = mPlayer.getActiveWeapon(); w && w->consumeMagEjected())
        {
            const Camera& cam = mPlayer.getCamera();
            glm::vec3 magPos = cam.getEyePosition() + cam.getForward() * 0.42f + cam.getRight() * 0.14f - cam.getUp() * 0.26f;
            mParticles.spawn(magPos, -cam.getUp(), 3, 2);
        }

        glm::vec3 warpFrom(0.0f), warpTo(0.0f);
        if (mPlayer.updateTeleporters(dt, mMap, warpFrom, warpTo))
        {
            mParticles.spawnEliminationBurst(warpFrom, glm::vec4(0.05f, 0.95f, 0.95f, 1.0f), 20);
            mParticles.spawnEliminationBurst(warpTo,   glm::vec4(0.05f, 0.95f, 0.95f, 1.0f), 20);
            mScreenFX.triggerKillNotification("TELEPORTER WARP!", false);
        }

        handlePlayerShooting();

        mEnemyManager.update(dt, mPlayer, mMap, mParticles, mTracers, mPickups);

        float attackerAngle = 0.0f;
        float hitIntensity = 0.0f;
        if (mPlayer.consumeRecentHit(attackerAngle, hitIntensity))
        {
            mScreenFX.triggerDamageFlash(hitIntensity);
            mScreenFX.addDamageIndicator(attackerAngle);
            mScreenFX.addScreenShake(hitIntensity * 0.45f);
        }

        if (!mPlayer.isAlive())
        {
            mLastSummary = mHighScores.makeDefeatSummary(
                mCurrentMapId, mDifficulty, mMatchTimer,
                mPlayer.getKills(), mPlayer.getHeadshotKills()
            );
            mState = GameState::GameOver;
            mWindow.setCursorCaptured(false);
        }

        for (auto it = mPickups.begin(); it != mPickups.end();)
        {
            it->update(dt);
            if (it->checkCollection(mPlayer.getPosition()))
            {
                it->markCollected();
                Audio::play(SoundEffect::Pickup, 0.75f);

                if (it->getType() == PickupType::Health)
                {
                    mPlayer.heal(25);
                    mParticles.spawnEliminationBurst(mPlayer.getPosition(), glm::vec4(0.2f, 0.95f, 0.3f, 1.0f), 12);
                }
                else if (it->getType() == PickupType::Shield)
                {
                    mPlayer.restoreShield(25);
                    mParticles.spawnEliminationBurst(mPlayer.getPosition(), glm::vec4(0.1f, 0.6f, 0.95f, 1.0f), 12);
                }
                else
                {
                    mPlayer.addAmmo(30);
                    mParticles.spawnEliminationBurst(mPlayer.getPosition(), glm::vec4(0.95f, 0.8f, 0.1f, 1.0f), 12);
                }
                it = mPickups.erase(it);
            }
            else
            {
                ++it;
            }
        }

        mParticles.update(dt);
        mTracers.update(dt);
        mDecals.update(dt);
        mScreenFX.update(dt);

        mPlayer.getCamera().setShakeOffset(mScreenFX.getShakeOffset());
    }
}

void Game::render()
{
    int width = mWindow.getWidth();
    int height = mWindow.getHeight();
    float aspect = mWindow.getAspect();

    const MapAtmosphere& atmo = mMapRenderer.getAtmosphere();
    glClearColor(atmo.fogColor.r, atmo.fogColor.g, atmo.fogColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    Camera& cam = mPlayer.getCamera();
    glm::mat4 proj = cam.getProjectionMatrix(aspect);
    glm::mat4 view = cam.getViewMatrix();
    glm::vec3 eye = cam.getEyePosition();
    glm::vec3 lightDir = atmo.sunDir;

    mWorldShader.use();
    mWorldShader.setMat4("uProjection", proj);
    mWorldShader.setMat4("uView", view);
    mMapRenderer.renderSky(mWorldShader, eye);

    mWorldShader.setMat4("uModel", glm::mat4(1.0f));
    mWorldShader.setVec3("uViewPos", eye);
    mWorldShader.setVec3("uLightDir", lightDir);
    mWorldShader.setVec3("uSunColor", atmo.sunColor);
    mWorldShader.setVec3("uAmbientColor", atmo.ambientColor);
    mWorldShader.setVec3("uFogColor", atmo.fogColor);
    mWorldShader.setFloat("uFogStart", atmo.fogStart);
    mWorldShader.setFloat("uFogSpan", atmo.fogSpan);

    mMapRenderer.render(mWorldShader, mMap);

    mDecals.render(mWorldShader);

    mEntityShader.use();
    mEntityShader.setMat4("uProjection", proj);
    mEntityShader.setMat4("uView", view);
    mEntityShader.setVec3("uViewPos", eye);
    mEntityShader.setVec3("uLightDir", lightDir);
    mEntityShader.setVec3("uSunColor", atmo.sunColor);
    mEntityShader.setVec3("uAmbientColor", atmo.ambientColor);

    mEnemyManager.render(mEntityShader);

    for (const auto& pickup : mPickups)
    {
        pickup.render(mEntityShader);
    }

    mTracers.render(mEntityShader, eye);
    mParticles.render(mEntityShader, eye);

    if (mState == GameState::Playing || mState == GameState::BuyMenu)
    {
        const Weapon* weapon = mPlayer.getActiveWeapon();
        if (weapon)
        {
            weapon->renderViewmodel(mEntityShader, eye, cam.getForward(), cam.getRight(), cam.getUp(),
                                    aspect, mPlayer.getADSAmount());
        }
    }

    mRenderer2D.begin(width, height);

    if (mState == GameState::Playing)
    {
        mHUD.render(mRenderer2D, width, height, mPlayer, mEnemyManager, mMap, mScreenFX,
                    mTargetKills, mMatchTimer, mDifficulty,
                    mHighScores.getRecord(mCurrentMapId, mDifficulty), proj * view);
    }
    else
    {
        mMenu.render(mRenderer2D, width, height, mState, mCurrentMapId, mDifficulty,
                     mPlayer, mTargetKills, mHighScores, mLastSummary);
    }

    mRenderer2D.end();
}
