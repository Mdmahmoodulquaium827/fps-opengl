#pragma once

#include "core/Texture.h"
#include <memory>
#include <unordered_map>
#include <string>

enum class GameTexture
{
    // Bind textures
    BindWall,
    BindFloor,
    BindTrim,

    // Haven textures
    HavenWall,
    HavenFloor,
    HavenWood,

    // Ascent textures
    AscentWall,
    AscentFloor,
    AscentPlaster,

    // Common Valorant props
    RadianiteCrate,
    MetalCrate,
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
