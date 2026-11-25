#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include "util/Math.h"
#include "world/Map.h"
#include <glm/glm.hpp>

enum class EnemyType
{
    Scout = 0,    // Ghost, agile
    Enforcer = 1, // Spectre, medium
    Sentinel = 2, // Phantom, heavy
    Sniper = 3    // Precision
};

enum class EnemyAIState
{
    Idle,
    Patrol,
    Chase,
    Strafe,
    Cover,
    Dead
};

class Enemy
{
public:
    Enemy(EnemyType type, const glm::vec3& position, Difficulty difficulty = Difficulty::Medium);

    void update(float dt, const glm::vec3& playerPos, const Map& map);
    void render(const Shader& shader) const;

    bool takeDamage(int amount, bool isHeadshot, const glm::vec3& hitPoint);

    bool isAlive() const { return mHealth > 0; }
    bool isDead() const { return mHealth <= 0 && mDeathTimer <= 0.0f; }
    float getDeathTimer() const { return mDeathTimer; }

    const glm::vec3& getPosition() const { return mPosition; }
    EnemyType getType() const { return mType; }
    int getHealth() const { return mHealth; }
    int getMaxHealth() const { return mMaxHealth; }
    Difficulty getDifficulty() const { return mDifficulty; }

    // Hitbox checks
    bool checkHit(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                  float& outDist, bool& outHeadshot) const;

    bool canShoot() const { return mCanShoot && mShootCooldown <= 0.0f; }
    void shoot();

    glm::vec3 getMuzzlePosition() const;
    float getMuzzleFlash() const { return mMuzzleFlash; }

private:
    void initTypeStats();
    void buildHalalMesh();

    EnemyType mType;
    Difficulty mDifficulty = Difficulty::Medium;
    EnemyAIState mState = EnemyAIState::Patrol;

    glm::vec3 mPosition;
    glm::vec3 mVelocity{0.0f};
    float mYaw = 0.0f;

    int mHealth = 100;
    int mMaxHealth = 100;
    int mShield = 0;
    float mSpeed = 3.5f;

    float mHitFlash = 0.0f;
    float mDeathTimer = 1.0f;
    float mAnimPhase = 0.0f;

    // AI & Combat
    float mShootCooldown = 0.0f;
    float mAttackTimer = 0.0f;
    float mStateTimer = 0.0f;
    float mStrafeDir = 1.0f;
    float mPreferredDist = 12.0f;
    bool mCanShoot = false;
    float mMuzzleFlash = 0.0f;

    glm::vec3 mTargetPos{0.0f};

    // Shared / instanced meshes for halal bot
    Mesh mTorsoMesh;
    Mesh mHeadMesh;      // FEATURELESS HELMET (NO face, eyes, nose, mouth)
    Mesh mArmMesh;
    Mesh mLegMesh;
    Mesh mGunMesh;
};
