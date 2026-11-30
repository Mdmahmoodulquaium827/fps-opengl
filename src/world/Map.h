#pragma once

#include "util/Math.h"
#include <vector>
#include <cstdint>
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
    StepBox = 14,
    HalfWall = 15,
    Platform = 16,
    RampNorth = 17, // Slopes 0m (south edge) -> 2m (north edge)
    RampSouth = 18, // Slopes 0m (north edge) -> 2m (south edge)
    RampEast = 19,  // Slopes 0m (west edge)  -> 2m (east edge)
    RampWest = 20,  // Slopes 0m (east edge)  -> 2m (west edge)
    Archway = 21,   // Walkable passage below 2.85m with overhead masonry arch
    Fountain = 22   // Centerpiece Oasis Fountain / Monastery Shrine / Venetian Well
};

enum class FloorZone : uint8_t
{
    Primary = 0,   // Bind: Sand      | Haven: Slate      | Ascent: Cobble
    Secondary = 1, // Bind: Mosaic    | Haven: Grass      | Ascent: Travertine
    Interior = 2   // Bind: Lab Metal | Haven: Cedar Wood | Ascent: Checkered Marble
};

enum class WallStyle : uint8_t
{
    Primary = 0, // Bind: Sandstone | Haven: Monastery White/Crimson | Ascent: Venetian Brick
    Accent = 1   // Bind: Adobe     | Haven: Mossy Mountain Stone    | Ascent: Palazzo Stucco
};

enum class CeilingType : uint8_t
{
    None = 0,
    IndoorVault = 1,  // Solid architectural ceiling at WALL_HEIGHT
    MarketCanopy = 2, // Overhead striped cloth market/cafe awning
    PagodaRoof = 3    // Tiered monastery pavilion ceiling + exterior eaves
};

class Map
{
public:
    static constexpr int WIDTH = 48;
    static constexpr int HEIGHT = 48;
    static constexpr float TILE_SIZE = 2.0f;
    static constexpr float WALL_HEIGHT = 4.2f;
    static constexpr float PLATFORM_HEIGHT = 2.0f;
    static constexpr float BOX_HEIGHT = 2.0f;
    static constexpr float HALF_WALL_HEIGHT = 1.22f;
    static constexpr float STEP_HEIGHT = 1.0f;

    Map();

    void clear();

    void setTile(int x, int z, TileType type);
    TileType getTile(int x, int z) const;

    void setFloorZone(int x, int z, FloorZone zone);
    FloorZone getFloorZone(int x, int z) const;

    void setWallStyle(int x, int z, WallStyle style);
    WallStyle getWallStyle(int x, int z) const;

    void setCeiling(int x, int z, CeilingType ceiling);
    CeilingType getCeiling(int x, int z) const;

    static bool isRamp(TileType t);
    bool isSolid(int x, int z) const;
    bool isFullBlock(int x, int z) const;
    bool isSolidAt(float worldX, float worldZ) const;
    float getTileHeight(TileType t) const;

    // Swept circle-vs-prop/tile collision resolution with wall sliding and ramp/crate support
    glm::vec3 resolveCollision(const glm::vec3& currentPos, const glm::vec3& desiredMove, float radius = 0.35f) const;

    // Returns ground/ramp/platform/crate top height supporting an entity at (worldX, worldZ)
    float getSupportHeight(float worldX, float worldZ, float radius, float currentY) const;

    // Exact 3D Grid DDA raycast against walls, ramps, arches, props, ceilings, and ground
    bool raycast(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float maxDist,
                 glm::vec3& hitPoint, glm::vec3& hitNormal, float* outDist = nullptr) const;

    bool hasLineOfSight(const glm::vec3& p1, const glm::vec3& p2) const;

    // Elevation-aware Grid BFS pathfinding for bots (navigates doorways, ramps, and platforms)
    glm::vec3 findNextStep(const glm::vec3& fromPos, const glm::vec3& toPos) const;

    void setPlayerSpawn(const glm::vec3& pos) { mPlayerSpawn = pos; }
    const glm::vec3& getPlayerSpawn() const { return mPlayerSpawn; }

    void addEnemySpawn(const glm::vec3& pos) { mEnemySpawns.push_back(pos); }
    const std::vector<glm::vec3>& getEnemySpawns() const { return mEnemySpawns; }

    void addTeleporter(const glm::vec3& pos) { mTeleporters.push_back(pos); }
    const std::vector<glm::vec3>& getTeleporters() const { return mTeleporters; }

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
    static float sampleRampHeight(TileType t, float u, float v);
    bool collidesAt2D(float px, float pz, float py, float radius) const;
    bool raycastTile(int gx, int gz, const glm::vec3& rayOrigin, const glm::vec3& rayDir,
                     float maxDist, float& outT, glm::vec3& outNormal) const;

    std::vector<TileType> mTiles;
    std::vector<FloorZone> mFloorZones;
    std::vector<WallStyle> mWallStyles;
    std::vector<CeilingType> mCeilings;

    glm::vec3 mPlayerSpawn{24.0f * TILE_SIZE, 0.0f, 42.0f * TILE_SIZE};
    std::vector<glm::vec3> mEnemySpawns;
    std::vector<glm::vec3> mTeleporters;
    glm::vec3 mSiteAPos{0.0f};
    glm::vec3 mSiteBPos{0.0f};
    glm::vec3 mSiteCPos{0.0f};
    MapId mMapId = MapId::Bind;
};
