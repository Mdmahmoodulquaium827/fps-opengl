#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include "world/Map.h"
#include "world/TextureGen.h"
#include <array>
#include <vector>

struct PointLight
{
    glm::vec3 position{0.0f};
    glm::vec3 color{1.0f};
    float radius = 10.0f;
};

struct MapAtmosphere
{
    glm::vec3 zenithColor{0.15f, 0.45f, 0.88f};
    glm::vec3 horizonColor{0.75f, 0.85f, 0.94f};
    glm::vec3 sunDir{0.5f, 0.85f, 0.35f};
    glm::vec3 sunColor{1.0f, 0.98f, 0.90f};
    glm::vec3 ambientColor{0.36f, 0.40f, 0.46f};
    glm::vec3 fogColor{0.68f, 0.78f, 0.88f};
    float fogStart = 36.0f;
    float fogSpan = 62.0f;
};

class MapRenderer
{
public:
    static constexpr int MAX_POINT_LIGHTS = 24;

    MapRenderer() = default;
    ~MapRenderer() = default;

    void build(const Map& map);
    void render(const Shader& shader, const Map& map) const;
    void renderSky(const Shader& shader, const glm::vec3& cameraPos) const;

    const std::vector<PointLight>& getPointLights() const { return mPointLights; }
    const MapAtmosphere& getAtmosphere() const { return mAtmosphere; }

private:
    void addQuad(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                 const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3,
                 const glm::vec3& normal, float uvScaleX, float uvScaleY, const glm::vec4& color = glm::vec4(1.0f));

    void addQuadAO(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                   const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3,
                   const glm::vec3& normal, float uvScaleX, float uvScaleY,
                   float ao0, float ao1, float ao2, float ao3);

    void addCube(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                 const glm::vec3& center, const glm::vec3& size,
                 const glm::vec4& color = glm::vec4(1.0f), bool includeBottom = false);

    void addRotatedBox(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                       const glm::vec3& pivot, const glm::vec3& size,
                       float yawRad, float pitchRad, const glm::vec4& color);

    void addCylinder(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                     const glm::vec3& base, float radiusBottom, float radiusTop,
                     float height, int segments, const glm::vec4& color);

    void addRampGeometry(std::vector<Vertex>& topVerts, std::vector<unsigned int>& topIdx,
                         std::vector<Vertex>& sideVerts, std::vector<unsigned int>& sideIdx,
                         float wx, float wz, float ts, float maxH, TileType rampType);

    void addArchwayGeometry(std::vector<Vertex>& wallVerts, std::vector<unsigned int>& wallIdx,
                            std::vector<Vertex>& trimVerts, std::vector<unsigned int>& trimIdx,
                            const Map& map, int gx, int gz, float wx, float wz, float ts, float wh);

    void addPillarGeometry(std::vector<Vertex>& wallVerts, std::vector<unsigned int>& wallIdx,
                           std::vector<Vertex>& trimVerts, std::vector<unsigned int>& trimIdx,
                           const glm::vec3& center, float wh, MapId mapId);

    // Map-themed foliage, lanterns, fountains, barrels & planters
    void addThemedTree(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                       const glm::vec3& pos, MapId mapId, int gx, int gz);
    void addDesertPalm(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                       const glm::vec3& pos, int gx, int gz);
    void addThemedLamp(std::vector<Vertex>& propVerts, std::vector<unsigned int>& propIdx,
                       std::vector<Vertex>& glowVerts, std::vector<unsigned int>& glowIdx,
                       const glm::vec3& pos, MapId mapId);
    void addThemedFountain(std::vector<Vertex>& propVerts, std::vector<unsigned int>& propIdx,
                           std::vector<Vertex>& glowVerts, std::vector<unsigned int>& glowIdx,
                           const glm::vec3& pos, MapId mapId);
    void addThemedBarrel(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                         const glm::vec3& pos, MapId mapId);
    void addThemedPlanter(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                          const glm::vec3& pos, MapId mapId);
    void addTeleporterArch(std::vector<Vertex>& frameVerts, std::vector<unsigned int>& frameIdx,
                           std::vector<Vertex>& glowVerts, std::vector<unsigned int>& glowIdx,
                           const glm::vec3& pos);

    void tryAddPointLight(const glm::vec3& pos, const glm::vec3& color, float radius, float minMergeDist = 3.5f);
    void configureAtmosphere(MapId mapId);
    void buildSkyDome(MapId mapId);

    std::array<Mesh, 3> mFloorMeshes;
    std::array<Mesh, 2> mWallMeshes;
    Mesh mCeilingMesh;
    Mesh mCanopyMesh;
    Mesh mRadianiteMesh;
    Mesh mMetalBoxMesh;
    Mesh mWoodCrateMesh;
    Mesh mPropsMesh;
    Mesh mLampLightMesh;
    Mesh mTeleporterGlowMesh;
    Mesh mSiteAMesh;
    Mesh mSiteBMesh;
    Mesh mSiteCMesh;
    Mesh mSkyDomeMesh;

    std::vector<PointLight> mPointLights;
    MapAtmosphere mAtmosphere{};

    std::array<GameTexture, 3> mFloorTextures{
        GameTexture::BindFloorSand, GameTexture::BindFloorMosaic, GameTexture::BindFloorMetal
    };
    std::array<GameTexture, 2> mWallTextures{
        GameTexture::BindWallSandstone, GameTexture::BindWallAdobe
    };
};
