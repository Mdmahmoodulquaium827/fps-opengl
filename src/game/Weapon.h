#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <string>
#include <glm/glm.hpp>

enum class WeaponType
{
    Phantom = 0,
    Spectre = 1,
    Ghost = 2
};

struct WeaponDef
{
    std::string name;
    WeaponType type;
    int damageBody;
    int damageHead;
    int magSize;
    int maxReserve;
    float fireCooldown; // seconds between shots
    bool isAutomatic;
    float spread;
    float recoilKick;
    float reloadTime;
    float cost;
};

class Weapon
{
public:
    Weapon(WeaponType type);

    void init();
    void update(float dt, bool isMoving, bool isSprinting);
    bool canShoot() const;
    void shoot();
    void reload();

    int getAmmo() const { return mAmmo; }
    int getReserveAmmo() const { return mReserveAmmo; }
    void addReserveAmmo(int amount);

    bool isReloading() const { return mIsReloading; }
    float getReloadProgress() const { return mReloadTimer / mDef.reloadTime; }
    float getMuzzleFlash() const { return mMuzzleFlash; }

    const WeaponDef& getDef() const { return mDef; }
    WeaponType getType() const { return mDef.type; }

    // First person rendering
    void renderViewmodel(const Shader& shader, const glm::vec3& cameraPos, const glm::vec3& forward,
                         const glm::vec3& right, const glm::vec3& up, float aspect) const;

    float getRecoilPitch() const { return mCurrentRecoilPitch; }
    float getRecoilYaw() const { return mCurrentRecoilYaw; }

private:
    void buildViewmodel();

    WeaponDef mDef;
    int mAmmo = 0;
    int mReserveAmmo = 0;

    float mFireTimer = 0.0f;
    float mReloadTimer = 0.0f;
    bool mIsReloading = false;

    float mMuzzleFlash = 0.0f;
    float mCurrentRecoilPitch = 0.0f;
    float mCurrentRecoilYaw = 0.0f;

    float mBobPhase = 0.0f;
    float mBobOffset = 0.0f;

    Mesh mViewmodelMesh;
    Mesh mMuzzleMesh;
};
