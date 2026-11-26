#include "fx/ScreenFX.h"
#include "util/Math.h"
#include <algorithm>

void ScreenFX::update(float dt)
{
    mDamageFlash = std::max(0.0f, mDamageFlash - dt * 3.0f);
    mScreenShake = std::max(0.0f, mScreenShake - dt * 4.0f);

    if (mHitMarkerTimer > 0.0f)
        mHitMarkerTimer = std::max(0.0f, mHitMarkerTimer - dt);

    if (mKillNotificationTimer > 0.0f)
        mKillNotificationTimer = std::max(0.0f, mKillNotificationTimer - dt);
}

void ScreenFX::triggerDamageFlash(float intensity)
{
    mDamageFlash = std::min(1.0f, mDamageFlash + intensity);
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
    float magnitude = mScreenShake * 0.025f;
    return glm::vec2(std::cos(angle) * magnitude, std::sin(angle) * magnitude);
}
