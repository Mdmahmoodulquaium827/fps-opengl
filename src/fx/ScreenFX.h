#pragma once

#include <glm/glm.hpp>
#include <string>

class ScreenFX
{
public:
    ScreenFX() = default;

    void update(float dt);

    void triggerDamageFlash(float intensity = 1.0f);
    void triggerHitMarker(bool isHeadshot);
    void triggerKillNotification(const std::string& text, bool isHeadshot = false);
    void addScreenShake(float amount);

    float getDamageFlash() const { return mDamageFlash; }
    float getHitMarkerAlpha() const { return mHitMarkerTimer / 0.25f; }
    bool isHitMarkerHeadshot() const { return mHitMarkerHeadshot; }
    bool hasHitMarker() const { return mHitMarkerTimer > 0.0f; }

    const std::string& getKillText() const { return mKillNotificationText; }
    float getKillNotificationAlpha() const { return std::min(1.0f, mKillNotificationTimer / 0.4f); }
    bool hasKillNotification() const { return mKillNotificationTimer > 0.0f; }

    glm::vec2 getShakeOffset() const;

private:
    float mDamageFlash = 0.0f;
    float mScreenShake = 0.0f;

    float mHitMarkerTimer = 0.0f;
    bool mHitMarkerHeadshot = false;

    float mKillNotificationTimer = 0.0f;
    std::string mKillNotificationText;
};
