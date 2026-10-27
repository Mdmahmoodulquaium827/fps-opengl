#include "game/Enemy.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>

namespace
{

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

Enemy::Enemy(EnemyType type, const glm::vec3& position, Difficulty difficulty)
    : mType(type), mDifficulty(difficulty), mPosition(position)
{
    initTypeStats();
    buildHalalMesh();
}

void Enemy::initTypeStats()
{
    switch (mType)
    {
        case EnemyType::Scout:
            mHealth = mMaxHealth = 70;
            mShield = 0;
            mSpeed = 4.2f;
            mPreferredDist = 10.0f;
            break;
        case EnemyType::Enforcer:
            mHealth = mMaxHealth = 100;
            mShield = 25;
            mSpeed = 3.6f;
            mPreferredDist = 14.0f;
            break;
        case EnemyType::Sentinel:
            mHealth = mMaxHealth = 100;
            mShield = 50;
            mSpeed = 3.0f;
            mPreferredDist = 18.0f;
            break;
        case EnemyType::Sniper:
            mHealth = mMaxHealth = 80;
            mShield = 25;
            mSpeed = 2.8f;
            mPreferredDist = 24.0f;
            break;
    }

    // Scale by Difficulty level
    if (mDifficulty == Difficulty::Easy)
    {
        mHealth = mMaxHealth = static_cast<int>(mHealth * 0.75f);
        mShield = 0;
        mSpeed *= 0.85f;
    }
    else if (mDifficulty == Difficulty::Hard)
    {
        mHealth = mMaxHealth = static_cast<int>(mHealth * 1.30f);
        mShield += 25;
        mSpeed *= 1.25f;
    }

    mShootCooldown = 1.0f + Math::randomFloat(0.2f, 0.8f);
}

void Enemy::buildHalalMesh()
{
    glm::vec4 armorColor(0.22f, 0.24f, 0.28f, 1.0f);
    glm::vec4 coreColor(0.0f, 0.85f, 0.85f, 1.0f);
    glm::vec4 accentColor(0.7f, 0.2f, 0.1f, 1.0f);

    if (mType == EnemyType::Scout)
    {
        armorColor = glm::vec4(0.25f, 0.30f, 0.35f, 1.0f);
        accentColor = glm::vec4(0.1f, 0.7f, 0.8f, 1.0f);
    }
    else if (mType == EnemyType::Enforcer)
    {
        armorColor = glm::vec4(0.35f, 0.25f, 0.20f, 1.0f);
        accentColor = glm::vec4(0.9f, 0.45f, 0.1f, 1.0f);
    }
    else if (mType == EnemyType::Sentinel)
    {
        armorColor = glm::vec4(0.18f, 0.18f, 0.22f, 1.0f);
        accentColor = glm::vec4(0.6f, 0.15f, 0.8f, 1.0f);
    }
    else
    {
        armorColor = glm::vec4(0.15f, 0.20f, 0.18f, 1.0f);
        accentColor = glm::vec4(0.2f, 0.8f, 0.3f, 1.0f);
    }

    // 1. FEATURELESS HALAL HEAD / DOME:
    // Strictly featureless smooth sphere/helmet with NO eyes, NO nose, NO mouth, NO face structure!
    mHeadMesh = Mesh::createSphere(0.18f, 16, 16, armorColor);

    // 2. Torso (tactical chest plate + glowing Radianite core)
    std::vector<Vertex> torsoVerts;
    std::vector<unsigned int> torsoIdx;
    appendBox(torsoVerts, torsoIdx, {0.0f, 0.0f, 0.0f}, {0.45f, 0.55f, 0.25f}, armorColor);
    appendBox(torsoVerts, torsoIdx, {-0.28f, 0.18f, 0.0f}, {0.14f, 0.12f, 0.22f}, accentColor);
    appendBox(torsoVerts, torsoIdx, { 0.28f, 0.18f, 0.0f}, {0.14f, 0.12f, 0.22f}, accentColor);
    appendBox(torsoVerts, torsoIdx, {0.0f, 0.05f, 0.13f}, {0.14f, 0.14f, 0.03f}, coreColor);
    mTorsoMesh.setup(torsoVerts, torsoIdx, false);

    // 3. Robotic Arms
    std::vector<Vertex> armVerts;
    std::vector<unsigned int> armIdx;
    appendBox(armVerts, armIdx, {0.0f, 0.0f, 0.0f}, {0.10f, 0.42f, 0.10f}, armorColor);
    mArmMesh.setup(armVerts, armIdx, false);

    // 4. Robotic Legs
    std::vector<Vertex> legVerts;
    std::vector<unsigned int> legIdx;
    appendBox(legVerts, legIdx, {0.0f, 0.0f, 0.0f}, {0.12f, 0.55f, 0.12f}, armorColor);
    appendBox(legVerts, legIdx, {0.0f, -0.25f, 0.04f}, {0.13f, 0.10f, 0.20f}, accentColor);
    mLegMesh.setup(legVerts, legIdx, false);

    // 5. Bot Weapon Mesh
    std::vector<Vertex> gunVerts;
    std::vector<unsigned int> gunIdx;
    float gunLen = (mType == EnemyType::Scout) ? 0.25f : ((mType == EnemyType::Enforcer) ? 0.38f : 0.50f);
    appendBox(gunVerts, gunIdx, {0.0f, 0.0f, gunLen * 0.5f}, {0.05f, 0.07f, gunLen}, glm::vec4(0.15f, 0.15f, 0.18f, 1.0f));
    appendBox(gunVerts, gunIdx, {0.0f, 0.0f, gunLen}, {0.04f, 0.04f, 0.12f}, coreColor);
    mGunMesh.setup(gunVerts, gunIdx, false);
}

bool Enemy::checkHit(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                     float& outDist, bool& outHeadshot) const
{
    if (mHealth <= 0) return false;

    glm::vec3 headCenter = mPosition + glm::vec3(0.0f, 1.62f, 0.0f);
    float headDist = 0.0f;
    if (Math::raySphereIntersect(rayOrigin, rayDir, headCenter, 0.22f, headDist) && headDist <= maxDist)
    {
        outDist = headDist;
        outHeadshot = true;
        return true;
    }

    Math::AABB bodyBox(mPosition + glm::vec3(-0.35f, 0.0f, -0.35f),
                       mPosition + glm::vec3( 0.35f, 1.45f,  0.35f));
    float bodyDist = 0.0f;
    if (bodyBox.raycast(rayOrigin, rayDir, bodyDist, maxDist))
    {
        outDist = bodyDist;
        outHeadshot = false;
        return true;
    }

    return false;
}

bool Enemy::takeDamage(int amount, bool isHeadshot, const glm::vec3& /*hitPoint*/)
{
    if (mHealth <= 0) return false;

    int dmg = isHeadshot ? static_cast<int>(amount * 2.5f) : amount;

    if (mShield > 0)
    {
        if (mShield >= dmg)
        {
            mShield -= dmg;
            dmg = 0;
        }
        else
        {
            dmg -= mShield;
            mShield = 0;
        }
    }

    mHealth -= dmg;
    mHitFlash = 1.0f;

    if (mHealth <= 0)
    {
        mHealth = 0;
        mState = EnemyAIState::Dead;
        return true;
    }
    return false;
}

void Enemy::update(float dt, const glm::vec3& playerPos, const Map& map)
{
    if (mHealth <= 0)
    {
        mDeathTimer -= dt * 1.5f;
        return;
    }

    if (mHitFlash > 0.0f)
        mHitFlash = std::max(0.0f, mHitFlash - dt * 5.0f);

    if (mMuzzleFlash > 0.0f)
        mMuzzleFlash = std::max(0.0f, mMuzzleFlash - dt * 10.0f);

    if (mShootCooldown > 0.0f)
        mShootCooldown -= dt;

    glm::vec3 eyePos = mPosition + glm::vec3(0.0f, 1.6f, 0.0f);
    glm::vec3 playerEye = playerPos + glm::vec3(0.0f, 1.6f, 0.0f);
    bool hasLOS = map.hasLineOfSight(eyePos, playerEye);

    glm::vec3 diff = playerPos - mPosition;
    float dist = glm::length(glm::vec2(diff.x, diff.z));

    if (dist > 0.1f)
    {
        float targetYaw = glm::degrees(std::atan2(diff.x, diff.z));
        mYaw = targetYaw;
    }

    mStateTimer -= dt;

    if (hasLOS)
    {
        if (dist > mPreferredDist + 4.0f)
            mState = EnemyAIState::Chase;
        else
            mState = EnemyAIState::Strafe;

        mCanShoot = true;
    }
    else
    {
        mCanShoot = false;
        if (mStateTimer <= 0.0f)
        {
            mState = (Math::randomFloat() < 0.6f) ? EnemyAIState::Chase : EnemyAIState::Patrol;
            mStateTimer = Math::randomFloat(2.0f, 4.0f);
            if (mState == EnemyAIState::Patrol)
            {
                mTargetPos = mPosition + glm::vec3(Math::randomFloat(-8.0f, 8.0f), 0.0f, Math::randomFloat(-8.0f, 8.0f));
            }
        }
    }

    glm::vec3 moveDir{0.0f};

    if (mState == EnemyAIState::Chase)
    {
        if (dist > 0.1f)
        {
            moveDir = glm::normalize(glm::vec3(diff.x, 0.0f, diff.z));
        }
    }
    else if (mState == EnemyAIState::Strafe)
    {
        if (mStateTimer <= 0.0f)
        {
            mStrafeDir = -mStrafeDir;
            mStateTimer = Math::randomFloat(1.2f, 2.5f);
        }
        glm::vec3 forward = glm::normalize(glm::vec3(diff.x, 0.0f, diff.z));
        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
        moveDir = right * mStrafeDir;

        if (dist < mPreferredDist - 2.0f)
            moveDir -= forward * 0.5f;
        else if (dist > mPreferredDist + 2.0f)
            moveDir += forward * 0.5f;

        if (glm::length(moveDir) > 0.1f)
            moveDir = glm::normalize(moveDir);
    }
    else if (mState == EnemyAIState::Patrol)
    {
        glm::vec3 pDiff = mTargetPos - mPosition;
        if (glm::length(glm::vec2(pDiff.x, pDiff.z)) > 1.0f)
        {
            moveDir = glm::normalize(glm::vec3(pDiff.x, 0.0f, pDiff.z));
        }
    }

    if (glm::length(moveDir) > 0.1f)
    {
        glm::vec3 moveDelta = moveDir * mSpeed * dt;
        mPosition = map.resolveCollision(mPosition, moveDelta, 0.35f);
        mAnimPhase += dt * mSpeed * 2.5f;
    }

    if (mCanShoot && mShootCooldown <= 0.0f)
    {
        shoot();
    }
}

void Enemy::shoot()
{
    mMuzzleFlash = 1.0f;
    float diffMult = (mDifficulty == Difficulty::Easy) ? 1.4f : ((mDifficulty == Difficulty::Hard) ? 0.7f : 1.0f);

    switch (mType)
    {
        case EnemyType::Scout:    mShootCooldown = 0.40f * diffMult; break;
        case EnemyType::Enforcer: mShootCooldown = 0.12f * diffMult; break;
        case EnemyType::Sentinel: mShootCooldown = 0.18f * diffMult; break;
        case EnemyType::Sniper:   mShootCooldown = 1.40f * diffMult; break;
    }
}

glm::vec3 Enemy::getMuzzlePosition() const
{
    float rad = glm::radians(mYaw);
    glm::vec3 forward(std::sin(rad), 0.0f, std::cos(rad));
    glm::vec3 right = glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f));
    return mPosition + glm::vec3(0.0f, 1.15f, 0.0f) + forward * 0.6f + right * 0.25f;
}

void Enemy::render(const Shader& shader) const
{
    if (mHealth <= 0 && mDeathTimer <= 0.0f)
        return;

    glm::mat4 base = glm::translate(glm::mat4(1.0f), mPosition);
    base = glm::rotate(base, glm::radians(mYaw), glm::vec3(0.0f, 1.0f, 0.0f));

    if (mHealth <= 0)
    {
        float fall = (1.0f - mDeathTimer) * 90.0f;
        base = glm::rotate(base, glm::radians(fall), glm::vec3(1.0f, 0.0f, 0.0f));
        base = glm::translate(base, glm::vec3(0.0f, -(1.0f - mDeathTimer) * 0.5f, 0.0f));
    }

    shader.use();
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", (mHitFlash > 0.0f) ? 0.9f : 0.0f);

    float bob = std::sin(mAnimPhase) * 0.03f;
    float legSwing = std::sin(mAnimPhase) * 20.0f;

    // Torso
    glm::mat4 torsoMat = glm::translate(base, glm::vec3(0.0f, 1.05f + bob, 0.0f));
    shader.setMat4("uModel", torsoMat);
    mTorsoMesh.draw();

    // FEATURELESS HALAL HEAD (Smooth tactical dome - NO face, eyes, nose, mouth!)
    glm::mat4 headMat = glm::translate(base, glm::vec3(0.0f, 1.55f + bob, 0.0f));
    shader.setMat4("uModel", headMat);
    mHeadMesh.draw();

    // Left Arm
    glm::mat4 leftArmMat = glm::translate(base, glm::vec3(-0.30f, 1.05f + bob, 0.0f));
    leftArmMat = glm::rotate(leftArmMat, glm::radians(-legSwing * 0.6f), glm::vec3(1.0f, 0.0f, 0.0f));
    shader.setMat4("uModel", leftArmMat);
    mArmMesh.draw();

    // Right Arm (aiming gun forward!)
    glm::mat4 rightArmMat = glm::translate(base, glm::vec3(0.30f, 1.10f + bob, 0.15f));
    rightArmMat = glm::rotate(rightArmMat, glm::radians(-75.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    shader.setMat4("uModel", rightArmMat);
    mArmMesh.draw();

    // Gun in hand
    glm::mat4 gunMat = glm::translate(base, glm::vec3(0.28f, 1.12f + bob, 0.20f));
    shader.setMat4("uModel", gunMat);
    mGunMesh.draw();

    // Left Leg
    glm::mat4 leftLegMat = glm::translate(base, glm::vec3(-0.14f, 0.35f, 0.0f));
    leftLegMat = glm::rotate(leftLegMat, glm::radians(legSwing), glm::vec3(1.0f, 0.0f, 0.0f));
    shader.setMat4("uModel", leftLegMat);
    mLegMesh.draw();

    // Right Leg
    glm::mat4 rightLegMat = glm::translate(base, glm::vec3(0.14f, 0.35f, 0.0f));
    rightLegMat = glm::rotate(rightLegMat, glm::radians(-legSwing), glm::vec3(1.0f, 0.0f, 0.0f));
    shader.setMat4("uModel", rightLegMat);
    mLegMesh.draw();

    shader.setFloat("uEmissive", 0.0f);
}
