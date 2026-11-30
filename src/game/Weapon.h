#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <cstdint>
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
    float fireCooldown;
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
    void resetAmmo();
    void onEquip();
    void cancelReload();
    void update(float dt, bool isMoving, bool isSprinting);

    bool canShoot() const;
    void shoot();
    void reload();

    bool consumeMagEjected();

    int getAmmo() const { return mAmmo; }
    int getReserveAmmo() const { return mReserveAmmo; }
    void addReserveAmmo(int amount);

    bool isReloading() const { return mIsReloading; }
    float getReloadProgress() const { return mIsReloading ? (mReloadTimer / mDef.reloadTime) : 0.0f; }
    float getMuzzleFlash() const { return mMuzzleFlash; }

    const WeaponDef& getDef() const { return mDef; }
    WeaponType getType() const { return mDef.type; }

    void renderViewmodel(const Shader& shader, const glm::vec3& cameraPos, const glm::vec3& forward,
                         const glm::vec3& right, const glm::vec3& up, float aspect, float adsAmount = 0.0f) const;

    float getRecoilPitch() const { return mCurrentRecoilPitch; }
    float getRecoilYaw() const { return mCurrentRecoilYaw; }

private:
    void buildViewmodel();

    WeaponDef mDef;
    int mAmmo = 0;
    int mReserveAmmo = 0;

    float mFireTimer = 0.0f;
    float mReloadTimer = 0.0f;
    float mEquipTimer = 0.0f;
    bool mIsReloading = false;
    uint8_t mReloadStageMask = 0;
    bool mPendingMagDrop = false;

    float mMuzzleFlash = 0.0f;
    float mCurrentRecoilPitch = 0.0f;
    float mCurrentRecoilYaw = 0.0f;

    float mBobPhase = 0.0f;
    float mBobOffset = 0.0f;

    // Articulated 3-part weapon viewmodel meshes
    Mesh mBodyMesh;
    Mesh mMagMesh;
    Mesh mSlideMesh;
    Mesh mMuzzleMesh;
};
