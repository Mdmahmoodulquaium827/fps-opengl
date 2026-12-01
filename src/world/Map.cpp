#include "world/Map.h"
#include <array>
#include <cmath>
#include <algorithm>
#include <limits>

Map::Map()
    : mTiles(WIDTH * HEIGHT, TileType::Empty)
    , mFloorZones(WIDTH * HEIGHT, FloorZone::Primary)
    , mWallStyles(WIDTH * HEIGHT, WallStyle::Primary)
    , mCeilings(WIDTH * HEIGHT, CeilingType::None)
{
}

void Map::clear()
{
    std::fill(mTiles.begin(), mTiles.end(), TileType::Empty);
    std::fill(mFloorZones.begin(), mFloorZones.end(), FloorZone::Primary);
    std::fill(mWallStyles.begin(), mWallStyles.end(), WallStyle::Primary);
    std::fill(mCeilings.begin(), mCeilings.end(), CeilingType::None);
    mEnemySpawns.clear();
    mTeleporters.clear();
    mSiteAPos = glm::vec3(0.0f);
    mSiteBPos = glm::vec3(0.0f);
    mSiteCPos = glm::vec3(0.0f);
}

void Map::setTile(int x, int z, TileType type)
{
    if (x >= 0 && x < WIDTH && z >= 0 && z < HEIGHT)
        mTiles[z * WIDTH + x] = type;
}

TileType Map::getTile(int x, int z) const
{
    if (x < 0 || x >= WIDTH || z < 0 || z >= HEIGHT)
        return TileType::Wall;
    return mTiles[z * WIDTH + x];
}

void Map::setFloorZone(int x, int z, FloorZone zone)
{
    if (x >= 0 && x < WIDTH && z >= 0 && z < HEIGHT)
        mFloorZones[z * WIDTH + x] = zone;
}

FloorZone Map::getFloorZone(int x, int z) const
{
    if (x < 0 || x >= WIDTH || z < 0 || z >= HEIGHT)
        return FloorZone::Primary;
    return mFloorZones[z * WIDTH + x];
}

void Map::setWallStyle(int x, int z, WallStyle style)
{
    if (x >= 0 && x < WIDTH && z >= 0 && z < HEIGHT)
        mWallStyles[z * WIDTH + x] = style;
}

WallStyle Map::getWallStyle(int x, int z) const
{
    if (x < 0 || x >= WIDTH || z < 0 || z >= HEIGHT)
        return WallStyle::Primary;
    return mWallStyles[z * WIDTH + x];
}

void Map::setCeiling(int x, int z, CeilingType ceiling)
{
    if (x >= 0 && x < WIDTH && z >= 0 && z < HEIGHT)
        mCeilings[z * WIDTH + x] = ceiling;
}

CeilingType Map::getCeiling(int x, int z) const
{
    if (x < 0 || x >= WIDTH || z < 0 || z >= HEIGHT)
        return CeilingType::None;
    return mCeilings[z * WIDTH + x];
}

bool Map::isRamp(TileType t)
{
    return t == TileType::RampNorth || t == TileType::RampSouth ||
           t == TileType::RampEast  || t == TileType::RampWest;
}

float Map::sampleRampHeight(TileType t, float u, float v)
{
    u = std::clamp(u, 0.0f, 1.0f);
    v = std::clamp(v, 0.0f, 1.0f);
    switch (t)
    {
        case TileType::RampNorth: return (1.0f - v) * PLATFORM_HEIGHT;
        case TileType::RampSouth: return v * PLATFORM_HEIGHT;
        case TileType::RampEast:  return u * PLATFORM_HEIGHT;
        case TileType::RampWest:  return (1.0f - u) * PLATFORM_HEIGHT;
        default:                  return 0.0f;
    }
}

bool Map::isFullBlock(int x, int z) const
{
    TileType t = getTile(x, z);
    return t == TileType::Wall || t == TileType::RadianiteBox ||
           t == TileType::MetalBox || t == TileType::StepBox ||
           t == TileType::HalfWall || t == TileType::Platform;
}

bool Map::isSolid(int x, int z) const
{
    TileType t = getTile(x, z);
    // Note: Teleporter and Archway are walkable ground tiles; Ramps are handled directionally
    return t == TileType::Wall || t == TileType::RadianiteBox ||
           t == TileType::MetalBox || t == TileType::Pillar ||
           t == TileType::StepBox || t == TileType::HalfWall ||
           t == TileType::Platform || t == TileType::Tree ||
           t == TileType::PalmTree || t == TileType::LampPost ||
           t == TileType::Barrel || t == TileType::Planter ||
           t == TileType::Fountain;
}

bool Map::isSolidAt(float worldX, float worldZ) const
{
    int gx = static_cast<int>(std::floor(worldX / TILE_SIZE));
    int gz = static_cast<int>(std::floor(worldZ / TILE_SIZE));
    return isSolid(gx, gz);
}

float Map::getTileHeight(TileType t) const
{
    switch (t)
    {
        case TileType::Wall:
        case TileType::Pillar:       return WALL_HEIGHT;
        case TileType::Platform:
        case TileType::RampNorth:
        case TileType::RampSouth:
        case TileType::RampEast:
        case TileType::RampWest:     return PLATFORM_HEIGHT;
        case TileType::RadianiteBox:
        case TileType::MetalBox:     return BOX_HEIGHT;
        case TileType::HalfWall:     return HALF_WALL_HEIGHT;
        case TileType::StepBox:      return STEP_HEIGHT;
        case TileType::Fountain:     return 1.35f;
        case TileType::Barrel:       return 1.15f;
        case TileType::Planter:      return 0.98f;
        case TileType::Tree:         return 4.8f;
        case TileType::PalmTree:     return 4.5f;
        case TileType::LampPost:     return 4.0f;
        default:                     return 0.0f;
    }
}

namespace
{

bool circleIntersectsAABB2D(float cx, float cz, float radius, float minX, float minZ, float maxX, float maxZ)
{
    float closestX = std::clamp(cx, minX, maxX);
    float closestZ = std::clamp(cz, minZ, maxZ);
    float dx = cx - closestX;
    float dz = cz - closestZ;
    return (dx * dx + dz * dz) < (radius * radius);
}

float propCylinderRadius(TileType t)
{
    switch (t)
    {
        case TileType::LampPost: return 0.18f;
        case TileType::PalmTree: return 0.24f;
        case TileType::Tree:     return 0.28f;
        case TileType::Barrel:   return 0.36f;
        default:                 return 0.0f;
    }
}

bool rayRampWedgeIntersect(const glm::vec3& ro, const glm::vec3& rd,
                           float wx, float wz, float ts, float maxH, TileType rampType,
                           float maxDist, float& outT, glm::vec3& outNormal)
{
    // First clip ray to the tile's bounding box [wx..wx+ts] x [0..maxH] x [wz..wz+ts]
    Math::AABB bounds(glm::vec3(wx, 0.0f, wz), glm::vec3(wx + ts, maxH, wz + ts));
    float boxT = 0.0f;
    glm::vec3 boxN(0.0f, 1.0f, 0.0f);
    if (!bounds.raycast(ro, rd, boxT, maxDist, &boxN))
        return false;

    // Slope plane equation: y - h(x, z) = 0 inside the cell
    // Check entry point on AABB first (side/back vertical wall of ramp)
    glm::vec3 pEntry = ro + rd * boxT;
    float uE = (pEntry.x - wx) / ts;
    float vE = (pEntry.z - wz) / ts;
    float hEntry = 0.0f;
    glm::vec3 slopeNormal(0.0f, 1.0f, 0.0f);

    if (rampType == TileType::RampNorth)
    {
        hEntry = (1.0f - std::clamp(vE, 0.0f, 1.0f)) * maxH;
        slopeNormal = glm::normalize(glm::vec3(0.0f, ts, maxH));
    }
    else if (rampType == TileType::RampSouth)
    {
        hEntry = std::clamp(vE, 0.0f, 1.0f) * maxH;
        slopeNormal = glm::normalize(glm::vec3(0.0f, ts, -maxH));
    }
    else if (rampType == TileType::RampEast)
    {
        hEntry = std::clamp(uE, 0.0f, 1.0f) * maxH;
        slopeNormal = glm::normalize(glm::vec3(-maxH, ts, 0.0f));
    }
    else // RampWest
    {
        hEntry = (1.0f - std::clamp(uE, 0.0f, 1.0f)) * maxH;
        slopeNormal = glm::normalize(glm::vec3(maxH, ts, 0.0f));
    }

    if (pEntry.y <= hEntry + 1e-3f && boxN.y < 0.5f)
    {
        outT = boxT;
        outNormal = boxN;
        return true;
    }

    // Intersect ray with the inclined ramp plane directly
    glm::vec3 planePt(wx + ts * 0.5f, maxH * 0.5f, wz + ts * 0.5f);
    float denom = glm::dot(rd, slopeNormal);
    if (std::abs(denom) > 1e-6f)
    {
        float tPlane = glm::dot(planePt - ro, slopeNormal) / denom;
        if (tPlane >= 0.0f && tPlane <= maxDist)
        {
            glm::vec3 hp = ro + rd * tPlane;
            if (hp.x >= wx - 1e-3f && hp.x <= wx + ts + 1e-3f &&
                hp.z >= wz - 1e-3f && hp.z <= wz + ts + 1e-3f &&
                hp.y >= -1e-3f && hp.y <= maxH + 1e-3f)
            {
                outT = tPlane;
                outNormal = (denom < 0.0f) ? slopeNormal : -slopeNormal;
                return true;
            }
        }
    }
    return false;
}

} // namespace

bool Map::collidesAt2D(float px, float pz, float py, float radius) const
{
    int minGX = static_cast<int>(std::floor((px - radius) / TILE_SIZE));
    int maxGX = static_cast<int>(std::floor((px + radius) / TILE_SIZE));
    int minGZ = static_cast<int>(std::floor((pz - radius) / TILE_SIZE));
    int maxGZ = static_cast<int>(std::floor((pz + radius) / TILE_SIZE));

    for (int gz = minGZ; gz <= maxGZ; ++gz)
    {
        for (int gx = minGX; gx <= maxGX; ++gx)
        {
            TileType t = getTile(gx, gz);
            float wx = gx * TILE_SIZE;
            float wz = gz * TILE_SIZE;

            if (isRamp(t))
            {
                if (circleIntersectsAABB2D(px, pz, radius, wx, wz, wx + TILE_SIZE, wz + TILE_SIZE))
                {
                    float u = (px - wx) / TILE_SIZE;
                    float v = (pz - wz) / TILE_SIZE;
                    float rampH = sampleRampHeight(t, u, v);
                    // Allow smooth walking up/down the sloped ramp surface, block walking into high side/back walls
                    if (py + 0.55f < rampH)
                        return true;
                }
                continue;
            }

            if (!isSolid(gx, gz)) continue;

            float h = getTileHeight(t);
            // Step-up tolerance (0.38m lets entities step cleanly off ramp tops onto 2.0m Platforms)
            float stepTol = (t == TileType::Platform) ? 0.38f : 0.16f;
            if (py >= h - stepTol) continue;

            float cx = wx + TILE_SIZE * 0.5f;
            float cz = wz + TILE_SIZE * 0.5f;

            if (isFullBlock(gx, gz))
            {
                if (circleIntersectsAABB2D(px, pz, radius, wx, wz, wx + TILE_SIZE, wz + TILE_SIZE))
                    return true;
            }
            else if (t == TileType::Pillar)
            {
                float half = 0.52f;
                if (circleIntersectsAABB2D(px, pz, radius, cx - half, cz - half, cx + half, cz + half))
                    return true;
            }
            else if (t == TileType::Planter)
            {
                float half = 0.58f;
                if (circleIntersectsAABB2D(px, pz, radius, cx - half, cz - half, cx + half, cz + half))
                    return true;
            }
            else if (t == TileType::Fountain)
            {
                float half = 0.80f;
                if (circleIntersectsAABB2D(px, pz, radius, cx - half, cz - half, cx + half, cz + half))
                    return true;
            }
            else
            {
                float cylR = propCylinderRadius(t);
                if (cylR > 0.0f)
                {
                    float dx = px - cx;
                    float dz = pz - cz;
                    float sumR = radius + cylR;
                    if (dx * dx + dz * dz < sumR * sumR)
                        return true;
                }
            }
        }
    }
    return false;
}

glm::vec3 Map::resolveCollision(const glm::vec3& currentPos, const glm::vec3& desiredMove, float radius) const
{
    glm::vec3 newPos = currentPos;

    float targetX = currentPos.x + desiredMove.x;
    if (!collidesAt2D(targetX, currentPos.z, currentPos.y, radius))
    {
        newPos.x = targetX;
    }

    float targetZ = currentPos.z + desiredMove.z;
    if (!collidesAt2D(newPos.x, targetZ, currentPos.y, radius))
    {
        newPos.z = targetZ;
    }

    return newPos;
}

float Map::getSupportHeight(float worldX, float worldZ, float radius, float currentY) const
{
    float supportY = 0.0f;
    float checkR = radius * 0.82f;

    // First check exact tile under center for smooth continuous ramp elevation
    int centerGX = static_cast<int>(std::floor(worldX / TILE_SIZE));
    int centerGZ = static_cast<int>(std::floor(worldZ / TILE_SIZE));
    TileType centerTile = getTile(centerGX, centerGZ);
    if (isRamp(centerTile))
    {
        float u = (worldX - centerGX * TILE_SIZE) / TILE_SIZE;
        float v = (worldZ - centerGZ * TILE_SIZE) / TILE_SIZE;
        float rampH = sampleRampHeight(centerTile, u, v);
        if (rampH <= currentY + 0.55f)
        {
            supportY = std::max(supportY, rampH);
        }
    }

    int minGX = static_cast<int>(std::floor((worldX - checkR) / TILE_SIZE));
    int maxGX = static_cast<int>(std::floor((worldX + checkR) / TILE_SIZE));
    int minGZ = static_cast<int>(std::floor((worldZ - checkR) / TILE_SIZE));
    int maxGZ = static_cast<int>(std::floor((worldZ + checkR) / TILE_SIZE));

    for (int gz = minGZ; gz <= maxGZ; ++gz)
    {
        for (int gx = minGX; gx <= maxGX; ++gx)
        {
            TileType t = getTile(gx, gz);
            if (isRamp(t))
            {
                float wx = gx * TILE_SIZE;
                float wz = gz * TILE_SIZE;
                if (circleIntersectsAABB2D(worldX, worldZ, checkR, wx, wz, wx + TILE_SIZE, wz + TILE_SIZE))
                {
                    float u = (worldX - wx) / TILE_SIZE;
                    float v = (worldZ - wz) / TILE_SIZE;
                    float rh = sampleRampHeight(t, u, v);
                    if (rh <= currentY + 0.55f && rh > supportY)
                        supportY = rh;
                }
                continue;
            }

            if (t != TileType::Platform && t != TileType::StepBox &&
                t != TileType::RadianiteBox && t != TileType::MetalBox &&
                t != TileType::HalfWall && t != TileType::Planter &&
                t != TileType::Barrel && t != TileType::Fountain)
            {
                continue;
            }

            float h = getTileHeight(t);
            float maxStepUp = (t == TileType::Platform) ? 0.40f : 0.20f;
            if (h > currentY + maxStepUp) continue;

            float wx = gx * TILE_SIZE;
            float wz = gz * TILE_SIZE;
            float cx = wx + TILE_SIZE * 0.5f;
            float cz = wz + TILE_SIZE * 0.5f;

            bool overlaps = false;
            if (isFullBlock(gx, gz))
            {
                overlaps = circleIntersectsAABB2D(worldX, worldZ, checkR, wx, wz, wx + TILE_SIZE, wz + TILE_SIZE);
            }
            else if (t == TileType::Planter)
            {
                overlaps = circleIntersectsAABB2D(worldX, worldZ, checkR, cx - 0.58f, cz - 0.58f, cx + 0.58f, cz + 0.58f);
            }
            else if (t == TileType::Fountain)
            {
                overlaps = circleIntersectsAABB2D(worldX, worldZ, checkR, cx - 0.80f, cz - 0.80f, cx + 0.80f, cz + 0.80f);
            }
            else if (t == TileType::Barrel)
            {
                float dx = worldX - cx;
                float dz = worldZ - cz;
                float sumR = checkR + 0.36f;
                overlaps = (dx * dx + dz * dz < sumR * sumR);
            }

            if (overlaps && h > supportY)
            {
                supportY = h;
            }
        }
    }

    return supportY;
}

bool Map::raycastTile(int gx, int gz, const glm::vec3& rayOrigin, const glm::vec3& rayDir,
                      float maxDist, float& outT, glm::vec3& outNormal) const
{
    TileType t = getTile(gx, gz);
    float wx = gx * TILE_SIZE;
    float wz = gz * TILE_SIZE;
    float cx = wx + TILE_SIZE * 0.5f;
    float cz = wz + TILE_SIZE * 0.5f;

    if (t == TileType::Archway)
    {
        Math::AABB lintel(glm::vec3(wx, 2.85f, wz), glm::vec3(wx + TILE_SIZE, WALL_HEIGHT, wz + TILE_SIZE));
        return lintel.raycast(rayOrigin, rayDir, outT, maxDist, &outNormal);
    }

    if (isRamp(t))
    {
        return rayRampWedgeIntersect(rayOrigin, rayDir, wx, wz, TILE_SIZE, PLATFORM_HEIGHT, t, maxDist, outT, outNormal);
    }

    if (!isSolid(gx, gz)) return false;

    float h = getTileHeight(t);

    if (isFullBlock(gx, gz))
    {
        Math::AABB box(glm::vec3(wx, 0.0f, wz), glm::vec3(wx + TILE_SIZE, h, wz + TILE_SIZE));
        return box.raycast(rayOrigin, rayDir, outT, maxDist, &outNormal);
    }
    else if (t == TileType::Pillar)
    {
        Math::AABB col(glm::vec3(cx - 0.52f, 0.0f, cz - 0.52f), glm::vec3(cx + 0.52f, h, cz + 0.52f));
        return col.raycast(rayOrigin, rayDir, outT, maxDist, &outNormal);
    }
    else if (t == TileType::Planter)
    {
        Math::AABB box(glm::vec3(cx - 0.58f, 0.0f, cz - 0.58f), glm::vec3(cx + 0.58f, h, cz + 0.58f));
        return box.raycast(rayOrigin, rayDir, outT, maxDist, &outNormal);
    }
    else if (t == TileType::Fountain)
    {
        Math::AABB box(glm::vec3(cx - 0.80f, 0.0f, cz - 0.80f), glm::vec3(cx + 0.80f, h, cz + 0.80f));
        return box.raycast(rayOrigin, rayDir, outT, maxDist, &outNormal);
    }
    else
    {
        float cylR = propCylinderRadius(t);
        if (cylR > 0.0f)
        {
            return Math::rayCylinderIntersect(rayOrigin, rayDir, glm::vec3(cx, 0.0f, cz), cylR, h, maxDist, outT, outNormal);
        }
    }
    return false;
}

bool Map::raycast(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                  glm::vec3& hitPoint, glm::vec3& hitNormal, float* outDist) const
{
    float bestT = maxDist + 1.0f;
    glm::vec3 bestNormal(0.0f, 1.0f, 0.0f);
    bool hit = false;

    // Ground plane intersection (y = 0)
    if (rayDir.y < -1e-6f && rayOrigin.y > 0.0f)
    {
        float tGround = -rayOrigin.y / rayDir.y;
        if (tGround >= 0.0f && tGround <= maxDist)
        {
            bestT = tGround;
            bestNormal = glm::vec3(0.0f, 1.0f, 0.0f);
            hit = true;
        }
    }

    // Indoor ceiling plane intersection (y = WALL_HEIGHT)
    if (rayDir.y > 1e-6f && rayOrigin.y < WALL_HEIGHT)
    {
        float tCeil = (WALL_HEIGHT - rayOrigin.y) / rayDir.y;
        if (tCeil >= 0.0f && tCeil <= std::min(maxDist, bestT))
        {
            glm::vec3 cp = rayOrigin + rayDir * tCeil;
            int cgx = static_cast<int>(std::floor(cp.x / TILE_SIZE));
            int cgz = static_cast<int>(std::floor(cp.z / TILE_SIZE));
            CeilingType ct = getCeiling(cgx, cgz);
            if (ct == CeilingType::IndoorVault || ct == CeilingType::PagodaRoof)
            {
                bestT = tCeil;
                bestNormal = glm::vec3(0.0f, -1.0f, 0.0f);
                hit = true;
            }
        }
    }

    // 2D Amanatides & Woo DDA traversal across XZ grid cells
    int gx = static_cast<int>(std::floor(rayOrigin.x / TILE_SIZE));
    int gz = static_cast<int>(std::floor(rayOrigin.z / TILE_SIZE));

    int stepX = (rayDir.x >= 0.0f) ? 1 : -1;
    int stepZ = (rayDir.z >= 0.0f) ? 1 : -1;

    float invDx = (std::abs(rayDir.x) > 1e-6f) ? std::abs(TILE_SIZE / rayDir.x) : 1e30f;
    float invDz = (std::abs(rayDir.z) > 1e-6f) ? std::abs(TILE_SIZE / rayDir.z) : 1e30f;

    float nextBoundaryX = (stepX > 0) ? ((gx + 1) * TILE_SIZE) : (gx * TILE_SIZE);
    float nextBoundaryZ = (stepZ > 0) ? ((gz + 1) * TILE_SIZE) : (gz * TILE_SIZE);

    float tMaxX = (std::abs(rayDir.x) > 1e-6f) ? ((nextBoundaryX - rayOrigin.x) / rayDir.x) : 1e30f;
    float tMaxZ = (std::abs(rayDir.z) > 1e-6f) ? ((nextBoundaryZ - rayOrigin.z) / rayDir.z) : 1e30f;

    float tCurrent = 0.0f;
    int maxSteps = WIDTH + HEIGHT + 8;

    for (int step = 0; step < maxSteps && tCurrent <= std::min(maxDist, bestT); ++step)
    {
        if (gx < 0 || gx >= WIDTH || gz < 0 || gz >= HEIGHT)
        {
            if (tCurrent <= bestT && tCurrent <= maxDist)
            {
                bestT = tCurrent;
                bestNormal = -rayDir;
                hit = true;
            }
            break;
        }

        float tileT = 0.0f;
        glm::vec3 tileNorm(0.0f);
        if (raycastTile(gx, gz, rayOrigin, rayDir, std::min(maxDist, bestT), tileT, tileNorm))
        {
            if (tileT < bestT)
            {
                bestT = tileT;
                bestNormal = tileNorm;
                hit = true;
                if (getTile(gx, gz) == TileType::Wall)
                    break;
            }
        }

        if (tMaxX < tMaxZ)
        {
            tCurrent = tMaxX;
            tMaxX += invDx;
            gx += stepX;
        }
        else
        {
            tCurrent = tMaxZ;
            tMaxZ += invDz;
            gz += stepZ;
        }
    }

    if (hit)
    {
        hitPoint = rayOrigin + rayDir * bestT;
        hitNormal = bestNormal;
        if (outDist) *outDist = bestT;
    }
    return hit;
}

bool Map::hasLineOfSight(const glm::vec3& p1, const glm::vec3& p2) const
{
    glm::vec3 diff = p2 - p1;
    float dist = glm::length(diff);
    if (dist < 0.1f) return true;

    glm::vec3 dir = diff / dist;
    glm::vec3 hitPt, hitNorm;
    return !raycast(p1, dir, dist - 0.15f, hitPt, hitNorm);
}

namespace
{

// Checks whether a bot can traverse directly between adjacent cells (ax, az) <-> (bx, bz)
// respecting ground vs. ramp low-entry vs. ramp high-exit vs. 2m platform!
bool canBotStepSymmetric(const Map& map, int ax, int az, int bx, int bz, bool allowEndSolid)
{
    TileType ta = map.getTile(ax, az);
    TileType tb = map.getTile(bx, bz);

    bool aWalkGround = !map.isSolid(ax, az) && !Map::isRamp(ta);
    bool bWalkGround = !map.isSolid(bx, bz) && !Map::isRamp(tb);
    if (allowEndSolid && !Map::isRamp(ta) && ta != TileType::Platform) aWalkGround = true;

    // Ground <-> Ground
    if (aWalkGround && bWalkGround)
        return true;

    // Platform <-> Platform
    if (ta == TileType::Platform && tb == TileType::Platform)
        return true;

    int dx = bx - ax;
    int dz = bz - az;
    bool cardinal = (std::abs(dx) + std::abs(dz)) == 1;
    if (!cardinal)
        return false; // Require straight entry/exit on ramps and platforms

    // Helper: check if cell (rx, rz) is a ramp whose low end faces (ox, oz) or high end faces (ox, oz)
    auto rampConnectsGround = [](TileType rt, int rx, int rz, int gx, int gz) {
        if (rt == TileType::RampNorth) return (gx == rx && gz == rz + 1); // South is low (0m)
        if (rt == TileType::RampSouth) return (gx == rx && gz == rz - 1); // North is low (0m)
        if (rt == TileType::RampEast)  return (gx == rx - 1 && gz == rz); // West is low (0m)
        if (rt == TileType::RampWest)  return (gx == rx + 1 && gz == rz); // East is low (0m)
        return false;
    };

    auto rampConnectsPlatform = [](TileType rt, int rx, int rz, int px, int pz) {
        if (rt == TileType::RampNorth) return (px == rx && pz == rz - 1); // North is high (2m)
        if (rt == TileType::RampSouth) return (px == rx && pz == rz + 1); // South is high (2m)
        if (rt == TileType::RampEast)  return (px == rx + 1 && pz == rz); // East is high (2m)
        if (rt == TileType::RampWest)  return (px == rx - 1 && pz == rz); // West is high (2m)
        return false;
    };

    // Ramp <-> Ramp (parallel/chained ramps)
    if (Map::isRamp(ta) && ta == tb)
        return true;

    // Ground <-> Ramp
    if (Map::isRamp(ta) && bWalkGround)
        return rampConnectsGround(ta, ax, az, bx, bz);
    if (Map::isRamp(tb) && aWalkGround)
        return rampConnectsGround(tb, bx, bz, ax, az);

    // Platform <-> Ramp
    if (Map::isRamp(ta) && tb == TileType::Platform)
        return rampConnectsPlatform(ta, ax, az, bx, bz);
    if (Map::isRamp(tb) && ta == TileType::Platform)
        return rampConnectsPlatform(tb, bx, bz, ax, az);

    return false;
}

} // namespace

glm::vec3 Map::findNextStep(const glm::vec3& fromPos, const glm::vec3& toPos) const
{
    int sx = std::clamp(static_cast<int>(std::floor(fromPos.x / TILE_SIZE)), 1, WIDTH - 2);
    int sz = std::clamp(static_cast<int>(std::floor(fromPos.z / TILE_SIZE)), 1, HEIGHT - 2);
    int tx = std::clamp(static_cast<int>(std::floor(toPos.x / TILE_SIZE)), 1, WIDTH - 2);
    int tz = std::clamp(static_cast<int>(std::floor(toPos.z / TILE_SIZE)), 1, HEIGHT - 2);

    // If player is standing on a small crate/cover prop, snap target to nearest walkable/platform neighbor
    if (isSolid(tx, tz) && getTile(tx, tz) != TileType::Platform)
    {
        constexpr int ndx[4] = {1, -1, 0, 0};
        constexpr int ndz[4] = {0, 0, 1, -1};
        for (int i = 0; i < 4; ++i)
        {
            int cx = tx + ndx[i];
            int cz = tz + ndz[i];
            if (!isSolid(cx, cz) || getTile(cx, cz) == TileType::Platform || isRamp(getTile(cx, cz)))
            {
                tx = cx;
                tz = cz;
                break;
            }
        }
    }

    if (sx == tx && sz == tz) return toPos;

    // Reverse BFS from target -> start so nextCell[start] directly gives the next tile!
    constexpr int N = WIDTH * HEIGHT;
    std::array<int16_t, N> nextCell;
    nextCell.fill(-1);

    std::array<int16_t, N> queue;
    int head = 0, tail = 0;

    int targetIdx = tz * WIDTH + tx;
    int startIdx = sz * WIDTH + sx;

    nextCell[targetIdx] = static_cast<int16_t>(targetIdx);
    queue[tail++] = static_cast<int16_t>(targetIdx);

    constexpr int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
    constexpr int dz[8] = {0, 0, 1, -1, 1, -1, 1, -1};

    while (head < tail)
    {
        int cur = queue[head++];
        if (cur == startIdx) break;

        int cx = cur % WIDTH;
        int cz = cur / WIDTH;

        for (int dir = 0; dir < 8; ++dir)
        {
            int nx = cx + dx[dir];
            int nz = cz + dz[dir];
            if (nx < 1 || nx >= WIDTH - 1 || nz < 1 || nz >= HEIGHT - 1) continue;

            int nIdx = nz * WIDTH + nx;
            if (nextCell[nIdx] != -1) continue;

            if (!canBotStepSymmetric(*this, nx, nz, cx, cz, nIdx == startIdx))
                continue;

            // Prevent diagonal corner-cutting around wall/prop corners
            if (dir >= 4)
            {
                if (isSolid(cx + dx[dir], cz) || isSolid(cx, cz + dz[dir]) ||
                    isRamp(getTile(cx + dx[dir], cz)) || isRamp(getTile(cx, cz + dz[dir])))
                {
                    continue;
                }
            }

            nextCell[nIdx] = static_cast<int16_t>(cur);
            queue[tail++] = static_cast<int16_t>(nIdx);
        }
    }

    int stepIdx = nextCell[startIdx];
    if (stepIdx == -1 || stepIdx == startIdx)
        return toPos;

    int stepX = stepIdx % WIDTH;
    int stepZ = stepIdx / WIDTH;
    return glm::vec3((stepX + 0.5f) * TILE_SIZE, 0.0f, (stepZ + 0.5f) * TILE_SIZE);
}

std::string Map::getMapName() const
{
    switch (mMapId)
    {
        case MapId::Bind: return "BIND (Moroccan Outpost & Teleporters)";
        case MapId::Haven: return "HAVEN (3-Site Highland Monastery)";
        case MapId::Ascent: return "ASCENT (Venetian Piazza & Catwalk)";
        default: return "FPS SHOOTER ARENA";
    }
}
