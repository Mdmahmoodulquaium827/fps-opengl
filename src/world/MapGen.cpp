#include "world/MapGen.h"
#include <algorithm>
#include <cmath>

namespace
{

// Fill entire grid with solid architectural walls so carved rooms/lanes have zero empty dead space
void fillSolidBase(Map& map, WallStyle defaultWall)
{
    for (int z = 0; z < Map::HEIGHT; ++z)
    {
        for (int x = 0; x < Map::WIDTH; ++x)
        {
            map.setTile(x, z, TileType::Wall);
            map.setWallStyle(x, z, defaultWall);
            map.setFloorZone(x, z, FloorZone::Primary);
            map.setCeiling(x, z, CeilingType::None);
        }
    }
}

// Carve an open walkable room/lane [x1..x2] x [z1..z2], painting its floor, ceiling, and 1-tile wall ring style
void carveRoom(Map& map, int x1, int z1, int x2, int z2,
               FloorZone floorZone, WallStyle borderWallStyle,
               CeilingType ceiling = CeilingType::None)
{
    int minX = std::max(1, std::min(x1, x2));
    int maxX = std::min(Map::WIDTH - 2, std::max(x1, x2));
    int minZ = std::max(1, std::min(z1, z2));
    int maxZ = std::min(Map::HEIGHT - 2, std::max(z1, z2));

    // Paint surrounding 1-tile wall ring with the room's architectural wall style
    for (int z = std::max(0, minZ - 1); z <= std::min(Map::HEIGHT - 1, maxZ + 1); ++z)
    {
        for (int x = std::max(0, minX - 1); x <= std::min(Map::WIDTH - 1, maxX + 1); ++x)
        {
            if (x < minX || x > maxX || z < minZ || z > maxZ)
            {
                map.setWallStyle(x, z, borderWallStyle);
            }
        }
    }

    for (int z = minZ; z <= maxZ; ++z)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            map.setTile(x, z, TileType::Empty);
            map.setFloorZone(x, z, floorZone);
            map.setCeiling(x, z, ceiling);
        }
    }
}

void paintFloor(Map& map, int x1, int z1, int x2, int z2, FloorZone zone)
{
    for (int z = z1; z <= z2; ++z)
        for (int x = x1; x <= x2; ++x)
            map.setFloorZone(x, z, zone);
}

void paintCeiling(Map& map, int x1, int z1, int x2, int z2, CeilingType ceil)
{
    for (int z = z1; z <= z2; ++z)
        for (int x = x1; x <= x2; ++x)
            map.setCeiling(x, z, ceil);
}

void fillTiles(Map& map, int x1, int z1, int x2, int z2, TileType type)
{
    for (int z = z1; z <= z2; ++z)
        for (int x = x1; x <= x2; ++x)
            map.setTile(x, z, type);
}

void fillWalls(Map& map, int x1, int z1, int x2, int z2, WallStyle style)
{
    for (int z = z1; z <= z2; ++z)
    {
        for (int x = x1; x <= x2; ++x)
        {
            map.setTile(x, z, TileType::Wall);
            map.setWallStyle(x, z, style);
        }
    }
}

glm::vec3 tileWorld(int gx, int gz)
{
    return glm::vec3((gx + 0.5f) * Map::TILE_SIZE, 0.0f, (gz + 0.5f) * Map::TILE_SIZE);
}

void enforcePerimeterAndSpawns(Map& map)
{
    for (int x = 0; x < Map::WIDTH; ++x)
    {
        map.setTile(x, 0, TileType::Wall);
        map.setTile(x, Map::HEIGHT - 1, TileType::Wall);
    }
    for (int z = 0; z < Map::HEIGHT; ++z)
    {
        map.setTile(0, z, TileType::Wall);
        map.setTile(Map::WIDTH - 1, z, TileType::Wall);
    }

    // Ensure player spawn cell is clear
    int px = static_cast<int>(std::floor(map.getPlayerSpawn().x / Map::TILE_SIZE));
    int pz = static_cast<int>(std::floor(map.getPlayerSpawn().z / Map::TILE_SIZE));
    if (map.isSolid(px, pz) && map.getTile(px, pz) != TileType::Platform)
        map.setTile(px, pz, TileType::Empty);

    // Ensure every enemy spawn cell is clear (or elevated Platform)
    for (const auto& sp : map.getEnemySpawns())
    {
        int sx = static_cast<int>(std::floor(sp.x / Map::TILE_SIZE));
        int sz = static_cast<int>(std::floor(sp.z / Map::TILE_SIZE));
        if (map.isSolid(sx, sz) && map.getTile(sx, sz) != TileType::Platform)
            map.setTile(sx, sz, TileType::Empty);
    }
}

} // namespace

void MapGen::generate(Map& map, MapId id)
{
    map.clear();
    map.setMapId(id);

    switch (id)
    {
        case MapId::Bind:
            generateBind(map);
            break;
        case MapId::Haven:
            generateHaven(map);
            break;
        case MapId::Ascent:
            generateAscent(map);
            break;
    }

    enforcePerimeterAndSpawns(map);
}

// ============================================================================
// MAP 1: BIND (48x48 Moroccan Desert Outpost, Bazaar & Active Teleporters)
// Identity: Asymmetric 2-site desert compound with NO open central Mid,
// indoor Hookah & Showers & U-Hall, Oasis fountains, market canopies & 2 Teleporters.
// ============================================================================
void MapGen::generateBind(Map& map)
{
    fillSolidBase(map, WallStyle::Primary);

    // 1. South Attacker Cave & Oasis Spawn Courtyard
    carveRoom(map, 17, 37, 30, 44, FloorZone::Primary, WallStyle::Primary);
    paintFloor(map, 21, 39, 26, 42, FloorZone::Secondary); // Zellige mosaic oasis rug

    // West Cave -> B-Long Desert Canyon
    carveRoom(map, 8, 38, 17, 41, FloorZone::Primary, WallStyle::Primary);
    fillTiles(map, 15, 38, 15, 41, TileType::Archway);
    carveRoom(map, 4, 19, 10, 41, FloorZone::Primary, WallStyle::Primary);
    paintFloor(map, 5, 27, 9, 31, FloorZone::Secondary); // B-Fountain mosaic square

    // B-Long Teleporter Alcove (#1)
    carveRoom(map, 11, 21, 13, 24, FloorZone::Interior, WallStyle::Accent, CeilingType::IndoorVault);

    // B-Garden Archway -> Site B
    carveRoom(map, 5, 16, 9, 19, FloorZone::Primary, WallStyle::Primary);
    fillTiles(map, 6, 17, 8, 17, TileType::Archway);

    // 2. Central Bazaar / Market Link (connects Cave/A-Lobby <-> B-Hookah, NO direct north Mid!)
    carveRoom(map, 15, 28, 33, 33, FloorZone::Secondary, WallStyle::Accent);
    paintCeiling(map, 19, 29, 29, 32, CeilingType::MarketCanopy); // Striped Moroccan bazaar awnings!
    // Connector from Attacker Spawn north into Bazaar
    carveRoom(map, 22, 33, 26, 37, FloorZone::Secondary, WallStyle::Accent);
    fillTiles(map, 23, 35, 25, 35, TileType::Archway);

    // 3. B-Hookah (Indoor Moroccan Lounge with Pillars & 2m Window Drop Ledge!)
    carveRoom(map, 13, 17, 18, 28, FloorZone::Secondary, WallStyle::Accent, CeilingType::IndoorVault);

    // 4. Site B Desert Compound & B-Elbow Wrap
    carveRoom(map, 4, 5, 17, 16, FloorZone::Primary, WallStyle::Primary);
    paintFloor(map, 7, 7, 14, 13, FloorZone::Secondary); // Mosaic site floor
    // B-Elbow corridor wrapping northwest corner
    carveRoom(map, 2, 3, 5, 9, FloorZone::Primary, WallStyle::Accent, CeilingType::IndoorVault);
    carveRoom(map, 5, 3, 11, 5, FloorZone::Primary, WallStyle::Accent);

    // 5. North Defender Spawn & Connector Hall
    carveRoom(map, 16, 4, 31, 7, FloorZone::Primary, WallStyle::Primary);
    paintFloor(map, 21, 4, 26, 7, FloorZone::Secondary);
    fillTiles(map, 18, 4, 18, 7, TileType::Archway);
    fillTiles(map, 29, 4, 29, 7, TileType::Archway);

    // 6. East Wing: A-Lobby, A-Short Bazaar, A-Showers (Indoor Bathhouse), Site A & U-Hall
    // East Cave from Spawn -> A-Showers & A-Lobby
    carveRoom(map, 30, 35, 42, 39, FloorZone::Primary, WallStyle::Primary);
    fillTiles(map, 33, 35, 33, 39, TileType::Archway);

    // A-Short / Market Street
    carveRoom(map, 28, 18, 35, 34, FloorZone::Secondary, WallStyle::Accent);
    paintCeiling(map, 29, 22, 34, 27, CeilingType::MarketCanopy);

    // A-Short Teleporter Alcove (#2)
    carveRoom(map, 25, 18, 28, 22, FloorZone::Interior, WallStyle::Accent, CeilingType::IndoorVault);

    // A-Showers (Enclosed Tiled/Metal Bathhouse on Far East)
    carveRoom(map, 39, 17, 45, 35, FloorZone::Interior, WallStyle::Accent, CeilingType::IndoorVault);

    // Site A Compound
    carveRoom(map, 29, 4, 45, 17, FloorZone::Primary, WallStyle::Primary);
    paintFloor(map, 32, 8, 41, 15, FloorZone::Secondary);

    // Carve U-Hall (Lamps) indoor wrap behind Site A west side
    fillWalls(map, 30, 9, 31, 14, WallStyle::Accent); // Partition wall separating U-Hall from Site A
    carveRoom(map, 27, 8, 29, 15, FloorZone::Interior, WallStyle::Accent, CeilingType::IndoorVault);
    carveRoom(map, 29, 8, 31, 8, FloorZone::Interior, WallStyle::Accent, CeilingType::IndoorVault);
    carveRoom(map, 29, 15, 31, 15, FloorZone::Interior, WallStyle::Accent, CeilingType::IndoorVault);

    // ---- VERTICALITY: RAMPS & 2m PLATFORMS ----
    // Hookah Elevated Window Ledge overlooking Site B (walk up from inside Hookah z=18 -> z=17)
    fillTiles(map, 14, 15, 16, 16, TileType::Platform);
    map.setTile(15, 17, TileType::RampNorth); // Low south (18) -> High north (16)

    // Site A Elevated Tower / Heaven (walk up from north-site / defender side)
    fillTiles(map, 34, 4, 39, 6, TileType::Platform);
    map.setTile(36, 7, TileType::RampNorth);
    map.setTile(37, 7, TileType::RampNorth);

    // ---- WORKING BIND TELEPORTERS (south tile kept completely clear for +Z exit!) ----
    map.setTile(12, 22, TileType::Teleporter);
    map.setTile(26, 19, TileType::Teleporter);
    map.addTeleporter(tileWorld(12, 22));
    map.addTeleporter(tileWorld(26, 19));

    // ---- TACTICAL COVER, LANDMARKS & OBJECTS (~95+ objects!) ----
    // Spawn Oasis
    map.setTile(24, 40, TileType::Fountain);
    map.setTile(19, 39, TileType::PalmTree);
    map.setTile(28, 39, TileType::PalmTree);
    map.setTile(20, 43, TileType::LampPost);
    map.setTile(27, 43, TileType::LampPost);
    map.setTile(22, 38, TileType::HalfWall);
    map.setTile(25, 38, TileType::HalfWall);
    map.setTile(18, 43, TileType::Barrel);
    map.setTile(29, 43, TileType::Barrel);

    // B-Long & B-Fountain
    map.setTile(7, 29, TileType::Fountain);
    map.setTile(5, 35, TileType::PalmTree);
    map.setTile(9, 25, TileType::PalmTree);
    map.setTile(5, 21, TileType::LampPost);
    map.setTile(9, 33, TileType::LampPost);
    map.setTile(6, 24, TileType::HalfWall);
    map.setTile(7, 24, TileType::HalfWall);
    map.setTile(8, 34, TileType::StepBox);
    map.setTile(9, 34, TileType::MetalBox);
    map.setTile(5, 29, TileType::Planter);
    map.setTile(9, 29, TileType::Barrel);

    // Central Bazaar / Market
    map.setTile(20, 30, TileType::StepBox);
    map.setTile(21, 30, TileType::MetalBox);
    map.setTile(21, 31, TileType::Barrel);
    map.setTile(26, 30, TileType::HalfWall);
    map.setTile(27, 30, TileType::HalfWall);
    map.setTile(24, 28, TileType::LampPost);
    map.setTile(17, 32, TileType::Planter);
    map.setTile(31, 32, TileType::Barrel);

    // B-Hookah Interior
    map.setTile(15, 21, TileType::Pillar);
    map.setTile(17, 25, TileType::Pillar);
    map.setTile(18, 19, TileType::Barrel);
    map.setTile(13, 23, TileType::StepBox);

    // Site B Compound (Central Container Stack + Cover)
    map.setTile(9, 9, TileType::RadianiteBox);
    map.setTile(10, 9, TileType::MetalBox);
    map.setTile(11, 9, TileType::RadianiteBox);
    map.setTile(9, 10, TileType::MetalBox);
    map.setTile(11, 10, TileType::MetalBox);
    map.setTile(8, 10, TileType::StepBox);
    map.setTile(12, 9, TileType::StepBox);
    map.setTile(6, 12, TileType::HalfWall);
    map.setTile(7, 12, TileType::HalfWall);
    map.setTile(13, 7, TileType::HalfWall);
    map.setTile(5, 6, TileType::PalmTree);
    map.setTile(16, 6, TileType::PalmTree);
    map.setTile(6, 8, TileType::LampPost);
    map.setTile(15, 12, TileType::LampPost);
    map.setTile(15, 9, TileType::Planter);
    map.setTile(5, 13, TileType::Barrel);
    map.setTile(10, 11, TileType::SiteB);

    // A-Short Bazaar & A-Showers
    map.setTile(30, 25, TileType::StepBox);
    map.setTile(31, 25, TileType::RadianiteBox);
    map.setTile(31, 26, TileType::Barrel);
    map.setTile(33, 21, TileType::HalfWall);
    map.setTile(34, 21, TileType::HalfWall);
    map.setTile(29, 20, TileType::LampPost);
    map.setTile(34, 30, TileType::PalmTree);
    map.setTile(37, 37, TileType::PalmTree);
    // Inside A-Showers
    map.setTile(41, 22, TileType::Pillar);
    map.setTile(43, 28, TileType::Pillar);
    map.setTile(40, 26, TileType::HalfWall);
    map.setTile(44, 20, TileType::RadianiteBox);
    map.setTile(44, 31, TileType::StepBox);

    // Site A Compound (Triple Radianite Stack + Dice + Palms + Lanterns)
    map.setTile(34, 10, TileType::RadianiteBox);
    map.setTile(35, 10, TileType::RadianiteBox);
    map.setTile(34, 11, TileType::MetalBox);
    map.setTile(33, 11, TileType::StepBox);
    map.setTile(39, 11, TileType::RadianiteBox);
    map.setTile(40, 11, TileType::StepBox);
    map.setTile(37, 14, TileType::HalfWall);
    map.setTile(38, 14, TileType::HalfWall);
    map.setTile(43, 6, TileType::PalmTree);
    map.setTile(43, 14, TileType::PalmTree);
    map.setTile(32, 7, TileType::LampPost);
    map.setTile(41, 9, TileType::LampPost);
    map.setTile(42, 12, TileType::Barrel);
    map.setTile(32, 14, TileType::Planter);
    map.setTile(36, 12, TileType::SiteA);

    // North Defender Connector
    map.setTile(23, 5, TileType::PalmTree);
    map.setTile(25, 6, TileType::LampPost);
    map.setTile(21, 6, TileType::HalfWall);

    // Spawns & Site Markers
    map.setPlayerSpawn(tileWorld(24, 43));

    map.addEnemySpawn(tileWorld(36, 13)); // Site A Plant
    map.addEnemySpawn(tileWorld(37, 5));  // Site A Elevated Tower!
    map.addEnemySpawn(tileWorld(42, 8));  // Site A Back
    map.addEnemySpawn(tileWorld(42, 24)); // A-Showers
    map.addEnemySpawn(tileWorld(31, 23)); // A-Short Market
    map.addEnemySpawn(tileWorld(10, 12)); // Site B Plant
    map.addEnemySpawn(tileWorld(7, 7));   // Site B Back
    map.addEnemySpawn(tileWorld(4, 5));   // B-Elbow
    map.addEnemySpawn(tileWorld(16, 22)); // B-Hookah
    map.addEnemySpawn(tileWorld(7, 26));  // B-Long
    map.addEnemySpawn(tileWorld(23, 30)); // Central Bazaar
    map.addEnemySpawn(tileWorld(24, 5));  // Defender Spawn

    map.setSiteAPos(tileWorld(36, 12));
    map.setSiteBPos(tileWorld(10, 11));
}

// ============================================================================
// MAP 2: HAVEN (48x48 Three-Site Highland Monastery, Blossom Gardens & Pagoda)
// Identity: 3 distinct sites (Site C West, Site B Enclosed Crimson Pagoda, Site A East),
// indoor Cedar Garage, stone A-Sewers, grassy Mid Courtyard, sakura trees & Toro lanterns.
// ============================================================================
void MapGen::generateHaven(Map& map)
{
    fillSolidBase(map, WallStyle::Primary);

    // 1. South Attacker Garden Courtyard
    carveRoom(map, 16, 38, 31, 44, FloorZone::Secondary, WallStyle::Primary);
    paintFloor(map, 21, 38, 26, 44, FloorZone::Primary); // Central slate walkway

    // 2. West Wing: C-Lobby, C-Long Slate Corridor, C-Cubby, Indoor Garage & Site C
    carveRoom(map, 8, 39, 16, 42, FloorZone::Primary, WallStyle::Accent);
    fillTiles(map, 13, 39, 13, 42, TileType::Archway); // Crimson monastery torii arch!

    // C-Long Sniper Corridor
    carveRoom(map, 5, 16, 9, 42, FloorZone::Primary, WallStyle::Accent);
    // C-Cubby garden alcove
    carveRoom(map, 3, 27, 5, 31, FloorZone::Secondary, WallStyle::Primary);

    // Indoor Wooden Garage / Doors (connects South Garden & Mid Courtyard -> Site C!)
    carveRoom(map, 12, 20, 17, 30, FloorZone::Interior, WallStyle::Primary, CeilingType::IndoorVault);
    carveRoom(map, 14, 30, 16, 38, FloorZone::Primary, WallStyle::Primary); // Garage South Lobby
    carveRoom(map, 14, 16, 16, 20, FloorZone::Interior, WallStyle::Primary); // C-Window / Garage North exit
    carveRoom(map, 17, 24, 19, 26, FloorZone::Primary, WallStyle::Primary);  // Garage <-> Mid Doors!

    // Site C Monastery Sanctuary
    carveRoom(map, 4, 4, 15, 16, FloorZone::Primary, WallStyle::Primary);
    paintFloor(map, 4, 4, 6, 9, FloorZone::Secondary); // Mossy garden strip

    // 3. Center Wing: Grassy Mid Courtyard & Enclosed Site B Crimson Pagoda Pavilion
    // Connector from Spawn -> Mid Courtyard
    carveRoom(map, 22, 34, 25, 38, FloorZone::Primary, WallStyle::Primary);
    fillTiles(map, 22, 36, 25, 36, TileType::Archway);

    // Mid Courtyard
    carveRoom(map, 19, 19, 28, 34, FloorZone::Secondary, WallStyle::Primary);
    paintFloor(map, 22, 19, 25, 34, FloorZone::Primary); // Central flagstone path through grass!

    // Site B — Enclosed Pagoda Temple Pavilion (Upturned Crimson Pagoda Roof Eaves!)
    carveRoom(map, 19, 8, 28, 17, FloorZone::Interior, WallStyle::Primary, CeilingType::PagodaRoof);
    // Grand Mid -> Site B Triple Archway Entrance
    carveRoom(map, 21, 17, 26, 19, FloorZone::Interior, WallStyle::Primary);
    fillTiles(map, 21, 18, 26, 18, TileType::Archway);

    // West B-Link (Site B <-> Site C) & East B-Link (Site B <-> Site A)
    carveRoom(map, 15, 10, 19, 13, FloorZone::Interior, WallStyle::Primary, CeilingType::IndoorVault);
    carveRoom(map, 28, 10, 33, 13, FloorZone::Interior, WallStyle::Primary, CeilingType::IndoorVault);

    // North Defender Monastery Walk (links C, B, and A behind sites)
    carveRoom(map, 15, 4, 33, 6, FloorZone::Primary, WallStyle::Accent);
    carveRoom(map, 23, 6, 25, 8, FloorZone::Interior, WallStyle::Primary);

    // 4. East Wing: A-Garden Lobby, A-Sewers (Indoor Stone Tunnel), A-Long & Site A + A-Tower
    carveRoom(map, 31, 34, 40, 42, FloorZone::Secondary, WallStyle::Primary);
    fillTiles(map, 32, 38, 32, 41, TileType::Archway);

    // A-Sewers / A-Short (Enclosed Mossy Stone Tunnel)
    carveRoom(map, 32, 17, 36, 34, FloorZone::Primary, WallStyle::Accent, CeilingType::IndoorVault);

    // A-Long Highland Terrace
    carveRoom(map, 39, 16, 44, 38, FloorZone::Primary, WallStyle::Primary);
    fillTiles(map, 40, 18, 43, 18, TileType::Archway);

    // Site A Courtyard
    carveRoom(map, 33, 4, 45, 16, FloorZone::Primary, WallStyle::Primary);
    paintFloor(map, 42, 11, 45, 16, FloorZone::Secondary);

    // Crown A-Tower with a Pagoda Roof too!
    paintCeiling(map, 37, 4, 42, 6, CeilingType::PagodaRoof);

    // ---- VERTICALITY: RAMPS & 2m PLATFORMS ----
    // Site C Rear Sanctuary Terrace
    fillTiles(map, 6, 4, 11, 5, TileType::Platform);
    map.setTile(8, 6, TileType::RampNorth);
    map.setTile(9, 6, TileType::RampNorth);

    // Site A Pagoda Watchtower (Heaven)
    fillTiles(map, 37, 4, 42, 6, TileType::Platform);
    map.setTile(39, 7, TileType::RampNorth);
    map.setTile(40, 7, TileType::RampNorth);

    // ---- TACTICAL COVER, SAKURA TREES, TORO LANTERNS & BRAZIERS (~105+ objects!) ----
    // South Attacker Garden
    map.setTile(24, 40, TileType::Fountain); // Bronze Monastery Incense Brazier
    map.setTile(18, 40, TileType::Tree);     // Himalayan Cherry-Blossom Tree
    map.setTile(29, 40, TileType::Tree);
    map.setTile(21, 43, TileType::LampPost); // Carved Toro Pagoda Lantern
    map.setTile(26, 43, TileType::LampPost);
    map.setTile(19, 38, TileType::Planter);
    map.setTile(28, 38, TileType::Planter);

    // C-Long & Garage
    map.setTile(4, 29, TileType::Tree);
    map.setTile(6, 34, TileType::HalfWall);
    map.setTile(7, 34, TileType::HalfWall);
    map.setTile(7, 24, TileType::StepBox);
    map.setTile(8, 24, TileType::MetalBox);
    map.setTile(6, 20, TileType::LampPost);
    map.setTile(8, 38, TileType::LampPost);
    // Inside Garage
    map.setTile(14, 25, TileType::MetalBox);
    map.setTile(15, 25, TileType::StepBox);
    map.setTile(12, 22, TileType::Barrel);
    map.setTile(16, 28, TileType::Barrel);

    // Site C Sanctuary
    map.setTile(9, 10, TileType::RadianiteBox);
    map.setTile(10, 10, TileType::RadianiteBox);
    map.setTile(9, 11, TileType::MetalBox);
    map.setTile(8, 11, TileType::StepBox);
    map.setTile(13, 8, TileType::StepBox);
    map.setTile(13, 9, TileType::MetalBox);
    map.setTile(6, 13, TileType::HalfWall);
    map.setTile(7, 13, TileType::HalfWall);
    map.setTile(5, 6, TileType::Tree);
    map.setTile(14, 14, TileType::Tree);
    map.setTile(6, 9, TileType::LampPost);
    map.setTile(13, 6, TileType::LampPost);
    map.setTile(5, 14, TileType::Barrel);
    map.setTile(10, 13, TileType::SiteC);

    // Mid Courtyard
    map.setTile(20, 30, TileType::Tree);
    map.setTile(27, 22, TileType::Tree);
    map.setTile(23, 27, TileType::Fountain); // Courtyard Monastery Shrine Brazier
    map.setTile(21, 24, TileType::HalfWall);
    map.setTile(22, 24, TileType::HalfWall);
    map.setTile(25, 29, TileType::StepBox);
    map.setTile(26, 29, TileType::RadianiteBox);
    map.setTile(20, 21, TileType::LampPost);
    map.setTile(27, 32, TileType::LampPost);
    map.setTile(26, 25, TileType::Planter);

    // Site B Pagoda Pavilion Interior
    map.setTile(20, 9, TileType::Pillar);
    map.setTile(27, 9, TileType::Pillar);
    map.setTile(20, 15, TileType::Pillar);
    map.setTile(27, 15, TileType::Pillar);
    map.setTile(23, 11, TileType::RadianiteBox);
    map.setTile(24, 11, TileType::RadianiteBox);
    map.setTile(23, 12, TileType::MetalBox);
    map.setTile(22, 12, TileType::StepBox);
    map.setTile(25, 12, TileType::StepBox);
    map.setTile(20, 12, TileType::Barrel);
    map.setTile(27, 12, TileType::Barrel);
    map.setTile(24, 14, TileType::SiteB);

    // A-Lobby, A-Sewers & A-Long
    map.setTile(36, 38, TileType::Tree);
    map.setTile(35, 35, TileType::LampPost);
    map.setTile(34, 26, TileType::HalfWall);
    map.setTile(33, 21, TileType::Barrel);
    map.setTile(40, 29, TileType::HalfWall);
    map.setTile(41, 29, TileType::HalfWall);
    map.setTile(42, 23, TileType::Planter);
    map.setTile(43, 23, TileType::HalfWall);
    map.setTile(43, 33, TileType::Tree);
    map.setTile(40, 21, TileType::LampPost);

    // Site A Courtyard
    map.setTile(38, 10, TileType::RadianiteBox);
    map.setTile(39, 10, TileType::RadianiteBox);
    map.setTile(38, 11, TileType::MetalBox);
    map.setTile(37, 11, TileType::StepBox);
    map.setTile(42, 9, TileType::StepBox);
    map.setTile(43, 9, TileType::MetalBox);
    map.setTile(35, 13, TileType::HalfWall);
    map.setTile(36, 13, TileType::HalfWall);
    map.setTile(44, 14, TileType::Tree);
    map.setTile(34, 6, TileType::Tree);
    map.setTile(35, 8, TileType::LampPost);
    map.setTile(43, 12, TileType::LampPost);
    map.setTile(44, 6, TileType::Barrel);
    map.setTile(39, 13, TileType::SiteA);

    // Spawns & Site Markers
    map.setPlayerSpawn(tileWorld(24, 43));

    map.addEnemySpawn(tileWorld(39, 14)); // Site A Floor
    map.addEnemySpawn(tileWorld(40, 5));  // Site A Pagoda Tower!
    map.addEnemySpawn(tileWorld(41, 26)); // A-Long
    map.addEnemySpawn(tileWorld(34, 24)); // A-Sewers
    map.addEnemySpawn(tileWorld(24, 14)); // Site B Pagoda Pavilion
    map.addEnemySpawn(tileWorld(24, 9));  // Site B Back
    map.addEnemySpawn(tileWorld(24, 23)); // Mid Courtyard
    map.addEnemySpawn(tileWorld(15, 23)); // Indoor Garage
    map.addEnemySpawn(tileWorld(10, 14)); // Site C Floor
    map.addEnemySpawn(tileWorld(9, 4));   // Site C Elevated Platform!
    map.addEnemySpawn(tileWorld(7, 28));  // C-Long
    map.addEnemySpawn(tileWorld(24, 5));  // North Monastery Walk

    map.setSiteAPos(tileWorld(39, 13));
    map.setSiteBPos(tileWorld(24, 14));
    map.setSiteCPos(tileWorld(10, 13));
}

// ============================================================================
// MAP 3: ASCENT (48x48 Floating Venetian Piazza, Mid Catwalk & 2 Palazzo Sites)
// Identity: Open fan-cobblestone Mid Courtyard + 2m Elevated Mid Catwalk,
// checkered-marble Market/Pizza, Tree Atrium, walled B-Site pit + Boat House, A-Rafters.
// ============================================================================
void MapGen::generateAscent(Map& map)
{
    fillSolidBase(map, WallStyle::Primary);

    // 1. South Venetian Attacker Plaza
    carveRoom(map, 17, 39, 31, 44, FloorZone::Primary, WallStyle::Accent);
    paintFloor(map, 21, 40, 27, 43, FloorZone::Secondary); // Pale travertine inlay

    // Bottom-Mid Archway into Central Piazza
    carveRoom(map, 22, 35, 25, 39, FloorZone::Primary, WallStyle::Primary);
    fillTiles(map, 22, 37, 25, 37, TileType::Archway);

    // 2. Dominant Central Venetian Piazza (Mid Courtyard)
    carveRoom(map, 17, 17, 30, 35, FloorZone::Primary, WallStyle::Accent);

    // Top-Mid Archway -> Defender Link
    carveRoom(map, 21, 9, 25, 17, FloorZone::Primary, WallStyle::Primary);
    fillTiles(map, 21, 15, 25, 15, TileType::Archway);

    // North Defender Palazzo Boulevard (links Site B <-> Top-Mid <-> Site A)
    carveRoom(map, 14, 5, 33, 8, FloorZone::Primary, WallStyle::Accent);

    // 3. West Wing: B-Lobby, B-Main Warehouse, Checkered-Marble Market/Pizza, Site B & Boat House
    carveRoom(map, 8, 36, 17, 41, FloorZone::Primary, WallStyle::Accent);
    fillTiles(map, 14, 36, 14, 41, TileType::Archway);

    // B-Lobby Avenue
    carveRoom(map, 6, 26, 11, 40, FloorZone::Primary, WallStyle::Primary);
    // B-Main Brick Warehouse (Enclosed)
    carveRoom(map, 6, 17, 12, 26, FloorZone::Interior, WallStyle::Primary, CeilingType::IndoorVault);

    // Market & Pizza (Checkered Verona Marble + Indoor Vault & Striped Cafe Awning!)
    carveRoom(map, 12, 14, 16, 25, FloorZone::Interior, WallStyle::Accent, CeilingType::IndoorVault);
    paintCeiling(map, 14, 21, 16, 25, CeilingType::MarketCanopy); // Outdoor Pizza Cafe Awning!
    carveRoom(map, 16, 21, 18, 24, FloorZone::Interior, WallStyle::Accent); // Mid <-> Pizza Archway
    fillTiles(map, 17, 21, 17, 24, TileType::Archway);

    // Site B Travertine Courtyard & Rear Enclosed Boat House
    carveRoom(map, 4, 7, 15, 17, FloorZone::Secondary, WallStyle::Primary);
    // Rear Boat House (Enclosed Dock Room behind Site B)
    carveRoom(map, 5, 3, 12, 7, FloorZone::Interior, WallStyle::Primary, CeilingType::IndoorVault);

    // 4. East Wing: A-Lobby, A-Main, Tree Atrium (Garden Room) & Site A + A-Rafters
    carveRoom(map, 31, 36, 41, 41, FloorZone::Primary, WallStyle::Accent);
    fillTiles(map, 34, 36, 34, 41, TileType::Archway);

    // A-Lobby & A-Main Wine Lane
    carveRoom(map, 37, 17, 43, 40, FloorZone::Primary, WallStyle::Primary);
    paintCeiling(map, 38, 26, 42, 30, CeilingType::MarketCanopy); // Wine shop awning!
    fillTiles(map, 38, 19, 42, 19, TileType::Archway);

    // Tree Atrium (Checkered Marble Garden Hall connecting Mid Catwalk -> Site A!)
    carveRoom(map, 31, 14, 36, 22, FloorZone::Interior, WallStyle::Accent);
    carveRoom(map, 29, 16, 31, 19, FloorZone::Interior, WallStyle::Accent); // Catwalk <-> Tree doorway

    // Site A Travertine Plaza
    carveRoom(map, 32, 4, 45, 16, FloorZone::Secondary, WallStyle::Accent);

    // ---- VERTICALITY: ELEVATED MID CATWALK, B-TERRACE & A-RAFTERS / HEAVEN ----
    // 1) Iconic 2.0m Elevated Mid Catwalk along East Mid (ramps at BOTH ends!)
    fillTiles(map, 28, 19, 30, 30, TileType::Platform);
    map.setTile(28, 31, TileType::RampNorth); // Climb up from Bottom-Mid (z=32 -> z=30)
    map.setTile(29, 31, TileType::RampNorth);
    map.setTile(29, 18, TileType::RampSouth); // Climb up/down from Top-Mid / Tree Atrium (z=17 -> z=19)

    // 2) Site B Elevated B-Main / Market Overlook Terrace
    fillTiles(map, 13, 11, 15, 14, TileType::Platform);
    map.setTile(14, 15, TileType::RampNorth);

    // 3) Site A Elevated Rafters / Heaven Deck across North Site A
    fillTiles(map, 34, 4, 42, 6, TileType::Platform);
    map.setTile(35, 7, TileType::RampNorth);
    map.setTile(36, 7, TileType::RampNorth);

    // ---- TACTICAL COVER, CYPRESS SPIRES, VENETIAN WELL, LAMPS & FLOWERS (~110+ objects!) ----
    // South Venetian Plaza
    map.setTile(19, 41, TileType::Tree);     // Slender Italian Cypress Spire
    map.setTile(29, 41, TileType::Tree);
    map.setTile(21, 43, TileType::LampPost); // Twin-Globe Venetian Wrought-Iron Lamp
    map.setTile(27, 43, TileType::LampPost);
    map.setTile(20, 39, TileType::Planter);  // Blooming Red Geranium & Lavender Planter
    map.setTile(28, 39, TileType::Planter);

    // Central Mid Piazza & Catwalk
    map.setTile(22, 26, TileType::Fountain); // Centerpiece Istrian-Stone Venetian Wellhead!
    map.setTile(19, 23, TileType::MetalBox); // Mid Cubby boxes
    map.setTile(20, 23, TileType::StepBox);
    map.setTile(24, 31, TileType::HalfWall);
    map.setTile(25, 31, TileType::HalfWall);
    map.setTile(20, 19, TileType::HalfWall);
    map.setTile(21, 19, TileType::HalfWall);
    map.setTile(26, 24, TileType::Planter);
    map.setTile(26, 28, TileType::Planter);
    map.setTile(18, 33, TileType::Tree);
    map.setTile(18, 18, TileType::Tree);
    map.setTile(25, 20, TileType::LampPost);
    map.setTile(19, 29, TileType::LampPost);

    // Market, Pizza & B-Main
    map.setTile(14, 18, TileType::Pillar);
    map.setTile(15, 23, TileType::Barrel);
    map.setTile(8, 22, TileType::StepBox);
    map.setTile(9, 22, TileType::MetalBox);
    map.setTile(7, 32, TileType::Tree);
    map.setTile(10, 34, TileType::LampPost);
    map.setTile(7, 28, TileType::Planter);

    // Site B Courtyard (Walled Parapet Pit + Radianite Stack + Boat House)
    map.setTile(7, 13, TileType::HalfWall);
    map.setTile(8, 13, TileType::HalfWall);
    map.setTile(11, 13, TileType::HalfWall);
    map.setTile(8, 9, TileType::RadianiteBox);
    map.setTile(9, 9, TileType::RadianiteBox);
    map.setTile(8, 10, TileType::MetalBox);
    map.setTile(7, 10, TileType::StepBox);
    map.setTile(5, 15, TileType::Tree);
    map.setTile(5, 9, TileType::LampPost);
    map.setTile(12, 8, TileType::LampPost);
    map.setTile(6, 5, TileType::Barrel);  // Boat House casks
    map.setTile(11, 5, TileType::Barrel);
    map.setTile(9, 11, TileType::SiteB);

    // Tree Atrium (Grand Centerpiece Olive/Oak Canopy + Colonnade!)
    map.setTile(33, 17, TileType::Tree); // Recognized by MapRenderer as Atrium Centerpiece!
    map.setTile(31, 15, TileType::Pillar);
    map.setTile(35, 15, TileType::Pillar);
    map.setTile(35, 20, TileType::Planter);

    // A-Lobby, A-Main & Site A Plaza
    map.setTile(42, 34, TileType::Tree);
    map.setTile(38, 33, TileType::LampPost);
    map.setTile(39, 28, TileType::Barrel);
    map.setTile(41, 24, TileType::HalfWall);
    map.setTile(42, 24, TileType::HalfWall);

    // Site A Generator & Dice Cover
    map.setTile(37, 10, TileType::RadianiteBox);
    map.setTile(38, 10, TileType::MetalBox);
    map.setTile(37, 11, TileType::RadianiteBox);
    map.setTile(36, 11, TileType::StepBox);
    map.setTile(41, 12, TileType::RadianiteBox);
    map.setTile(42, 12, TileType::StepBox);
    map.setTile(34, 13, TileType::HalfWall);
    map.setTile(35, 13, TileType::HalfWall);
    map.setTile(44, 6, TileType::Tree);
    map.setTile(44, 14, TileType::Tree);
    map.setTile(34, 9, TileType::LampPost);
    map.setTile(43, 10, TileType::LampPost);
    map.setTile(43, 15, TileType::Planter);
    map.setTile(39, 13, TileType::SiteA);

    // North Defender Boulevard
    map.setTile(23, 6, TileType::Tree);
    map.setTile(27, 7, TileType::LampPost);
    map.setTile(18, 7, TileType::Planter);

    // Spawns & Site Markers
    map.setPlayerSpawn(tileWorld(24, 43));

    map.addEnemySpawn(tileWorld(39, 14)); // Site A Plaza
    map.addEnemySpawn(tileWorld(38, 5));  // Site A Rafters / Heaven!
    map.addEnemySpawn(tileWorld(34, 19)); // Tree Atrium
    map.addEnemySpawn(tileWorld(40, 26)); // A-Main Wine
    map.addEnemySpawn(tileWorld(29, 24)); // Elevated Mid Catwalk!
    map.addEnemySpawn(tileWorld(23, 22)); // Mid Courtyard Piazza
    map.addEnemySpawn(tileWorld(23, 12)); // Top-Mid Arch
    map.addEnemySpawn(tileWorld(14, 19)); // Market
    map.addEnemySpawn(tileWorld(9, 21));  // B-Main
    map.addEnemySpawn(tileWorld(10, 11)); // Site B Pit
    map.addEnemySpawn(tileWorld(14, 12)); // Site B Terrace!
    map.addEnemySpawn(tileWorld(8, 5));   // Rear Boat House

    map.setSiteAPos(tileWorld(39, 13));
    map.setSiteBPos(tileWorld(9, 11));
}
