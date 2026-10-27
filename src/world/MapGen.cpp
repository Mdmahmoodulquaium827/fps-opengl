#include "world/MapGen.h"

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
}

namespace
{

void buildPerimeter(Map& map)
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
}

void buildWallRect(Map& map, int x1, int z1, int x2, int z2)
{
    for (int x = x1; x <= x2; ++x)
    {
        map.setTile(x, z1, TileType::Wall);
        map.setTile(x, z2, TileType::Wall);
    }
    for (int z = z1; z <= z2; ++z)
    {
        map.setTile(x1, z, TileType::Wall);
        map.setTile(x2, z, TileType::Wall);
    }
}

} // namespace

void MapGen::generateBind(Map& map)
{
    buildPerimeter(map);

    // Site A: Top Right (x: 25..38, z: 3..17)
    buildWallRect(map, 25, 3, 38, 17);
    map.setTile(25, 10, TileType::Empty); // A Short entrance
    map.setTile(25, 11, TileType::Empty);
    map.setTile(31, 17, TileType::Empty); // A Showers entrance
    map.setTile(32, 17, TileType::Empty);

    // Site A Cover, Radianite boxes, Palms & Lamps
    map.setTile(31, 8, TileType::RadianiteBox);
    map.setTile(32, 8, TileType::RadianiteBox);
    map.setTile(31, 9, TileType::RadianiteBox);
    map.setTile(35, 12, TileType::MetalBox);
    map.setTile(35, 13, TileType::MetalBox);
    map.setTile(28, 6, TileType::PalmTree);   // Desert Palm Tree in Site A
    map.setTile(36, 15, TileType::PalmTree);  // Desert Palm Tree back corner
    map.setTile(26, 8, TileType::LampPost);   // Lamp post
    map.setTile(29, 13, TileType::Barrel);    // Oil/water barrel
    map.setTile(30, 13, TileType::Barrel);
    map.setTile(34, 5, TileType::Planter);
    map.setTile(32, 10, TileType::SiteA);

    // Site B: Top Left (x: 3..17, z: 3..17)
    buildWallRect(map, 3, 3, 17, 17);
    map.setTile(10, 17, TileType::Empty); // B Hookah / Window
    map.setTile(11, 17, TileType::Empty);
    map.setTile(17, 10, TileType::Empty); // B Long entrance
    map.setTile(17, 11, TileType::Empty);

    // Site B Cover, Radianite boxes, Palms & Barrels
    map.setTile(8, 8, TileType::RadianiteBox);
    map.setTile(9, 8, TileType::RadianiteBox);
    map.setTile(8, 9, TileType::RadianiteBox);
    map.setTile(12, 12, TileType::MetalBox);
    map.setTile(5, 5, TileType::PalmTree);    // Desert Palm in Site B
    map.setTile(6, 14, TileType::PalmTree);
    map.setTile(15, 8, TileType::LampPost);
    map.setTile(13, 15, TileType::Barrel);
    map.setTile(14, 15, TileType::Barrel);
    map.setTile(6, 9, TileType::Planter);
    map.setTile(10, 10, TileType::SiteB);

    // Central Mid / Fountain link
    buildWallRect(map, 14, 21, 28, 27);
    map.setTile(21, 21, TileType::Empty);
    map.setTile(21, 27, TileType::Empty);
    map.setTile(14, 24, TileType::Empty);
    map.setTile(28, 24, TileType::Empty);

    // Mid Oasis Fountain & Trees
    map.setTile(19, 23, TileType::PalmTree);
    map.setTile(23, 23, TileType::PalmTree);
    map.setTile(19, 25, TileType::LampPost);
    map.setTile(23, 25, TileType::LampPost);

    // Teleporters
    map.setTile(16, 18, TileType::Teleporter);
    map.setTile(26, 18, TileType::Teleporter);

    // Additional props in corridors
    map.setTile(8, 23, TileType::RadianiteBox);
    map.setTile(9, 23, TileType::Barrel);
    map.setTile(33, 23, TileType::MetalBox);
    map.setTile(33, 24, TileType::Barrel);
    map.setTile(21, 15, TileType::LampPost);
    map.setTile(21, 32, TileType::PalmTree);

    // Player spawn
    map.setPlayerSpawn(glm::vec3(21.0f * Map::TILE_SIZE, 0.0f, 36.0f * Map::TILE_SIZE));

    // Enemy spawn points
    map.addEnemySpawn(glm::vec3(31.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(36.0f * Map::TILE_SIZE, 0.0f, 6.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(10.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(6.0f * Map::TILE_SIZE, 0.0f, 6.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(21.0f * Map::TILE_SIZE, 0.0f, 24.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(21.0f * Map::TILE_SIZE, 0.0f, 8.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(10.0f * Map::TILE_SIZE, 0.0f, 23.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(32.0f * Map::TILE_SIZE, 0.0f, 23.0f * Map::TILE_SIZE));

    map.setSiteAPos(glm::vec3(32.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.setSiteBPos(glm::vec3(10.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
}

void MapGen::generateHaven(Map& map)
{
    buildPerimeter(map);

    // Site A: Top Right (x: 27..38, z: 3..16)
    buildWallRect(map, 27, 3, 38, 16);
    map.setTile(27, 10, TileType::Empty);
    map.setTile(32, 16, TileType::Empty);
    map.setTile(33, 16, TileType::Empty);
    map.setTile(33, 8, TileType::RadianiteBox);
    map.setTile(34, 8, TileType::RadianiteBox);
    map.setTile(30, 6, TileType::Tree);     // Monastery Pagoda Tree
    map.setTile(36, 14, TileType::Tree);
    map.setTile(29, 12, TileType::LampPost); // Stone Lantern
    map.setTile(35, 6, TileType::Barrel);
    map.setTile(33, 10, TileType::SiteA);

    // Site B: Top Mid (x: 16..25, z: 5..15) - Pagoda Pavilion
    buildWallRect(map, 16, 5, 25, 15);
    map.setTile(16, 10, TileType::Empty);
    map.setTile(25, 10, TileType::Empty);
    map.setTile(20, 15, TileType::Empty);
    map.setTile(21, 15, TileType::Empty);
    map.setTile(20, 9, TileType::RadianiteBox);
    map.setTile(21, 9, TileType::RadianiteBox);
    map.setTile(18, 7, TileType::Tree);     // Pagoda trees flanking shrine
    map.setTile(23, 7, TileType::Tree);
    map.setTile(18, 13, TileType::LampPost);
    map.setTile(23, 13, TileType::LampPost);
    map.setTile(20, 10, TileType::SiteB);

    // Site C: Top Left (x: 3..14, z: 3..16)
    buildWallRect(map, 3, 3, 14, 16);
    map.setTile(14, 10, TileType::Empty);
    map.setTile(9, 16, TileType::Empty);
    map.setTile(10, 16, TileType::Empty);
    map.setTile(7, 8, TileType::RadianiteBox);
    map.setTile(7, 9, TileType::RadianiteBox);
    map.setTile(11, 12, TileType::MetalBox);
    map.setTile(5, 6, TileType::Tree);      // Bamboo / Pagoda Tree
    map.setTile(12, 14, TileType::Tree);
    map.setTile(12, 8, TileType::LampPost);
    map.setTile(6, 13, TileType::Barrel);
    map.setTile(8, 10, TileType::SiteC);

    // Mid Courtyard, Garage, and Garden
    buildWallRect(map, 12, 18, 17, 26);
    map.setTile(14, 18, TileType::Empty);
    map.setTile(14, 26, TileType::Empty);

    // Garden trees and stone lanterns in courtyard
    map.setTile(21, 23, TileType::Tree);
    map.setTile(28, 22, TileType::LampPost);
    map.setTile(8, 24, TileType::LampPost);
    map.setTile(19, 28, TileType::Barrel);
    map.setTile(23, 28, TileType::Planter);

    map.setPlayerSpawn(glm::vec3(21.0f * Map::TILE_SIZE, 0.0f, 36.0f * Map::TILE_SIZE));

    map.addEnemySpawn(glm::vec3(33.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(36.0f * Map::TILE_SIZE, 0.0f, 6.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(20.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(8.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(5.0f * Map::TILE_SIZE, 0.0f, 6.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(14.0f * Map::TILE_SIZE, 0.0f, 22.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(27.0f * Map::TILE_SIZE, 0.0f, 24.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(8.0f * Map::TILE_SIZE, 0.0f, 28.0f * Map::TILE_SIZE));

    map.setSiteAPos(glm::vec3(33.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.setSiteBPos(glm::vec3(20.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.setSiteCPos(glm::vec3(8.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
}

void MapGen::generateAscent(Map& map)
{
    buildPerimeter(map);

    // Site A: Top Right (x: 26..38, z: 3..16)
    buildWallRect(map, 26, 3, 38, 16);
    map.setTile(26, 12, TileType::Empty);
    map.setTile(26, 13, TileType::Empty);
    map.setTile(32, 16, TileType::Empty);
    map.setTile(33, 16, TileType::Empty);

    // Radianite Generator cubes & Italian Cypress trees
    map.setTile(32, 8, TileType::RadianiteBox);
    map.setTile(32, 9, TileType::RadianiteBox);
    map.setTile(33, 8, TileType::RadianiteBox);
    map.setTile(33, 9, TileType::RadianiteBox);
    map.setTile(36, 12, TileType::MetalBox);
    map.setTile(29, 6, TileType::Tree);        // Italian Cypress
    map.setTile(36, 6, TileType::Tree);
    map.setTile(28, 14, TileType::LampPost);   // Venetian street lamp
    map.setTile(35, 14, TileType::Barrel);
    map.setTile(30, 15, TileType::Planter);
    map.setTile(32, 10, TileType::SiteA);

    // Site B: Top Left (x: 3..15, z: 3..16)
    buildWallRect(map, 3, 3, 15, 16);
    map.setTile(15, 12, TileType::Empty);
    map.setTile(15, 13, TileType::Empty);
    map.setTile(9, 16, TileType::Empty);
    map.setTile(10, 16, TileType::Empty);
    map.setTile(8, 8, TileType::RadianiteBox);
    map.setTile(9, 8, TileType::RadianiteBox);
    map.setTile(8, 9, TileType::RadianiteBox);
    map.setTile(5, 13, TileType::MetalBox);
    map.setTile(12, 6, TileType::Tree);        // Italian Cypress
    map.setTile(5, 5, TileType::Tree);
    map.setTile(13, 14, TileType::LampPost);
    map.setTile(6, 10, TileType::Barrel);
    map.setTile(7, 10, TileType::Barrel);
    map.setTile(9, 10, TileType::SiteB);

    // Mid Courtyard
    buildWallRect(map, 14, 19, 27, 28);
    map.setTile(20, 19, TileType::Empty);
    map.setTile(21, 19, TileType::Empty);
    map.setTile(20, 28, TileType::Empty);
    map.setTile(21, 28, TileType::Empty);
    map.setTile(14, 23, TileType::Empty);
    map.setTile(27, 23, TileType::Empty);

    // Mid Courtyard Cypress Trees, Lamp Posts, and Planters
    map.setTile(18, 22, TileType::Tree);       // Cypress tree in courtyard
    map.setTile(23, 22, TileType::Tree);       // Cypress tree in courtyard
    map.setTile(17, 25, TileType::LampPost);   // Street lamp
    map.setTile(24, 25, TileType::LampPost);   // Street lamp
    map.setTile(18, 25, TileType::RadianiteBox);
    map.setTile(23, 25, TileType::MetalBox);
    map.setTile(20, 24, TileType::Planter);
    map.setTile(21, 24, TileType::Planter);

    map.setTile(20, 6, TileType::Tree);
    map.setTile(21, 6, TileType::Tree);

    map.setPlayerSpawn(glm::vec3(21.0f * Map::TILE_SIZE, 0.0f, 36.0f * Map::TILE_SIZE));

    map.addEnemySpawn(glm::vec3(32.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(36.0f * Map::TILE_SIZE, 0.0f, 6.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(9.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(6.0f * Map::TILE_SIZE, 0.0f, 6.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(20.0f * Map::TILE_SIZE, 0.0f, 24.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(20.0f * Map::TILE_SIZE, 0.0f, 7.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(29.0f * Map::TILE_SIZE, 0.0f, 22.0f * Map::TILE_SIZE));
    map.addEnemySpawn(glm::vec3(11.0f * Map::TILE_SIZE, 0.0f, 22.0f * Map::TILE_SIZE));

    map.setSiteAPos(glm::vec3(32.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
    map.setSiteBPos(glm::vec3(9.0f * Map::TILE_SIZE, 0.0f, 10.0f * Map::TILE_SIZE));
}
