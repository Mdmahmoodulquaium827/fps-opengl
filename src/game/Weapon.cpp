#include "game/Weapon.h"
#include "core/Audio.h"
#include "util/Math.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{

constexpr float kEquipDuration = 0.18f;

float smooth01(float x)
{
    x = std::clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

WeaponDef getDefForType(WeaponType type)
{
    switch (type)
    {
        case WeaponType::Ghost:
            return {"Ghost", WeaponType::Ghost, 30, 105, 15, 45, 0.16f, false, 0.008f, 1.2f, 1.5f, 500.0f};
        case WeaponType::Spectre:
            return {"Spectre", WeaponType::Spectre, 22, 66, 30, 90, 0.08f, true, 0.030f, 0.85f, 2.1f, 1600.0f};
        case WeaponType::Phantom:
        default:
            return {"Phantom", WeaponType::Phantom, 39, 140, 30, 90, 0.092f, true, 0.014f, 1.35f, 2.4f, 2900.0f};
    }
}

void appendBox(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
               const glm::vec3& center, const glm::vec3& size, const glm::vec4& color)
{
    float hx = size.x * 0.5f;
    float hy = size.y * 0.5f;
    float hz = size.z * 0.5f;

    auto addQ = [&](const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& n) {
        unsigned int b = static_cast<unsigned int>(vertices.size());
        vertices.push_back({p0, n, {0.0f, 0.0f}, color});
        vertices.push_back({p1, n, {1.0f, 0.0f}, color});
        vertices.push_back({p2, n, {1.0f, 1.0f}, color});
        vertices.push_back({p3, n, {0.0f, 1.0f}, color});
        indices.push_back(b + 0); indices.push_back(b + 1); indices.push_back(b + 2);
        indices.push_back(b + 2); indices.push_back(b + 3); indices.push_back(b + 0);
    };

    addQ(center + glm::vec3(-hx, -hy,  hz), center + glm::vec3( hx, -hy,  hz),
         center + glm::vec3( hx,  hy,  hz), center + glm::vec3(-hx,  hy,  hz), {0.0f, 0.0f, 1.0f});
    addQ(center + glm::vec3( hx, -hy, -hz), center + glm::vec3(-hx, -hy, -hz),
         center + glm::vec3(-hx,  hy, -hz), center + glm::vec3( hx,  hy, -hz), {0.0f, 0.0f, -1.0f});
    addQ(center + glm::vec3(-hx, -hy, -hz), center + glm::vec3(-hx, -hy,  hz),
         center + glm::vec3(-hx,  hy,  hz), center + glm::vec3(-hx,  hy, -hz), {-1.0f, 0.0f, 0.0f});
    addQ(center + glm::vec3( hx, -hy,  hz), center + glm::vec3( hx, -hy, -hz),
         center + glm::vec3( hx,  hy, -hz), center + glm::vec3( hx,  hy,  hz), {1.0f, 0.0f, 0.0f});
    addQ(center + glm::vec3(-hx,  hy,  hz), center + glm::vec3( hx,  hy,  hz),
         center + glm::vec3( hx,  hy, -hz), center + glm::vec3(-hx,  hy, -hz), {0.0f, 1.0f, 0.0f});
    addQ(center + glm::vec3(-hx, -hy, -hz), center + glm::vec3( hx, -hy, -hz),
         center + glm::vec3( hx, -hy,  hz), center + glm::vec3(-hx, -hy,  hz), {0.0f, -1.0f, 0.0f});
}

} // namespace

Weapon::Weapon(WeaponType type)
    : mDef(getDefForType(type)), mAmmo(mDef.magSize), mReserveAmmo(mDef.maxReserve)
{
}

void Weapon::init()
{
    buildViewmodel();
}

void Weapon::resetAmmo()
{
    mAmmo = mDef.magSize;
    mReserveAmmo = mDef.maxReserve;
    mFireTimer = 0.0f;
    mReloadTimer = 0.0f;
    mEquipTimer = 0.0f;
    mIsReloading = false;
    mReloadStageMask = 0;
    mPendingMagDrop = false;
    mMuzzleFlash = 0.0f;
    mCurrentRecoilPitch = 0.0f;
    mCurrentRecoilYaw = 0.0f;
}

void Weapon::onEquip()
{
    mEquipTimer = kEquipDuration;
}

void Weapon::cancelReload()
{
    mIsReloading = false;
    mReloadTimer = 0.0f;
    mReloadStageMask = 0;
    mPendingMagDrop = false;
}

bool Weapon::consumeMagEjected()
{
    if (!mPendingMagDrop) return false;
    mPendingMagDrop = false;
    return true;
}

void Weapon::buildViewmodel()
{
    std::vector<Vertex> bodyVerts, magVerts, slideVerts;
    std::vector<unsigned int> bodyIdx, magIdx, slideIdx;

    glm::vec4 darkMetal(0.18f, 0.20f, 0.22f, 1.0f);
    glm::vec4 matteGunmetal(0.12f, 0.13f, 0.14f, 1.0f);
    glm::vec4 boltSteel(0.32f, 0.35f, 0.38f, 1.0f);
    glm::vec4 accentCyan(0.0f, 0.85f, 0.85f, 1.0f);
    glm::vec4 accentGrip(0.10f, 0.10f, 0.11f, 1.0f);

    if (mDef.type == WeaponType::Ghost)
    {
        // Body: lower frame, suppressor, grip shell, trigger guard
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.012f, -0.08f}, {0.042f, 0.026f, 0.17f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.005f, -0.22f}, {0.040f, 0.040f, 0.14f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.005f, -0.29f}, {0.042f, 0.042f, 0.01f}, accentCyan);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.068f, -0.02f}, {0.040f, 0.105f, 0.055f}, accentGrip);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.040f, -0.07f}, {0.025f, 0.035f, 0.04f}, matteGunmetal);

        // Magazine: pistol mag body + protruding cyan-trimmed floorplate
        appendBox(magVerts, magIdx, {0.0f, -0.075f, -0.02f}, {0.030f, 0.105f, 0.042f}, darkMetal);
        appendBox(magVerts, magIdx, {0.0f, -0.128f, -0.02f}, {0.042f, 0.014f, 0.058f}, matteGunmetal);
        appendBox(magVerts, magIdx, {0.0f, -0.136f, -0.02f}, {0.036f, 0.006f, 0.050f}, accentCyan);

        // Slide: reciprocating top slide + front/rear glowing iron sights
        appendBox(slideVerts, slideIdx, {0.0f, 0.014f, -0.078f}, {0.046f, 0.032f, 0.176f}, darkMetal);
        appendBox(slideVerts, slideIdx, {0.0f, 0.034f, -0.155f}, {0.010f, 0.014f, 0.015f}, accentCyan);
        appendBox(slideVerts, slideIdx, {-0.012f, 0.033f, -0.002f}, {0.008f, 0.012f, 0.014f}, accentCyan);
        appendBox(slideVerts, slideIdx, { 0.012f, 0.033f, -0.002f}, {0.008f, 0.012f, 0.014f}, accentCyan);
    }
    else if (mDef.type == WeaponType::Spectre)
    {
        // Body: receiver, handguard, suppressor, grip, compact stock, top rail
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.000f, -0.10f}, {0.055f, 0.070f, 0.26f}, darkMetal);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.035f, -0.12f}, {0.050f, 0.050f, 0.22f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.005f, -0.30f}, {0.048f, 0.048f, 0.18f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.005f, -0.25f}, {0.050f, 0.050f, 0.015f}, accentCyan);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.005f, -0.38f}, {0.050f, 0.050f, 0.015f}, accentCyan);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.090f,  0.02f}, {0.042f, 0.120f, 0.055f}, accentGrip);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.020f,  0.09f}, {0.035f, 0.070f, 0.12f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.042f, -0.08f}, {0.030f, 0.015f, 0.20f}, matteGunmetal);

        // Detachable SMG Magazine + cyan tactical floorplate
        appendBox(magVerts, magIdx, {0.0f, -0.120f, -0.09f}, {0.038f, 0.150f, 0.050f}, darkMetal);
        appendBox(magVerts, magIdx, {0.0f, -0.198f, -0.09f}, {0.042f, 0.014f, 0.056f}, accentCyan);

        // Bolt carrier + left-side charging handle knob
        appendBox(slideVerts, slideIdx, { 0.026f, 0.008f, -0.08f}, {0.010f, 0.026f, 0.075f}, boltSteel);
        appendBox(slideVerts, slideIdx, {-0.038f, 0.016f, -0.14f}, {0.032f, 0.014f, 0.020f}, boltSteel);
    }
    else
    {
        // Body: rifle receiver, handguard, suppressor, grip, stock, holographic optic
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.000f, -0.12f}, {0.065f, 0.085f, 0.36f}, darkMetal);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.015f, -0.26f}, {0.055f, 0.065f, 0.20f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.010f, -0.44f}, {0.052f, 0.052f, 0.22f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.010f, -0.38f}, {0.056f, 0.056f, 0.015f}, accentCyan);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.010f, -0.54f}, {0.056f, 0.056f, 0.015f}, accentCyan);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.100f,  0.03f}, {0.045f, 0.130f, 0.060f}, accentGrip);
        appendBox(bodyVerts, bodyIdx, {0.0f, -0.010f,  0.14f}, {0.040f, 0.090f, 0.18f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.060f, -0.08f}, {0.048f, 0.045f, 0.080f}, matteGunmetal);
        appendBox(bodyVerts, bodyIdx, {0.0f,  0.060f, -0.08f}, {0.010f, 0.010f, 0.010f}, accentCyan);

        // Detachable Rifle Magazine + cyan floorplate + witness strip
        appendBox(magVerts, magIdx, {0.0f, -0.140f, -0.11f}, {0.042f, 0.180f, 0.065f}, darkMetal);
        appendBox(magVerts, magIdx, {0.0f, -0.232f, -0.11f}, {0.046f, 0.015f, 0.072f}, accentCyan);

        // Bolt carrier + charging handle
        appendBox(slideVerts, slideIdx, { 0.031f, 0.010f, -0.09f}, {0.010f, 0.030f, 0.090f}, boltSteel);
        appendBox(slideVerts, slideIdx, {-0.042f, 0.018f, -0.11f}, {0.034f, 0.015f, 0.022f}, boltSteel);
        appendBox(slideVerts, slideIdx, { 0.000f, 0.036f,  0.055f}, {0.042f, 0.014f, 0.026f}, boltSteel);
    }

    mBodyMesh.setup(bodyVerts, bodyIdx, false);
    mMagMesh.setup(magVerts, magIdx, false);
    mSlideMesh.setup(slideVerts, slideIdx, false);
    mMuzzleMesh = Mesh::createSphere(0.045f, 8, 8, glm::vec4(0.1f, 0.95f, 0.95f, 1.0f));
}

void Weapon::update(float dt, bool isMoving, bool isSprinting)
{
    if (mFireTimer > 0.0f)
        mFireTimer -= dt;

    if (mEquipTimer > 0.0f)
        mEquipTimer = std::max(0.0f, mEquipTimer - dt);

    if (mMuzzleFlash > 0.0f)
        mMuzzleFlash = std::max(0.0f, mMuzzleFlash - dt * 12.0f);

    mCurrentRecoilPitch = std::max(0.0f, mCurrentRecoilPitch - dt * 8.5f);
    if (mCurrentRecoilYaw > 0.0f)
        mCurrentRecoilYaw = std::max(0.0f, mCurrentRecoilYaw - dt * 6.5f);
    else if (mCurrentRecoilYaw < 0.0f)
        mCurrentRecoilYaw = std::min(0.0f, mCurrentRecoilYaw + dt * 6.5f);

    if (mIsReloading)
    {
        mReloadTimer += dt;
        float p = mReloadTimer / mDef.reloadTime;

        // Stage 1: Magazine release & drop (18%)
        if (p >= 0.18f && !(mReloadStageMask & 0x01))
        {
            mReloadStageMask |= 0x01;
            mPendingMagDrop = true;
            Audio::play(SoundEffect::ReloadMagOut, 0.78f);
        }
        // Stage 2: Fresh magazine lock-in (68%)
        if (p >= 0.68f && !(mReloadStageMask & 0x02))
        {
            mReloadStageMask |= 0x02;
            Audio::play(SoundEffect::ReloadMagIn, 0.85f);
        }
        // Stage 3: Slide / bolt rack (77%)
        if (p >= 0.77f && !(mReloadStageMask & 0x04))
        {
            mReloadStageMask |= 0x04;
            Audio::play(SoundEffect::ReloadBolt, 0.80f);
        }

        if (mReloadTimer >= mDef.reloadTime)
        {
            int needed = mDef.magSize - mAmmo;
            int take = std::min(needed, mReserveAmmo);
            mAmmo += take;
            mReserveAmmo -= take;
            mIsReloading = false;
            mReloadTimer = 0.0f;
            mReloadStageMask = 0;
        }
    }

    float bobSpeed = isSprinting ? 14.0f : (isMoving ? 9.0f : 2.0f);
    mBobPhase += dt * bobSpeed;
    mBobOffset = std::sin(mBobPhase) * (isMoving ? 0.016f : 0.003f);
}

bool Weapon::canShoot() const
{
    return !mIsReloading && mEquipTimer <= 0.02f && mFireTimer <= 0.0f && mAmmo > 0;
}

void Weapon::shoot()
{
    if (!canShoot()) return;

    mAmmo--;
    mFireTimer = mDef.fireCooldown;
    mMuzzleFlash = 1.0f;

    mCurrentRecoilPitch = std::min(9.0f, mCurrentRecoilPitch + mDef.recoilKick);
    mCurrentRecoilYaw = std::clamp(mCurrentRecoilYaw + Math::randomFloat(-0.35f, 0.35f), -3.5f, 3.5f);

    if (mDef.type == WeaponType::Ghost)
        Audio::play(SoundEffect::GhostShot, 0.85f);
    else if (mDef.type == WeaponType::Spectre)
        Audio::play(SoundEffect::SpectreShot, 0.80f);
    else
        Audio::play(SoundEffect::PhantomShot, 0.85f);

    if (mAmmo == 0 && mReserveAmmo > 0)
    {
        reload();
    }
}

void Weapon::reload()
{
    if (mIsReloading || mAmmo == mDef.magSize || mReserveAmmo <= 0)
        return;

    mIsReloading = true;
    mReloadTimer = 0.0f;
    mReloadStageMask = 0;
    mPendingMagDrop = false;
}

void Weapon::addReserveAmmo(int amount)
{
    mReserveAmmo = std::min(mReserveAmmo + amount, mDef.maxReserve * 2);
}

void Weapon::renderViewmodel(const Shader& shader, const glm::vec3& /*cameraPos*/, const glm::vec3& /*forward*/,
                             const glm::vec3& /*right*/, const glm::vec3& /*up*/, float aspect, float adsAmount) const
{
    glClear(GL_DEPTH_BUFFER_BIT);

    glm::mat4 proj = glm::perspective(glm::radians(65.0f), aspect, 0.01f, 10.0f);
    glm::mat4 view = glm::mat4(1.0f);

    glm::vec3 hipOffset(0.24f, -0.22f, -0.42f);
    glm::vec3 adsOffset(0.08f, -0.13f, -0.34f);
    glm::vec3 baseOffset = glm::mix(hipOffset, adsOffset, adsAmount);

    float swayScale = 1.0f - adsAmount * 0.65f;
    baseOffset.y += mBobOffset * swayScale;
    baseOffset.x += std::cos(mBobPhase * 0.5f) * 0.008f * swayScale;

    baseOffset.z += mCurrentRecoilPitch * 0.018f;
    baseOffset.y += mCurrentRecoilPitch * 0.008f;

    float bodyPitchDeg = mCurrentRecoilPitch * 2.2f;
    float bodyYawDeg   = glm::mix(-3.0f, 0.0f, adsAmount);
    float bodyRollDeg  = 0.0f;

    // Equip raise animation
    if (mEquipTimer > 0.0f)
    {
        float eq = smooth01(mEquipTimer / kEquipDuration);
        baseOffset.y -= eq * 0.16f;
        bodyPitchDeg -= eq * 20.0f;
    }

    // Articulated sub-part transforms
    glm::vec3 magOffset(0.0f);
    float magRollDeg = 0.0f;
    bool drawMag = true;
    float slideBackZ = mMuzzleFlash * 0.055f; // Live blowback on every shot!

    if (mIsReloading)
    {
        float p = std::clamp(mReloadTimer / mDef.reloadTime, 0.0f, 1.0f);

        // Phase 1 & 4 envelope: tilt gun inward so magazine well & bolt handle are clearly visible
        float inspect = 0.0f;
        if (p < 0.16f)
            inspect = smooth01(p / 0.16f);
        else if (p < 0.85f)
            inspect = 1.0f;
        else
            inspect = 1.0f - smooth01((p - 0.85f) / 0.15f);

        baseOffset.x -= 0.055f * inspect;
        baseOffset.y += 0.032f * inspect;
        baseOffset.z -= 0.018f * inspect;

        bodyPitchDeg += 13.0f * inspect;
        bodyYawDeg   += 11.0f * inspect;
        bodyRollDeg  += 27.0f * inspect;

        // Micro-jolt on magazine release (18% - 28%)
        if (p >= 0.18f && p < 0.28f)
        {
            float j = std::sin(((p - 0.18f) / 0.10f) * 3.14159f);
            baseOffset.y -= j * 0.014f;
        }

        // Crisp upward seat-jolt when fresh magazine locks home (67% - 76%)
        if (p >= 0.67f && p < 0.76f)
        {
            float slap = std::sin(((p - 0.67f) / 0.09f) * 3.14159f);
            baseOffset.y += slap * 0.026f;
            bodyRollDeg  -= slap * 5.5f;
        }

        // Phase 2 & 3: Magazine Eject (18% - 44%) and Fresh Magazine Insert (47% - 70%)
        if (p >= 0.18f && p < 0.44f)
        {
            float e = smooth01((p - 0.18f) / 0.26f);
            magOffset = glm::vec3(-0.025f * e, -0.34f * e * e, 0.045f * e);
            magRollDeg = -18.0f * e;
        }
        else if (p >= 0.44f && p < 0.47f)
        {
            drawMag = false;
        }
        else if (p >= 0.47f && p < 0.70f)
        {
            float ins = 1.0f - smooth01((p - 0.47f) / 0.23f);
            magOffset = glm::vec3(-0.015f * ins, -0.34f * ins, 0.035f * ins);
            magRollDeg = -10.0f * ins;
        }

        // Phase 4: Slide / Charging Handle Rack & Snap (76% - 91%)
        if (p >= 0.76f && p < 0.91f)
        {
            float maxPull = (mDef.type == WeaponType::Ghost) ? 0.062f : 0.085f;
            float pull = 0.0f;
            if (p < 0.84f)
                pull = smooth01((p - 0.76f) / 0.08f);
            else
                pull = 1.0f - smooth01((p - 0.84f) / 0.07f);

            slideBackZ = pull * maxPull;
            baseOffset.z += pull * 0.022f;
            bodyPitchDeg += pull * 3.5f;
        }
    }

    glm::mat4 bodyModel = glm::translate(glm::mat4(1.0f), baseOffset);
    bodyModel = glm::rotate(bodyModel, glm::radians(bodyPitchDeg), glm::vec3(1.0f, 0.0f, 0.0f));
    bodyModel = glm::rotate(bodyModel, glm::radians(bodyYawDeg),   glm::vec3(0.0f, 1.0f, 0.0f));
    bodyModel = glm::rotate(bodyModel, glm::radians(bodyRollDeg),  glm::vec3(0.0f, 0.0f, 1.0f));

    shader.use();
    shader.setMat4("uProjection", proj);
    shader.setMat4("uView", view);
    shader.setVec3("uViewPos", glm::vec3(0.0f));
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 0.0f);
    shader.setVec3("uLightDir", glm::normalize(glm::vec3(0.4f, 0.8f, 0.5f)));

    // 1. Receiver / Body
    shader.setMat4("uModel", bodyModel);
    mBodyMesh.draw();

    // 2. Detachable Magazine
    if (drawMag)
    {
        glm::mat4 magModel = glm::translate(bodyModel, magOffset);
        if (std::abs(magRollDeg) > 0.01f)
            magModel = glm::rotate(magModel, glm::radians(magRollDeg), glm::vec3(0.0f, 0.0f, 1.0f));
        shader.setMat4("uModel", magModel);
        mMagMesh.draw();
    }

    // 3. Reciprocating Slide / Bolt Handle
    glm::mat4 slideModel = glm::translate(bodyModel, glm::vec3(0.0f, 0.0f, slideBackZ));
    shader.setMat4("uModel", slideModel);
    mSlideMesh.draw();

    // 4. Muzzle Flash
    if (mMuzzleFlash > 0.0f)
    {
        float muzzleZ = (mDef.type == WeaponType::Ghost) ? -0.32f :
                        (mDef.type == WeaponType::Spectre ? -0.42f : -0.58f);

        glm::mat4 muzzleModel = glm::translate(bodyModel, glm::vec3(0.0f, 0.01f, muzzleZ));
        muzzleModel = glm::scale(muzzleModel, glm::vec3(1.0f + mMuzzleFlash * 0.5f));

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);

        shader.setMat4("uModel", muzzleModel);
        shader.setFloat("uEmissive", 1.0f);
        mMuzzleMesh.draw();

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        shader.setFloat("uEmissive", 0.0f);
    }
}
