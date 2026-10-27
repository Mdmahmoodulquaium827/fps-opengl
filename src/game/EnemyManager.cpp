#include "game/EnemyManager.h"
#include "util/Math.h"
#include <algorithm>

void EnemyManager::reset(const Map& map, Difficulty difficulty, int targetBotCount)
{
    mEnemies.clear();
    mDifficulty = difficulty;
    mTargetBotCount = targetBotCount;
    mRespawnTimer = 0.0f;

    for (int i = 0; i < mTargetBotCount; ++i)
    {
        spawnBot(map);
    }
}

void EnemyManager::spawnBot(const Map& map)
{
    const auto& spawns = map.getEnemySpawns();
    if (spawns.empty()) return;

    int idx = Math::randomInt(0, static_cast<int>(spawns.size()) - 1);
    glm::vec3 pos = spawns[idx];
    pos.x += Math::randomFloat(-1.0f, 1.0f);
    pos.z += Math::randomFloat(-1.0f, 1.0f);

    int typeRoll = Math::randomInt(0, 3);
    EnemyType type = static_cast<EnemyType>(typeRoll);

    mEnemies.emplace_back(type, pos, mDifficulty);
}

int EnemyManager::getAliveCount() const
{
    int count = 0;
    for (const auto& e : mEnemies)
    {
        if (e.isAlive()) count++;
    }
    return count;
}

void EnemyManager::update(float dt, Player& player, const Map& map,
                          ParticleSystem& particles, TracerRenderer& tracers,
                          std::vector<Pickup>& pickups)
{
    glm::vec3 playerPos = player.getPosition();
    glm::vec3 playerChest = playerPos + glm::vec3(0.0f, 1.3f, 0.0f);

    for (auto it = mEnemies.begin(); it != mEnemies.end();)
    {
        bool wasAlive = it->isAlive();
        it->update(dt, playerPos, map);

        if (wasAlive && !it->isAlive())
        {
            particles.spawnEliminationBurst(it->getPosition(), glm::vec4(0.0f, 0.95f, 0.9f, 1.0f), 30);

            // Ground drops: Health Vial or Ammo Pack
            int pTypeRoll = Math::randomInt(0, 2);
            pickups.emplace_back(static_cast<PickupType>(pTypeRoll), it->getPosition());
        }

        if (it->isAlive() && it->getMuzzleFlash() > 0.9f)
        {
            glm::vec3 muzzle = it->getMuzzlePosition();
            glm::vec3 toPlayer = playerChest - muzzle;
            float dist = glm::length(toPlayer);

            if (dist > 0.1f)
            {
                glm::vec3 dir = glm::normalize(toPlayer);

                // Spread scaled by difficulty
                float baseSpread = (it->getType() == EnemyType::Sniper) ? 0.015f : 0.05f;
                float diffSpread = (mDifficulty == Difficulty::Easy) ? 1.6f : ((mDifficulty == Difficulty::Hard) ? 0.45f : 1.0f);
                float spreadAmount = baseSpread * diffSpread;

                dir += glm::vec3(Math::randomFloat(-spreadAmount, spreadAmount),
                                 Math::randomFloat(-spreadAmount, spreadAmount),
                                 Math::randomFloat(-spreadAmount, spreadAmount));
                dir = glm::normalize(dir);

                glm::vec3 mapHitPoint, mapHitNormal;
                bool hitWall = map.raycast(muzzle, dir, dist, mapHitPoint, mapHitNormal);

                glm::vec3 tracerEnd = muzzle + dir * dist;

                if (!hitWall)
                {
                    Math::AABB playerBox(playerPos + glm::vec3(-0.4f, 0.0f, -0.4f),
                                         playerPos + glm::vec3( 0.4f, 1.9f,  0.4f));
                    float hitDist = 0.0f;
                    if (playerBox.raycast(muzzle, dir, hitDist, dist + 1.0f))
                    {
                        int baseDmg = (it->getType() == EnemyType::Sniper) ? 42 :
                                      ((it->getType() == EnemyType::Sentinel) ? 22 : 14);
                        float dmgMult = (mDifficulty == Difficulty::Easy) ? 0.75f : ((mDifficulty == Difficulty::Hard) ? 1.35f : 1.0f);
                        int finalDmg = static_cast<int>(baseDmg * dmgMult);

                        player.takeDamage(finalDmg, it->getPosition());
                        tracerEnd = muzzle + dir * hitDist;
                    }
                }
                else
                {
                    tracerEnd = mapHitPoint;
                }

                tracers.addTracer(muzzle, tracerEnd, glm::vec4(1.0f, 0.25f, 0.15f, 1.0f), 0.035f, 0.18f);
                particles.spawn(muzzle, dir, 1, 3);
            }
        }

        if (it->isDead())
        {
            it = mEnemies.erase(it);
        }
        else
        {
            ++it;
        }
    }

    if (getAliveCount() < mTargetBotCount)
    {
        mRespawnTimer += dt;
        if (mRespawnTimer >= 2.0f)
        {
            spawnBot(map);
            mRespawnTimer = 0.0f;
        }
    }
}

bool EnemyManager::checkRayHit(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                               int damage, float& outHitDist, glm::vec3& outHitPoint, bool& outHeadshot,
                               EnemyType& outKilledType, bool& outKilled)
{
    float closestDist = maxDist;
    Enemy* closestEnemy = nullptr;
    bool isHead = false;

    for (auto& enemy : mEnemies)
    {
        if (!enemy.isAlive()) continue;

        float dist = 0.0f;
        bool head = false;
        if (enemy.checkHit(rayOrigin, rayDir, closestDist, dist, head))
        {
            if (dist < closestDist)
            {
                closestDist = dist;
                closestEnemy = &enemy;
                isHead = head;
            }
        }
    }

    if (closestEnemy)
    {
        outHitDist = closestDist;
        outHitPoint = rayOrigin + rayDir * closestDist;
        outHeadshot = isHead;
        outKilledType = closestEnemy->getType();

        outKilled = closestEnemy->takeDamage(damage, isHead, outHitPoint);
        return true;
    }

    return false;
}

void EnemyManager::render(const Shader& shader) const
{
    for (const auto& enemy : mEnemies)
    {
        enemy.render(shader);
    }
}
