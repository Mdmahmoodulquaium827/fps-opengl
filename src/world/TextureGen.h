#pragma once

#include "core/Texture.h"
#include <memory>
#include <unordered_map>
#include <string>

enum class GameTexture
{
    // Bind (Moroccan Desert Outpost)
    BindFloorSand,
    BindFloorMosaic,
    BindFloorMetal,
    BindWallSandstone,
    BindWallAdobe,

    // Haven (Highland Monastery & Pagoda Gardens)
    HavenFloorSlate,
    HavenFloorGrass,
    HavenFloorWood,
    HavenWallMonastery,
    HavenWallStone,

    // Ascent (Floating Venetian Piazza & Palazzo)
    AscentFloorCobble,
    AscentFloorMarble,
    AscentFloorTravertine,
    AscentWallBrick,
    AscentWallStucco,

    // Tactical Props & Shared Architectural Surfaces
    RadianiteCrate,
    MetalCrate,
    WoodCrate,
    StripedCanopy,
    CeilingTile,
    SiteA_Decal,
    SiteB_Decal,
    SiteC_Decal,

    Count
};

class TextureManager
{
public:
    static TextureManager& get();

    void init();
    const Texture* getTexture(GameTexture type) const;
    void bind(GameTexture type, unsigned int unit = 0) const;

private:
    TextureManager() = default;
    void generateAllProceduralTextures();

    std::unordered_map<int, std::unique_ptr<Texture>> mTextures;
};
