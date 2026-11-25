#pragma once

#include "util/Math.h"
#include <vector>
#include <glm/glm.hpp>
#include <string>

enum class MapId
{
    Bind = 0,
    Haven = 1,
    Ascent = 2
};

enum class Difficulty
{
    Easy = 0,
    Medium = 1,
    Hard = 2
};

enum class TileType : uint8_t
{
    Empty = 0,
    Wall = 1,
    RadianiteBox = 2,
    MetalBox = 3,
    Pillar = 4,
    SiteA = 5,
    SiteB = 6,
    SiteC = 7,
    Teleporter = 8,
    Tree = 9,
    PalmTree = 10,
    LampPost = 11,
    Barrel = 12,
    Planter = 13,
    IndoorCeiling = 14
};

class Map
{
public:
    static constexpr int WIDTH = 42;
    static constexpr int HEIGHT = 42;
    static constexpr float TILE_SIZE = 2.0f;
    static constexpr float WALL_HEIGHT = 4.0f;
    static constexpr float BOX_HEIGHT = 2.0f;

    Map();

    void clear();
    void setTile(int x, int z, TileType type);
    TileType getTile(int x, int z) const;
    bool isSolid(int x, int z) const;
    bool isSolidAt(float worldX, float worldZ) const;

    // Swept circle-tile collision resolution with wall sliding
    glm::vec3 resolveCollision(const glm::vec3& currentPos, const glm::vec3& desiredMove, float radius = 0.35f) const;

    // Raycast against solid tiles (DDA)
    bool raycast(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                 glm::vec3& hitPoint, glm::vec3& hitNormal) const;

    bool hasLineOfSight(const glm::vec3& p1, const glm::vec3& p2) const;

    void setPlayerSpawn(const glm::vec3& pos) { mPlayerSpawn = pos; }
    const glm::vec3& getPlayerSpawn() const { return mPlayerSpawn; }

    void addEnemySpawn(const glm::vec3& pos) { mEnemySpawns.push_back(pos); }
    const std::vector<glm::vec3>& getEnemySpawns() const { return mEnemySpawns; }

    void setSiteAPos(const glm::vec3& pos) { mSiteAPos = pos; }
    void setSiteBPos(const glm::vec3& pos) { mSiteBPos = pos; }
    void setSiteCPos(const glm::vec3& pos) { mSiteCPos = pos; }

    const glm::vec3& getSiteAPos() const { return mSiteAPos; }
    const glm::vec3& getSiteBPos() const { return mSiteBPos; }
    const glm::vec3& getSiteCPos() const { return mSiteCPos; }

    MapId getMapId() const { return mMapId; }
    void setMapId(MapId id) { mMapId = id; }
    std::string getMapName() const;

private:
    std::vector<TileType> mTiles;
    glm::vec3 mPlayerSpawn{20.0f * TILE_SIZE, 0.0f, 20.0f * TILE_SIZE};
    std::vector<glm::vec3> mEnemySpawns;
    glm::vec3 mSiteAPos{0.0f};
    glm::vec3 mSiteBPos{0.0f};
    glm::vec3 mSiteCPos{0.0f};
    MapId mMapId = MapId::Bind;
};
