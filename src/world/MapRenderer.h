#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include "world/Map.h"
#include "world/TextureGen.h"
#include <memory>

class MapRenderer
{
public:
    MapRenderer() = default;
    ~MapRenderer() = default;

    void build(const Map& map);
    void render(const Shader& shader, const Map& map) const;
    void renderSky(const Shader& shader, const glm::vec3& cameraPos) const;

private:
    void addQuad(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                 const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3,
                 const glm::vec3& normal, float uvScaleX, float uvScaleY, const glm::vec4& color = glm::vec4(1.0f));

    void addCube(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                 const glm::vec3& center, const glm::vec3& size, const glm::vec4& color = glm::vec4(1.0f));

    void addCylinder(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                     const glm::vec3& base, float radius, float height, int segments, const glm::vec4& color);

    void addTree(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos);
    void addPalmTree(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos);
    void addLampPost(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos);
    void addBarrel(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos);
    void addPlanter(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos);

    void buildSkyDome();

    Mesh mFloorMesh;
    Mesh mWallMesh;
    Mesh mCeilingMesh;
    Mesh mRadianiteMesh;
    Mesh mMetalBoxMesh;
    Mesh mPropsMesh;       // Trees, palms, barrels, planters, lamp posts
    Mesh mLampLightMesh;   // Emissive glowing lamp lantern bulbs
    Mesh mSiteAMesh;
    Mesh mSiteBMesh;
    Mesh mSiteCMesh;
    Mesh mSkyDomeMesh;

    GameTexture mFloorTex = GameTexture::BindFloor;
    GameTexture mWallTex = GameTexture::BindWall;
};
