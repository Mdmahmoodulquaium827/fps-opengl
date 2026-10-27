#include "game/Weapon.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <vector>

namespace
{

WeaponDef getDefForType(WeaponType type)
{
    switch (type)
    {
        case WeaponType::Ghost:
            return {"Ghost", WeaponType::Ghost, 30, 105, 15, 45, 0.16f, false, 0.008f, 1.2f, 1.5f, 500.0f};
        case WeaponType::Spectre:
            return {"Spectre", WeaponType::Spectre, 22, 66, 30, 90, 0.08f, true, 0.032f, 0.9f, 2.2f, 1600.0f};
        case WeaponType::Phantom:
        default:
            return {"Phantom", WeaponType::Phantom, 35, 140, 30, 90, 0.095f, true, 0.015f, 1.5f, 2.5f, 2900.0f};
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

void Weapon::buildViewmodel()
{
    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;

    glm::vec4 darkMetal(0.18f, 0.20f, 0.22f, 1.0f);
    glm::vec4 matteGunmetal(0.12f, 0.13f, 0.14f, 1.0f);
    glm::vec4 accentCyan(0.0f, 0.85f, 0.85f, 1.0f);
    glm::vec4 accentGrip(0.10f, 0.10f, 0.11f, 1.0f);

    if (mDef.type == WeaponType::Ghost)
    {
        // Ghost - Silenced sidearm
        appendBox(verts, idx, {0.0f, 0.0f, -0.08f}, {0.045f, 0.055f, 0.18f}, darkMetal);
        appendBox(verts, idx, {0.0f, 0.005f, -0.22f}, {0.040f, 0.040f, 0.14f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.005f, -0.29f}, {0.042f, 0.042f, 0.01f}, accentCyan);
        appendBox(verts, idx, {0.0f, -0.07f, -0.02f}, {0.040f, 0.11f, 0.055f}, accentGrip);
        appendBox(verts, idx, {0.0f, -0.04f, -0.07f}, {0.025f, 0.035f, 0.04f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.035f, -0.16f}, {0.010f, 0.015f, 0.015f}, accentCyan);
    }
    else if (mDef.type == WeaponType::Spectre)
    {
        // Spectre - Silenced SMG
        appendBox(verts, idx, {0.0f, 0.0f, -0.10f}, {0.055f, 0.07f, 0.26f}, darkMetal);
        appendBox(verts, idx, {0.0f, -0.035f, -0.12f}, {0.050f, 0.05f, 0.22f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.005f, -0.30f}, {0.048f, 0.048f, 0.18f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.005f, -0.25f}, {0.050f, 0.050f, 0.015f}, accentCyan);
        appendBox(verts, idx, {0.0f, 0.005f, -0.38f}, {0.050f, 0.050f, 0.015f}, accentCyan);
        appendBox(verts, idx, {0.0f, -0.12f, -0.09f}, {0.038f, 0.15f, 0.05f}, darkMetal);
        appendBox(verts, idx, {0.0f, -0.09f, 0.02f}, {0.042f, 0.12f, 0.055f}, accentGrip);
        appendBox(verts, idx, {0.0f, -0.02f, 0.09f}, {0.035f, 0.07f, 0.12f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.042f, -0.08f}, {0.030f, 0.015f, 0.20f}, matteGunmetal);
    }
    else
    {
        // Phantom - Silenced Assault Rifle
        appendBox(verts, idx, {0.0f, 0.0f, -0.12f}, {0.065f, 0.085f, 0.36f}, darkMetal);
        appendBox(verts, idx, {0.0f, -0.015f, -0.26f}, {0.055f, 0.065f, 0.20f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.01f, -0.44f}, {0.052f, 0.052f, 0.22f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.01f, -0.38f}, {0.056f, 0.056f, 0.015f}, accentCyan);
        appendBox(verts, idx, {0.0f, 0.01f, -0.54f}, {0.056f, 0.056f, 0.015f}, accentCyan);
        appendBox(verts, idx, {0.0f, -0.14f, -0.11f}, {0.042f, 0.18f, 0.065f}, darkMetal);
        appendBox(verts, idx, {0.0f, -0.10f, 0.03f}, {0.045f, 0.13f, 0.06f}, accentGrip);
        appendBox(verts, idx, {0.0f, -0.01f, 0.14f}, {0.040f, 0.09f, 0.18f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.06f, -0.08f}, {0.048f, 0.045f, 0.08f}, matteGunmetal);
        appendBox(verts, idx, {0.0f, 0.06f, -0.08f}, {0.010f, 0.010f, 0.01f}, accentCyan);
    }

    mViewmodelMesh.setup(verts, idx, false);

    // Muzzle flash mesh
    mMuzzleMesh = Mesh::createSphere(0.045f, 8, 8, glm::vec4(0.1f, 0.95f, 0.95f, 1.0f));
}

void Weapon::update(float dt, bool isMoving, bool isSprinting)
{
    if (mFireTimer > 0.0f)
        mFireTimer -= dt;

    if (mMuzzleFlash > 0.0f)
        mMuzzleFlash -= dt * 12.0f;

    mCurrentRecoilPitch = std::max(0.0f, mCurrentRecoilPitch - dt * 8.0f);
    mCurrentRecoilYaw = std::max(0.0f, mCurrentRecoilYaw - dt * 6.0f);

    if (mIsReloading)
    {
        mReloadTimer += dt;
        if (mReloadTimer >= mDef.reloadTime)
        {
            int needed = mDef.magSize - mAmmo;
            int take = std::min(needed, mReserveAmmo);
            mAmmo += take;
            mReserveAmmo -= take;
            mIsReloading = false;
            mReloadTimer = 0.0f;
        }
    }

    float bobSpeed = isSprinting ? 14.0f : (isMoving ? 9.0f : 2.0f);
    mBobPhase += dt * bobSpeed;
    mBobOffset = std::sin(mBobPhase) * (isMoving ? 0.018f : 0.003f);
}

bool Weapon::canShoot() const
{
    return !mIsReloading && mFireTimer <= 0.0f && mAmmo > 0;
}

void Weapon::shoot()
{
    if (!canShoot()) return;

    mAmmo--;
    mFireTimer = mDef.fireCooldown;
    mMuzzleFlash = 1.0f;

    mCurrentRecoilPitch += mDef.recoilKick;
    mCurrentRecoilYaw += (static_cast<float>(rand() % 100) - 50.0f) * 0.005f;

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
}

void Weapon::addReserveAmmo(int amount)
{
    mReserveAmmo = std::min(mReserveAmmo + amount, mDef.maxReserve * 2);
}

void Weapon::renderViewmodel(const Shader& shader, const glm::vec3& /*cameraPos*/, const glm::vec3& /*forward*/,
                             const glm::vec3& /*right*/, const glm::vec3& /*up*/, float aspect) const
{
    glClear(GL_DEPTH_BUFFER_BIT);

    glm::mat4 proj = glm::perspective(glm::radians(65.0f), aspect, 0.01f, 10.0f);
    glm::mat4 view = glm::mat4(1.0f);

    glm::vec3 baseOffset(0.24f, -0.22f, -0.42f);

    baseOffset.y += mBobOffset;
    baseOffset.x += std::cos(mBobPhase * 0.5f) * 0.008f;

    baseOffset.z += mCurrentRecoilPitch * 0.02f;
    baseOffset.y += mCurrentRecoilPitch * 0.01f;

    if (mIsReloading)
    {
        float p = mReloadTimer / mDef.reloadTime;
        float dip = std::sin(p * 3.14159f) * 0.15f;
        baseOffset.y -= dip;
        baseOffset.z += dip * 0.5f;
    }

    glm::mat4 model = glm::translate(glm::mat4(1.0f), baseOffset);
    model = glm::rotate(model, glm::radians(mCurrentRecoilPitch * 2.5f), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(-3.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    shader.use();
    shader.setMat4("uProjection", proj);
    shader.setMat4("uView", view);
    shader.setMat4("uModel", model);
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 0.0f);
    shader.setVec3("uLightDir", glm::normalize(glm::vec3(0.4f, 0.8f, 0.5f)));

    mViewmodelMesh.draw();

    if (mMuzzleFlash > 0.0f)
    {
        float muzzleZ = (mDef.type == WeaponType::Ghost) ? -0.32f :
                        (mDef.type == WeaponType::Spectre ? -0.42f : -0.58f);

        glm::mat4 muzzleModel = glm::translate(model, glm::vec3(0.0f, 0.01f, muzzleZ));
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
