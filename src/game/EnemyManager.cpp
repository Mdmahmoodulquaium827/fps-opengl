#include "game/EnemyManager.h"
#include "core/Audio.h"
#include "util/Math.h"
#include <algorithm>

void EnemyManager::reset(const Map& map, Difficulty difficulty, int targetBotCount)
{
    mEnemies.clear();
    mDifficulty = difficulty;
    mTargetBotCount = targetBotCount;
    mRespawnTimer = 0.0f;

    glm::vec3 playerSpawn = map.getPlayerSpawn();
    for (int i = 0; i < mTargetBotCount; ++i)
    {
        spawnBot(map, playerSpawn);
    }
}

void EnemyManager::spawnBot(const Map& map, const glm::vec3& playerPos)
{
    const auto& spawns = map.getEnemySpawns();
    if (spawns.empty()) return;

    // Filter safe spawns away from the player (> 14m) and preferably out of immediate LOS
    std::vector<int> preferred;
    std::vector<int> acceptable;
    for (int i = 0; i < static_cast<int>(spawns.size()); ++i)
    {
        float dist = glm::length(glm::vec2(spawns[i].x - playerPos.x, spawns[i].z - playerPos.z));
        if (dist >= 14.0f)
        {
            acceptable.push_back(i);
            if (!map.hasLineOfSight(spawns[i] + glm::vec3(0.0f, 1.5f, 0.0f), playerPos + glm::vec3(0.0f, 1.5f, 0.0f)))
            {
                preferred.push_back(i);
            }
        }
    }

    int chosenIdx = 0;
    if (!preferred.empty())
        chosenIdx = preferred[Math::randomInt(0, static_cast<int>(preferred.size()) - 1)];
    else if (!acceptable.empty())
        chosenIdx = acceptable[Math::randomInt(0, static_cast<int>(acceptable.size()) - 1)];
    else
        chosenIdx = Math::randomInt(0, static_cast<int>(spawns.size()) - 1);

    glm::vec3 pos = spawns[chosenIdx];
    for (int attempt = 0; attempt < 5; ++attempt)
    {
        glm::vec3 candidate = pos + glm::vec3(Math::randomFloat(-0.75f, 0.75f), 0.0f, Math::randomFloat(-0.75f, 0.75f));
        int cgx = static_cast<int>(std::floor(candidate.x / Map::TILE_SIZE));
        int cgz = static_cast<int>(std::floor(candidate.z / Map::TILE_SIZE));
        TileType ct = map.getTile(cgx, cgz);
        if (!map.isSolid(cgx, cgz) || ct == TileType::Platform)
        {
            pos = candidate;
            break;
        }
    }
    pos.y = map.getSupportHeight(pos.x, pos.z, 0.35f, 2.2f);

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
    float targetHeight = player.isCrouching() ? 0.90f : 1.30f;
    glm::vec3 playerChest = playerPos + glm::vec3(0.0f, targetHeight, 0.0f);

    for (auto it = mEnemies.begin(); it != mEnemies.end();)
    {
        bool wasAlive = it->isAlive();
        it->update(dt, playerPos, map);

        if (wasAlive && !it->isAlive())
        {
            particles.spawnEliminationBurst(it->getPosition(), glm::vec4(0.0f, 0.95f, 0.9f, 1.0f), 30);

            int pTypeRoll = Math::randomInt(0, 2);
            pickups.emplace_back(static_cast<PickupType>(pTypeRoll), it->getPosition());
        }

        // Consume single shot event (framerate-independent, fixes high-FPS multi-shot bug!)
        if (it->isAlive() && it->consumeJustShot())
        {
            glm::vec3 muzzle = it->getMuzzlePosition();
            glm::vec3 toPlayer = playerChest - muzzle;
            float dist = glm::length(toPlayer);

            if (dist > 0.1f)
            {
                float sfxVol = std::clamp(1.0f - dist / 55.0f, 0.15f, 0.70f);
                Audio::play(SoundEffect::EnemyShot, sfxVol);

                glm::vec3 dir = glm::normalize(toPlayer);

                float baseSpread = (it->getType() == EnemyType::Sniper) ? 0.022f : 0.062f;
                float diffSpread = (mDifficulty == Difficulty::Easy) ? 1.7f : ((mDifficulty == Difficulty::Hard) ? 0.55f : 1.0f);
                float spreadAmount = baseSpread * diffSpread;

                dir += glm::vec3(Math::randomFloat(-spreadAmount, spreadAmount),
                                 Math::randomFloat(-spreadAmount, spreadAmount),
                                 Math::randomFloat(-spreadAmount, spreadAmount));
                dir = glm::normalize(dir);

                glm::vec3 mapHitPoint, mapHitNormal;
                float wallDist = dist + 2.0f;
                bool hitWall = map.raycast(muzzle, dir, dist + 2.0f, mapHitPoint, mapHitNormal, &wallDist);

                glm::vec3 tracerEnd = hitWall ? mapHitPoint : (muzzle + dir * (dist + 2.0f));

                float playerTopY = player.isCrouching() ? 1.20f : 1.85f;
                Math::AABB playerBox(playerPos + glm::vec3(-0.36f, 0.0f, -0.36f),
                                     playerPos + glm::vec3( 0.36f, playerTopY, 0.36f));
                float hitDist = 0.0f;
                if (playerBox.raycast(muzzle, dir, hitDist, hitWall ? wallDist : (dist + 2.0f)))
                {
                    // Reduced enemy damage across all bot classes and difficulties!
                    int baseDmg = 6;
                    switch (it->getType())
                    {
                        case EnemyType::Scout:    baseDmg = 6;  break;
                        case EnemyType::Enforcer: baseDmg = 5;  break;
                        case EnemyType::Sentinel: baseDmg = 8;  break;
                        case EnemyType::Sniper:   baseDmg = 15; break;
                    }

                    float dmgMult = (mDifficulty == Difficulty::Easy) ? 0.55f :
                                    ((mDifficulty == Difficulty::Hard) ? 1.15f : 0.85f);
                    int finalDmg = std::max(2, static_cast<int>(std::round(baseDmg * dmgMult)));

                    player.takeDamage(finalDmg, it->getPosition());
                    tracerEnd = muzzle + dir * hitDist;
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

    // Bot-vs-bot separation so bots don't merge into each other in corridors
    const float minSep = 0.82f;
    for (size_t i = 0; i < mEnemies.size(); ++i)
    {
        if (!mEnemies[i].isAlive()) continue;
        for (size_t j = i + 1; j < mEnemies.size(); ++j)
        {
            if (!mEnemies[j].isAlive()) continue;
            glm::vec3 diff = mEnemies[i].getPosition() - mEnemies[j].getPosition();
            diff.y = 0.0f;
            float d = glm::length(diff);
            if (d > 0.001f && d < minSep)
            {
                glm::vec3 push = (diff / d) * ((minSep - d) * 0.5f);
                mEnemies[i].applySeparation(push, map);
                mEnemies[j].applySeparation(-push, map);
            }
        }
    }

    if (getAliveCount() < mTargetBotCount)
    {
        mRespawnTimer += dt;
        if (mRespawnTimer >= 2.0f)
        {
            spawnBot(map, playerPos);
            mRespawnTimer = 0.0f;
        }
    }
}

bool EnemyManager::checkRayHit(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                               int damageBody, int damageHead, float falloffFactor,
                               float& outHitDist, glm::vec3& outHitPoint, bool& outHeadshot,
                               bool& outHitShield, EnemyType& outKilledType, bool& outKilled)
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

        int rawDmg = isHead ? damageHead : damageBody;
        // Apply range damage falloff beyond 30m
        if (closestDist > 30.0f)
        {
            rawDmg = std::max(10, static_cast<int>(std::round(rawDmg * falloffFactor)));
        }

        outKilled = closestEnemy->takeDamage(rawDmg, outHitShield);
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
