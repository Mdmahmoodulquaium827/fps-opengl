#include "world/Map.h"
#include <cmath>
#include <algorithm>

Map::Map()
    : mTiles(WIDTH * HEIGHT, TileType::Empty)
{
}

void Map::clear()
{
    std::fill(mTiles.begin(), mTiles.end(), TileType::Empty);
    mEnemySpawns.clear();
}

void Map::setTile(int x, int z, TileType type)
{
    if (x >= 0 && x < WIDTH && z >= 0 && z < HEIGHT)
    {
        mTiles[z * WIDTH + x] = type;
    }
}

TileType Map::getTile(int x, int z) const
{
    if (x < 0 || x >= WIDTH || z < 0 || z >= HEIGHT)
        return TileType::Wall;
    return mTiles[z * WIDTH + x];
}

bool Map::isSolid(int x, int z) const
{
    TileType t = getTile(x, z);
    return t == TileType::Wall || t == TileType::RadianiteBox ||
           t == TileType::MetalBox || t == TileType::Pillar ||
           t == TileType::Teleporter || t == TileType::Tree ||
           t == TileType::PalmTree || t == TileType::LampPost ||
           t == TileType::Barrel || t == TileType::Planter;
}

bool Map::isSolidAt(float worldX, float worldZ) const
{
    int gx = static_cast<int>(std::floor(worldX / TILE_SIZE));
    int gz = static_cast<int>(std::floor(worldZ / TILE_SIZE));
    return isSolid(gx, gz);
}

glm::vec3 Map::resolveCollision(const glm::vec3& currentPos, const glm::vec3& desiredMove, float radius) const
{
    glm::vec3 newPos = currentPos;

    // Test X movement
    float targetX = currentPos.x + desiredMove.x;
    int minGX = static_cast<int>(std::floor((targetX - radius) / TILE_SIZE));
    int maxGX = static_cast<int>(std::floor((targetX + radius) / TILE_SIZE));
    int minGZ = static_cast<int>(std::floor((currentPos.z - radius) / TILE_SIZE));
    int maxGZ = static_cast<int>(std::floor((currentPos.z + radius) / TILE_SIZE));

    bool collideX = false;
    for (int gz = minGZ; gz <= maxGZ && !collideX; ++gz)
    {
        for (int gx = minGX; gx <= maxGX && !collideX; ++gx)
        {
            if (isSolid(gx, gz))
            {
                collideX = true;
            }
        }
    }
    if (!collideX)
    {
        newPos.x = targetX;
    }

    // Test Z movement
    float targetZ = currentPos.z + desiredMove.z;
    minGX = static_cast<int>(std::floor((newPos.x - radius) / TILE_SIZE));
    maxGX = static_cast<int>(std::floor((newPos.x + radius) / TILE_SIZE));
    minGZ = static_cast<int>(std::floor((targetZ - radius) / TILE_SIZE));
    maxGZ = static_cast<int>(std::floor((targetZ + radius) / TILE_SIZE));

    bool collideZ = false;
    for (int gz = minGZ; gz <= maxGZ && !collideZ; ++gz)
    {
        for (int gx = minGX; gx <= maxGX && !collideZ; ++gx)
        {
            if (isSolid(gx, gz))
            {
                collideZ = true;
            }
        }
    }
    if (!collideZ)
    {
        newPos.z = targetZ;
    }

    return newPos;
}

bool Map::raycast(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                  glm::vec3& hitPoint, glm::vec3& hitNormal) const
{
    float step = 0.1f;
    float traveled = 0.0f;
    glm::vec3 current = rayOrigin;
    glm::vec3 prev = current;

    while (traveled < maxDist)
    {
        current += rayDir * step;
        traveled += step;

        if (current.y <= 0.0f)
        {
            hitPoint = current;
            hitPoint.y = 0.0f;
            hitNormal = glm::vec3(0.0f, 1.0f, 0.0f);
            return true;
        }

        int gx = static_cast<int>(std::floor(current.x / TILE_SIZE));
        int gz = static_cast<int>(std::floor(current.z / TILE_SIZE));

        if (gx < 0 || gx >= WIDTH || gz < 0 || gz >= HEIGHT)
        {
            hitPoint = current;
            hitNormal = -rayDir;
            return true;
        }

        TileType t = getTile(gx, gz);
        float h = WALL_HEIGHT;
        if (t == TileType::RadianiteBox || t == TileType::MetalBox) h = BOX_HEIGHT;
        else if (t == TileType::Barrel) h = 1.2f;
        else if (t == TileType::Planter) h = 0.9f;
        else if (t == TileType::Tree || t == TileType::PalmTree) h = 5.5f;
        else if (t == TileType::LampPost) h = 4.2f;

        if (isSolid(gx, gz) && current.y <= h)
        {
            hitPoint = current;
            int pgx = static_cast<int>(std::floor(prev.x / TILE_SIZE));
            int pgz = static_cast<int>(std::floor(prev.z / TILE_SIZE));

            if (pgx != gx)
                hitNormal = glm::vec3(pgx < gx ? -1.0f : 1.0f, 0.0f, 0.0f);
            else if (pgz != gz)
                hitNormal = glm::vec3(0.0f, 0.0f, pgz < gz ? -1.0f : 1.0f);
            else if (prev.y > h)
                hitNormal = glm::vec3(0.0f, 1.0f, 0.0f);
            else
                hitNormal = -rayDir;

            return true;
        }

        prev = current;
    }

    return false;
}

bool Map::hasLineOfSight(const glm::vec3& p1, const glm::vec3& p2) const
{
    glm::vec3 diff = p2 - p1;
    float dist = glm::length(diff);
    if (dist < 0.1f) return true;

    glm::vec3 dir = diff / dist;
    float step = 0.4f;
    int steps = static_cast<int>(dist / step);

    for (int i = 1; i < steps; ++i)
    {
        glm::vec3 check = p1 + dir * (i * step);
        if (isSolidAt(check.x, check.z))
        {
            int gx = static_cast<int>(std::floor(check.x / TILE_SIZE));
            int gz = static_cast<int>(std::floor(check.z / TILE_SIZE));
            TileType t = getTile(gx, gz);
            float h = WALL_HEIGHT;
            if (t == TileType::RadianiteBox || t == TileType::MetalBox) h = BOX_HEIGHT;
            else if (t == TileType::Barrel) h = 1.2f;
            else if (t == TileType::Planter) h = 0.9f;
            else if (t == TileType::Tree || t == TileType::PalmTree) h = 5.5f;

            if (check.y <= h)
                return false;
        }
    }
    return true;
}

std::string Map::getMapName() const
{
    switch (mMapId)
    {
        case MapId::Bind: return "BIND (Desert Sites A/B)";
        case MapId::Haven: return "HAVEN (Monastery Sites A/B/C)";
        case MapId::Ascent: return "ASCENT (Venice Mid & Sites)";
        default: return "FPS SHOOTER ARENA";
    }
}
