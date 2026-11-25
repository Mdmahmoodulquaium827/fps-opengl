#include "game/Game.h"
#include "core/Input.h"
#include "core/Time.h"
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
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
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

out vec4 FragColor;

void main()
{
    // Emissive or sky rendering
    if (uEmissive > 0.6)
    {
        vec4 col = (uUseTexture == 1) ? texture(uTexture, vTexCoord) : vColor;
        FragColor = col;
        return;
    }

    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(uLightDir);

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 sunColor = vec3(1.0, 0.98, 0.90);
    vec3 ambient = vec3(0.35, 0.38, 0.44);
    vec3 lighting = ambient + sunColor * (diff * 0.72);

    vec3 viewDir = normalize(uViewPos - vFragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 16.0);
    vec3 specular = sunColor * (spec * 0.20);

    vec4 texColor = (uUseTexture == 1) ? texture(uTexture, vTexCoord) : vColor;

    vec3 finalRgb = texColor.rgb * lighting + specular + texColor.rgb * uEmissive;

    // Atmospheric distance fog to match sky
    float dist = length(uViewPos - vFragPos);
    float fogFactor = clamp((dist - 30.0) / 50.0, 0.0, 0.70);
    vec3 fogColor = vec3(0.68, 0.78, 0.88);

    FragColor = vec4(mix(finalRgb, fogColor, fogFactor), texColor.a);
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
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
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

out vec4 FragColor;

void main()
{
    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(uLightDir);

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 sunColor = vec3(1.0, 0.98, 0.92);
    vec3 ambient = vec3(0.35, 0.38, 0.45);
    vec3 lighting = ambient + sunColor * (diff * 0.65);

    vec3 viewDir = normalize(uViewPos - vFragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = sunColor * (spec * 0.35);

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
}

bool Game::init()
{
    // Window title renamed to "FPS Shooter"
    if (!mWindow.init(1280, 720, "FPS Shooter"))
    {
        return false;
    }

    Input::init(mWindow.getHandle());
    Time::init();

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
    if (!mViewmodelShader.loadFromSource(kEntityVert, kEntityFrag))
    {
        std::cerr << "Failed to compile viewmodel shader\n";
        return false;
    }

    if (!mRenderer2D.init())
    {
        std::cerr << "Failed to initialize 2D renderer\n";
        return false;
    }
    mPlayer.init();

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
        mScreenFX.addScreenShake(weapon->getDef().recoilKick * 0.12f);

        Camera& cam = mPlayer.getCamera();
        glm::vec3 origin = cam.getEyePosition();
        glm::vec3 fwd = cam.getForward();

        float spread = weapon->getDef().spread;
        if (mPlayer.isMoving()) spread *= 2.2f;
        if (!mPlayer.isGrounded()) spread *= 3.5f;

        fwd += cam.getRight() * Math::randomFloat(-spread, spread);
        fwd += cam.getUp() * Math::randomFloat(-spread, spread);
        fwd = glm::normalize(fwd);

        glm::vec3 muzzle = origin + cam.getForward() * 0.6f + cam.getRight() * 0.22f - cam.getUp() * 0.18f;

        float hitDist = 200.0f;
        glm::vec3 hitPoint = origin + fwd * hitDist;
        bool headshot = false;
        EnemyType killedType;
        bool killed = false;

        int dmg = headshot ? weapon->getDef().damageHead : weapon->getDef().damageBody;
        bool hitEnemy = mEnemyManager.checkRayHit(origin, fwd, 150.0f, dmg, hitDist, hitPoint, headshot, killedType, killed);

        if (hitEnemy)
        {
            mScreenFX.triggerHitMarker(headshot);
            mParticles.spawn(hitPoint, -fwd, 0, headshot ? 12 : 6);

            if (killed)
            {
                mPlayer.addKill();

                // AUTOMATIC HEALTH & AMMO REFILL UPON ENEMY DEFEAT!
                mPlayer.heal(30);
                mPlayer.addAmmo(30);

                // Healing sparkle effect around player
                mParticles.spawnEliminationBurst(mPlayer.getPosition(), glm::vec4(0.2f, 0.95f, 0.4f, 1.0f), 15);

                const char* typeNames[] = {"SCOUT", "ENFORCER", "SENTINEL", "SNIPER"};
                std::string kName = typeNames[static_cast<int>(killedType)];
                mScreenFX.triggerKillNotification(kName + " DEFEATED (+HP & +AMMO REFILLED)", headshot);

                if (mPlayer.getKills() >= mTargetKills)
                {
                    mState = GameState::Victory;
                    mWindow.setCursorCaptured(false);
                }
            }
        }
        else
        {
            glm::vec3 wallHitPoint, wallHitNormal;
            if (mMap.raycast(origin, fwd, 150.0f, wallHitPoint, wallHitNormal))
            {
                hitPoint = wallHitPoint;
                mParticles.spawn(hitPoint, wallHitNormal, 1, 5);
                mParticles.spawn(hitPoint, wallHitNormal, 2, 2);
                mDecals.addDecal(hitPoint, wallHitNormal, 0.08f);
            }
        }

        glm::vec4 tracerColor(0.0f, 0.95f, 0.95f, 1.0f);
        mTracers.addTracer(muzzle, hitPoint, tracerColor, 0.04f, 0.16f);
    }
}

void Game::update(float dt)
{
    GameState prevState = mState;
    MapId prevMap = mCurrentMapId;
    Difficulty prevDiff = mDifficulty;

    mMenu.update(dt, mState, mCurrentMapId, mDifficulty, mPlayer);

    // If map or difficulty changed in menu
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
        handlePlayerShooting();

        if (!mPlayer.isAlive())
        {
            mState = GameState::GameOver;
            mWindow.setCursorCaptured(false);
        }

        mEnemyManager.update(dt, mPlayer, mMap, mParticles, mTracers, mPickups);

        for (auto it = mPickups.begin(); it != mPickups.end();)
        {
            it->update(dt);
            if (it->checkCollection(mPlayer.getPosition()))
            {
                it->markCollected();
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
    }
}

void Game::render()
{
    int width = mWindow.getWidth();
    int height = mWindow.getHeight();
    float aspect = mWindow.getAspect();

    glClearColor(0.68f, 0.78f, 0.88f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    Camera& cam = mPlayer.getCamera();
    glm::mat4 proj = cam.getProjectionMatrix(aspect);
    glm::mat4 view = cam.getViewMatrix();
    glm::vec3 eye = cam.getEyePosition();
    glm::vec3 lightDir = glm::normalize(glm::vec3(0.5f, 0.85f, 0.35f));

    // 1. Render Open Sky Dome
    mWorldShader.use();
    mWorldShader.setMat4("uProjection", proj);
    mWorldShader.setMat4("uView", view);
    mMapRenderer.renderSky(mWorldShader, eye);

    // 2. Render 3D World Geometry & Trees / Props
    mWorldShader.setMat4("uModel", glm::mat4(1.0f));
    mWorldShader.setVec3("uViewPos", eye);
    mWorldShader.setVec3("uLightDir", lightDir);

    mMapRenderer.render(mWorldShader, mMap);

    // 3. Render Wall Decals
    mDecals.render(mWorldShader);

    // 4. Render Halal Featureless Tactical Bots
    mEntityShader.use();
    mEntityShader.setMat4("uProjection", proj);
    mEntityShader.setMat4("uView", view);
    mEntityShader.setVec3("uViewPos", eye);
    mEntityShader.setVec3("uLightDir", lightDir);

    mEnemyManager.render(mEntityShader);

    // 5. Render Pickups
    for (const auto& pickup : mPickups)
    {
        pickup.render(mEntityShader);
    }

    // 6. Render Tracers
    mTracers.render(mEntityShader, eye);

    // 7. Render Particles
    mParticles.render(mEntityShader, eye);

    // 8. Render First-Person 3D Weapon Viewmodel
    if (mState == GameState::Playing || mState == GameState::BuyMenu)
    {
        const Weapon* weapon = mPlayer.getActiveWeapon();
        if (weapon)
        {
            weapon->renderViewmodel(mViewmodelShader, eye, cam.getForward(), cam.getRight(), cam.getUp(), aspect);
        }
    }

    // 9. Render 2D HUD / Menus
    mRenderer2D.begin(width, height);

    if (mState == GameState::Playing)
    {
        mHUD.render(mRenderer2D, width, height, mPlayer, mEnemyManager, mMap, mScreenFX, mTargetKills, mMatchTimer, mDifficulty);
    }
    else
    {
        mMenu.render(mRenderer2D, width, height, mState, mCurrentMapId, mDifficulty, mPlayer, mTargetKills);
    }

    mRenderer2D.end();
}
