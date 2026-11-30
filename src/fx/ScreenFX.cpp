#include "fx/ScreenFX.h"
#include "util/Math.h"
#include <algorithm>

void ScreenFX::reset()
{
    mDamageFlash = 0.0f;
    mScreenShake = 0.0f;
    mHitMarkerTimer = 0.0f;
    mKillNotificationTimer = 0.0f;
    mDamageIndicators.clear();
}

void ScreenFX::update(float dt)
{
    mDamageFlash = std::max(0.0f, mDamageFlash - dt * 2.8f);
    mScreenShake = std::max(0.0f, mScreenShake - dt * 4.5f);

    if (mHitMarkerTimer > 0.0f)
        mHitMarkerTimer = std::max(0.0f, mHitMarkerTimer - dt);

    if (mKillNotificationTimer > 0.0f)
        mKillNotificationTimer = std::max(0.0f, mKillNotificationTimer - dt);

    for (auto it = mDamageIndicators.begin(); it != mDamageIndicators.end();)
    {
        it->life -= dt;
        if (it->life <= 0.0f)
            it = mDamageIndicators.erase(it);
        else
            ++it;
    }
}

void ScreenFX::triggerDamageFlash(float intensity)
{
    mDamageFlash = std::min(1.0f, mDamageFlash + intensity);
}

void ScreenFX::addDamageIndicator(float worldAngle)
{
    if (mDamageIndicators.size() >= 8)
        mDamageIndicators.erase(mDamageIndicators.begin());

    DamageIndicator ind;
    ind.worldAngle = worldAngle;
    ind.life = ind.maxLife = 1.25f;
    mDamageIndicators.push_back(ind);
}

void ScreenFX::triggerHitMarker(bool isHeadshot)
{
    mHitMarkerTimer = 0.25f;
    mHitMarkerHeadshot = isHeadshot;
}

void ScreenFX::triggerKillNotification(const std::string& text, bool isHeadshot)
{
    mKillNotificationTimer = 2.5f;
    mKillNotificationText = isHeadshot ? ("HEADSHOT: " + text) : text;
}

void ScreenFX::addScreenShake(float amount)
{
    mScreenShake = std::min(1.0f, mScreenShake + amount);
}

glm::vec2 ScreenFX::getShakeOffset() const
{
    if (mScreenShake <= 0.001f) return glm::vec2(0.0f);
    float angle = Math::randomFloat(0.0f, 6.28318f);
    float magnitude = mScreenShake * 0.028f;
    return glm::vec2(std::cos(angle) * magnitude, std::sin(angle) * magnitude);
}
