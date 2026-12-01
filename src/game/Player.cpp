#include "game/Player.h"
#include "core/Audio.h"
#include "core/Input.h"
#include "util/Math.h"
#include <cmath>
#include <algorithm>

Player::Player()
    : mCamera(glm::vec3(0.0f, 1.8f, 0.0f))
{
}

void Player::init()
{
    mWeapons.clear();

    auto phantom = std::make_unique<Weapon>(WeaponType::Phantom);
    phantom->init();
    mWeapons.push_back(std::move(phantom));

    auto spectre = std::make_unique<Weapon>(WeaponType::Spectre);
    spectre->init();
    mWeapons.push_back(std::move(spectre));

    auto ghost = std::make_unique<Weapon>(WeaponType::Ghost);
    ghost->init();
    mWeapons.push_back(std::move(ghost));

    mActiveSlot = 0;
}

void Player::reset(const glm::vec3& spawnPos)
{
    mPosition = spawnPos;
    mVerticalVel = 0.0f;
    mIsGrounded = true;

    mHealth = 100;
    mShield = 50;
    mCredits = 800;
    mKills = 0;
    mHeadshotKills = 0;

    mIsMoving = false;
    mIsSprinting = false;
    mIsCrouching = false;
    mIsADS = false;
    mEyeHeight = 1.80f;
    mADSAmount = 0.0f;
    mHeadbobTimer = 0.0f;
    mFootstepTimer = 0.0f;
    mTeleportCooldown = 0.0f;
    mHasPendingHit = false;

    for (auto& w : mWeapons)
    {
        w->resetAmmo();
    }

    mCamera.setFOV(90.0f);
    mCamera.setBobOffset(glm::vec3(0.0f));
    mCamera.setShakeOffset(glm::vec2(0.0f));
    mCamera.setRecoilOffset(0.0f, 0.0f);
    mCamera.setPosition(mPosition + glm::vec3(0.0f, mEyeHeight, 0.0f));
    mCamera.setYaw(-90.0f);
    mCamera.setPitch(0.0f);
}

Weapon* Player::getActiveWeapon()
{
    if (mActiveSlot >= 0 && mActiveSlot < static_cast<int>(mWeapons.size()))
        return mWeapons[mActiveSlot].get();
    return nullptr;
}

const Weapon* Player::getActiveWeapon() const
{
    if (mActiveSlot >= 0 && mActiveSlot < static_cast<int>(mWeapons.size()))
        return mWeapons[mActiveSlot].get();
    return nullptr;
}

void Player::switchWeapon(int slot)
{
    if (slot >= 0 && slot < static_cast<int>(mWeapons.size()) && slot != mActiveSlot)
    {
        if (Weapon* prev = getActiveWeapon())
            prev->cancelReload();

        mActiveSlot = slot;
        if (Weapon* next = getActiveWeapon())
            next->onEquip();
    }
}

void Player::switchNextWeapon()
{
    if (mWeapons.empty()) return;
    switchWeapon((mActiveSlot + 1) % static_cast<int>(mWeapons.size()));
}

void Player::switchPrevWeapon()
{
    if (mWeapons.empty()) return;
    switchWeapon((mActiveSlot - 1 + static_cast<int>(mWeapons.size())) % static_cast<int>(mWeapons.size()));
}

bool Player::trySpendCredits(int amount)
{
    if (mCredits < amount) return false;
    mCredits -= amount;
    return true;
}

void Player::takeDamage(int amount, const glm::vec3& attackerPos)
{
    if (mHealth <= 0 || amount <= 0) return;

    int shieldDamage = static_cast<int>(amount * 0.66f);
    int healthDamage = amount - shieldDamage;

    if (mShield >= shieldDamage)
    {
        mShield -= shieldDamage;
    }
    else
    {
        healthDamage += (shieldDamage - mShield);
        mShield = 0;
    }

    mHealth = std::max(0, mHealth - healthDamage);

    glm::vec3 diff = attackerPos - mPosition;
    mLastHitAngle = std::atan2(diff.x, diff.z);
    mLastHitIntensity = std::clamp(static_cast<float>(amount) / 25.0f, 0.35f, 1.0f);
    mHasPendingHit = true;

    Audio::play(SoundEffect::PlayerHurt, 0.65f);
}

bool Player::consumeRecentHit(float& outAttackerAngle, float& outIntensity)
{
    if (!mHasPendingHit) return false;
    outAttackerAngle = mLastHitAngle;
    outIntensity = mLastHitIntensity;
    mHasPendingHit = false;
    return true;
}

void Player::heal(int amount)
{
    mHealth = std::min(100, mHealth + amount);
}

void Player::restoreShield(int amount)
{
    mShield = std::min(50, mShield + amount);
}

void Player::addAmmo(int amount)
{
    for (auto& w : mWeapons)
    {
        w->addReserveAmmo(amount);
    }
}

bool Player::updateTeleporters(float dt, const Map& map, glm::vec3& outWarpedFrom, glm::vec3& outWarpedTo)
{
    if (mTeleportCooldown > 0.0f)
    {
        mTeleportCooldown = std::max(0.0f, mTeleportCooldown - dt);
        return false;
    }

    const auto& pads = map.getTeleporters();
    if (pads.size() < 2) return false;

    for (size_t i = 0; i < pads.size(); ++i)
    {
        glm::vec2 diff(mPosition.x - pads[i].x, mPosition.z - pads[i].z);
        if (glm::length(diff) < 0.85f && mPosition.y < 1.2f)
        {
            size_t destIdx = (i + 1) % pads.size();
            outWarpedFrom = mPosition;
            mPosition = pads[destIdx] + glm::vec3(0.0f, 0.0f, 1.2f);
            outWarpedTo = mPosition;
            mTeleportCooldown = 2.5f;
            mCamera.setPosition(mPosition + glm::vec3(0.0f, mEyeHeight, 0.0f));
            Audio::play(SoundEffect::Teleport, 0.85f);
            return true;
        }
    }
    return false;
}

void Player::update(float dt, const Map& map)
{
    Weapon* weapon = getActiveWeapon();

    mIsADS = Input::isMouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT) && (!weapon || !weapon->isReloading());
    float targetADS = mIsADS ? 1.0f : 0.0f;
    mADSAmount = Math::lerp(mADSAmount, targetADS, std::min(1.0f, dt * 12.0f));

    mIsCrouching = Input::isKeyDown(GLFW_KEY_LEFT_CONTROL) || Input::isKeyDown(GLFW_KEY_C);
    float targetEye = mIsCrouching ? 1.08f : 1.80f;
    mEyeHeight = Math::lerp(mEyeHeight, targetEye, std::min(1.0f, dt * 11.0f));

    float mouseSensitivity = 0.12f * (1.0f - mADSAmount * 0.30f);
    float dx = Input::getMouseDeltaX() * mouseSensitivity;
    float dy = Input::getMouseDeltaY() * mouseSensitivity;
    mCamera.rotate(dx, dy);

    if (Input::isKeyPressed(GLFW_KEY_1)) switchWeapon(0);
    if (Input::isKeyPressed(GLFW_KEY_2)) switchWeapon(1);
    if (Input::isKeyPressed(GLFW_KEY_3)) switchWeapon(2);

    float scroll = Input::getScrollDelta();
    if (scroll > 0.0f) switchPrevWeapon();
    if (scroll < 0.0f) switchNextWeapon();

    weapon = getActiveWeapon();
    if (Input::isKeyPressed(GLFW_KEY_R))
    {
        if (weapon) weapon->reload();
    }

    mIsSprinting = Input::isKeyDown(GLFW_KEY_LEFT_SHIFT) && !mIsCrouching && !mIsADS;
    float speed = mIsCrouching ? 3.5f : (mIsADS ? 4.2f : (mIsSprinting ? 9.5f : 6.0f));

    float targetFOV = mIsADS ? 72.0f : (mIsSprinting ? 95.0f : 90.0f);
    mCamera.setFOV(Math::lerp(mCamera.getFOV(), targetFOV, std::min(1.0f, dt * 10.0f)));

    glm::vec3 forward = mCamera.getForward();
    forward.y = 0.0f;
    if (glm::length(forward) > 0.001f) forward = glm::normalize(forward);

    glm::vec3 right = mCamera.getRight();
    right.y = 0.0f;
    if (glm::length(right) > 0.001f) right = glm::normalize(right);

    glm::vec3 moveDir{0.0f};
    if (Input::isKeyDown(GLFW_KEY_W)) moveDir += forward;
    if (Input::isKeyDown(GLFW_KEY_S)) moveDir -= forward;
    if (Input::isKeyDown(GLFW_KEY_D)) moveDir += right;
    if (Input::isKeyDown(GLFW_KEY_A)) moveDir -= right;

    mIsMoving = glm::length(moveDir) > 0.1f;
    if (mIsMoving)
    {
        moveDir = glm::normalize(moveDir);
    }

    const float gravity = 22.0f;
    bool jumpedThisFrame = false;
    if (mIsGrounded && Input::isKeyPressed(GLFW_KEY_SPACE))
    {
        mVerticalVel = 7.6f;
        mIsGrounded = false;
        jumpedThisFrame = true;
    }

    bool wasGrounded = mIsGrounded;
    mVerticalVel -= gravity * dt;
    mPosition.y += mVerticalVel * dt;

    glm::vec3 desiredMove = moveDir * speed * dt;
    mPosition = map.resolveCollision(mPosition, desiredMove, 0.35f);

    int gx = static_cast<int>(std::floor(mPosition.x / Map::TILE_SIZE));
    int gz = static_cast<int>(std::floor(mPosition.z / Map::TILE_SIZE));
    CeilingType ceil = map.getCeiling(gx, gz);
    if ((ceil == CeilingType::IndoorVault || ceil == CeilingType::PagodaRoof) &&
        mPosition.y + mEyeHeight + 0.22f > Map::WALL_HEIGHT)
    {
        mPosition.y = Map::WALL_HEIGHT - mEyeHeight - 0.22f;
        if (mVerticalVel > 0.0f) mVerticalVel = 0.0f;
    }

    float supportY = map.getSupportHeight(mPosition.x, mPosition.z, 0.35f, mPosition.y);
    if (mPosition.y <= supportY ||
        (wasGrounded && !jumpedThisFrame && Map::isRamp(map.getTile(gx, gz)) && (mPosition.y - supportY) < 0.35f))
    {
        mPosition.y = supportY;
        mVerticalVel = 0.0f;
        mIsGrounded = true;
    }
    else
    {
        mIsGrounded = false;
    }

    if (mIsMoving && mIsGrounded)
    {
        float bobFreq = mIsSprinting ? 14.0f : (mIsCrouching ? 7.0f : 10.0f);
        float bobAmp = (mIsCrouching || mIsADS) ? 0.025f : 0.055f;
        mHeadbobTimer += dt * bobFreq;
        float bobY = std::sin(mHeadbobTimer) * bobAmp;
        float bobX = std::cos(mHeadbobTimer * 0.5f) * (bobAmp * 0.5f);
        mCamera.setBobOffset(glm::vec3(bobX, bobY, 0.0f));

        if (!mIsCrouching)
        {
            mFootstepTimer -= dt;
            if (mFootstepTimer <= 0.0f)
            {
                Audio::play(SoundEffect::Footstep, mIsSprinting ? 0.50f : 0.32f);
                mFootstepTimer = mIsSprinting ? 0.30f : 0.44f;
            }
        }
    }
    else
    {
        mCamera.setBobOffset(glm::vec3(0.0f));
        mFootstepTimer = 0.05f;
    }

    if (weapon)
    {
        weapon->update(dt, mIsMoving, mIsSprinting);
        mCamera.setRecoilOffset(weapon->getRecoilPitch() * 0.4f, weapon->getRecoilYaw() * 0.4f);
    }

    mCamera.setPosition(mPosition + glm::vec3(0.0f, mEyeHeight, 0.0f));
}
