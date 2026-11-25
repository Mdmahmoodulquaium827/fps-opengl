#include "game/Player.h"
#include "core/Input.h"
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

    mDamageFlash = 0.0f;
    mScreenShake = 0.0f;
    mHeadbobTimer = 0.0f;

    mCamera.setPosition(mPosition + glm::vec3(0.0f, 1.8f, 0.0f));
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
        mActiveSlot = slot;
    }
}

void Player::switchNextWeapon()
{
    if (mWeapons.empty()) return;
    mActiveSlot = (mActiveSlot + 1) % static_cast<int>(mWeapons.size());
}

void Player::switchPrevWeapon()
{
    if (mWeapons.empty()) return;
    mActiveSlot = (mActiveSlot - 1 + static_cast<int>(mWeapons.size())) % static_cast<int>(mWeapons.size());
}

void Player::takeDamage(int amount, const glm::vec3& attackerPos)
{
    if (mHealth <= 0) return;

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

    mDamageFlash = 1.0f;
    mScreenShake = std::min(1.0f, mScreenShake + 0.35f);

    glm::vec3 diff = attackerPos - mPosition;
    float attackAngle = std::atan2(diff.x, diff.z);
    mLastHitAngle = attackAngle;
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

void Player::update(float dt, const Map& map)
{
    float mouseSensitivity = 0.12f;
    float dx = Input::getMouseDeltaX() * mouseSensitivity;
    float dy = Input::getMouseDeltaY() * mouseSensitivity;
    mCamera.rotate(dx, dy);

    if (Input::isKeyPressed(GLFW_KEY_1)) switchWeapon(0); // Phantom
    if (Input::isKeyPressed(GLFW_KEY_2)) switchWeapon(1); // Spectre
    if (Input::isKeyPressed(GLFW_KEY_3)) switchWeapon(2); // Ghost

    float scroll = Input::getScrollDelta();
    if (scroll > 0.0f) switchPrevWeapon();
    if (scroll < 0.0f) switchNextWeapon();

    if (Input::isKeyPressed(GLFW_KEY_R))
    {
        Weapon* w = getActiveWeapon();
        if (w) w->reload();
    }

    mIsSprinting = Input::isKeyDown(GLFW_KEY_LEFT_SHIFT);
    float speed = mIsSprinting ? 9.5f : 6.0f;

    glm::vec3 forward = mCamera.getForward();
    forward.y = 0.0f;
    forward = glm::normalize(forward);

    glm::vec3 right = mCamera.getRight();
    right.y = 0.0f;
    right = glm::normalize(right);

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
    if (mIsGrounded && Input::isKeyPressed(GLFW_KEY_SPACE))
    {
        mVerticalVel = 7.5f;
        mIsGrounded = false;
    }

    mVerticalVel -= gravity * dt;
    mPosition.y += mVerticalVel * dt;

    if (mPosition.y <= 0.0f)
    {
        mPosition.y = 0.0f;
        mVerticalVel = 0.0f;
        mIsGrounded = true;
    }

    glm::vec3 desiredMove = moveDir * speed * dt;
    mPosition = map.resolveCollision(mPosition, desiredMove, 0.35f);

    if (mIsMoving && mIsGrounded)
    {
        float bobFreq = mIsSprinting ? 14.0f : 10.0f;
        mHeadbobTimer += dt * bobFreq;
        float bobY = std::sin(mHeadbobTimer) * 0.06f;
        float bobX = std::cos(mHeadbobTimer * 0.5f) * 0.03f;
        mCamera.setBobOffset(glm::vec3(bobX, bobY, 0.0f));
    }
    else
    {
        mCamera.setBobOffset(glm::vec3(0.0f));
    }

    Weapon* weapon = getActiveWeapon();
    if (weapon)
    {
        weapon->update(dt, mIsMoving, mIsSprinting);
        mCamera.setRecoilOffset(weapon->getRecoilPitch() * 0.4f, weapon->getRecoilYaw() * 0.4f);
    }

    mCamera.setPosition(mPosition + glm::vec3(0.0f, 1.8f, 0.0f));

    mDamageFlash = std::max(0.0f, mDamageFlash - dt * 3.5f);
    mScreenShake = std::max(0.0f, mScreenShake - dt * 4.0f);
}
