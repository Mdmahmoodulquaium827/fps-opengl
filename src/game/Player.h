#pragma once

#include "core/Camera.h"
#include "game/Weapon.h"
#include "world/Map.h"
#include <vector>
#include <memory>

class Player
{
public:
    Player();

    void init();
    void reset(const glm::vec3& spawnPos);
    void update(float dt, const Map& map);

    bool updateTeleporters(float dt, const Map& map, glm::vec3& outWarpedFrom, glm::vec3& outWarpedTo);

    void switchWeapon(int slot);
    void switchNextWeapon();
    void switchPrevWeapon();

    void takeDamage(int amount, const glm::vec3& attackerPos);
    bool consumeRecentHit(float& outAttackerAngle, float& outIntensity);

    void heal(int amount);
    void restoreShield(int amount);
    void addAmmo(int amount);

    bool isAlive() const { return mHealth > 0; }
    int getHealth() const { return mHealth; }
    int getMaxHealth() const { return 100; }
    int getShield() const { return mShield; }
    int getMaxShield() const { return 50; }
    int getCredits() const { return mCredits; }
    void addCredits(int amount) { mCredits += amount; }
    bool trySpendCredits(int amount);
    void spendCredits(int amount) { mCredits = std::max(0, mCredits - amount); }

    int getKills() const { return mKills; }
    int getHeadshotKills() const { return mHeadshotKills; }
    void addKill(bool isHeadshot = false)
    {
        mKills++;
        if (isHeadshot) mHeadshotKills++;
        addCredits(300);
    }

    const glm::vec3& getPosition() const { return mPosition; }
    Camera& getCamera() { return mCamera; }
    const Camera& getCamera() const { return mCamera; }

    Weapon* getActiveWeapon();
    const Weapon* getActiveWeapon() const;
    int getActiveWeaponSlot() const { return mActiveSlot; }

    bool isMoving() const { return mIsMoving; }
    bool isSprinting() const { return mIsSprinting; }
    bool isCrouching() const { return mIsCrouching; }
    bool isADS() const { return mIsADS; }
    float getADSAmount() const { return mADSAmount; }
    bool isGrounded() const { return mIsGrounded; }

private:
    glm::vec3 mPosition{20.0f, 0.0f, 20.0f};
    float mVerticalVel = 0.0f;
    bool mIsGrounded = true;

    Camera mCamera;

    int mHealth = 100;
    int mShield = 50;
    int mCredits = 800;
    int mKills = 0;
    int mHeadshotKills = 0;

    std::vector<std::unique_ptr<Weapon>> mWeapons;
    int mActiveSlot = 0;

    bool mIsMoving = false;
    bool mIsSprinting = false;
    bool mIsCrouching = false;
    bool mIsADS = false;
    float mEyeHeight = 1.80f;
    float mADSAmount = 0.0f;
    float mHeadbobTimer = 0.0f;
    float mFootstepTimer = 0.0f;
    float mTeleportCooldown = 0.0f;

    bool mHasPendingHit = false;
    float mLastHitAngle = 0.0f;
    float mLastHitIntensity = 0.0f;
};
