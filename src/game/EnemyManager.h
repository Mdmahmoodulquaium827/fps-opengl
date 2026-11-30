#pragma once

#include "game/Enemy.h"
#include "game/Player.h"
#include "world/Map.h"
#include "fx/ParticleSystem.h"
#include "fx/TracerRenderer.h"
#include "game/Pickup.h"
#include <vector>

class EnemyManager
{
public:
    EnemyManager() = default;

    void reset(const Map& map, Difficulty difficulty = Difficulty::Medium, int targetBotCount = 6);
    void setDifficulty(Difficulty diff) { mDifficulty = diff; }
    Difficulty getDifficulty() const { return mDifficulty; }

    void update(float dt, Player& player, const Map& map,
                ParticleSystem& particles, TracerRenderer& tracers,
                std::vector<Pickup>& pickups);

    void render(const Shader& shader) const;

    bool checkRayHit(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                     int damageBody, int damageHead, float falloffFactor,
                     float& outHitDist, glm::vec3& outHitPoint, bool& outHeadshot,
                     bool& outHitShield, EnemyType& outKilledType, bool& outKilled);

    int getAliveCount() const;
    const std::vector<Enemy>& getEnemies() const { return mEnemies; }

private:
    void spawnBot(const Map& map, const glm::vec3& playerPos);

    std::vector<Enemy> mEnemies;
    Difficulty mDifficulty = Difficulty::Medium;
    int mTargetBotCount = 6;
    float mRespawnTimer = 0.0f;
};
