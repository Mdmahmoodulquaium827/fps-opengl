#include "world/MapRenderer.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void MapRenderer::addQuad(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                          const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3,
                          const glm::vec3& normal, float uvScaleX, float uvScaleY, const glm::vec4& color)
{
    unsigned int baseIndex = static_cast<unsigned int>(vertices.size());

    vertices.push_back({p0, normal, {0.0f, 0.0f}, color});
    vertices.push_back({p1, normal, {uvScaleX, 0.0f}, color});
    vertices.push_back({p2, normal, {uvScaleX, uvScaleY}, color});
    vertices.push_back({p3, normal, {0.0f, uvScaleY}, color});

    indices.push_back(baseIndex + 0);
    indices.push_back(baseIndex + 1);
    indices.push_back(baseIndex + 2);

    indices.push_back(baseIndex + 2);
    indices.push_back(baseIndex + 3);
    indices.push_back(baseIndex + 0);
}

void MapRenderer::addCube(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                          const glm::vec3& center, const glm::vec3& size, const glm::vec4& color)
{
    float hx = size.x * 0.5f;
    float hy = size.y * 0.5f;
    float hz = size.z * 0.5f;

    // +Z Front
    addQuad(vertices, indices,
            center + glm::vec3(-hx, -hy,  hz),
            center + glm::vec3( hx, -hy,  hz),
            center + glm::vec3( hx,  hy,  hz),
            center + glm::vec3(-hx,  hy,  hz),
            glm::vec3(0.0f, 0.0f, 1.0f), 1.0f, 1.0f, color);

    // -Z Back
    addQuad(vertices, indices,
            center + glm::vec3( hx, -hy, -hz),
            center + glm::vec3(-hx, -hy, -hz),
            center + glm::vec3(-hx,  hy, -hz),
            center + glm::vec3( hx,  hy, -hz),
            glm::vec3(0.0f, 0.0f, -1.0f), 1.0f, 1.0f, color);

    // -X Left
    addQuad(vertices, indices,
            center + glm::vec3(-hx, -hy, -hz),
            center + glm::vec3(-hx, -hy,  hz),
            center + glm::vec3(-hx,  hy,  hz),
            center + glm::vec3(-hx,  hy, -hz),
            glm::vec3(-1.0f, 0.0f, 0.0f), 1.0f, 1.0f, color);

    // +X Right
    addQuad(vertices, indices,
            center + glm::vec3( hx, -hy,  hz),
            center + glm::vec3( hx, -hy, -hz),
            center + glm::vec3( hx,  hy, -hz),
            center + glm::vec3( hx,  hy,  hz),
            glm::vec3(1.0f, 0.0f, 0.0f), 1.0f, 1.0f, color);

    // +Y Top
    addQuad(vertices, indices,
            center + glm::vec3(-hx,  hy,  hz),
            center + glm::vec3( hx,  hy,  hz),
            center + glm::vec3( hx,  hy, -hz),
            center + glm::vec3(-hx,  hy, -hz),
            glm::vec3(0.0f, 1.0f, 0.0f), 1.0f, 1.0f, color);

    // -Y Bottom
    addQuad(vertices, indices,
            center + glm::vec3(-hx, -hy, -hz),
            center + glm::vec3( hx, -hy, -hz),
            center + glm::vec3( hx, -hy,  hz),
            center + glm::vec3(-hx, -hy,  hz),
            glm::vec3(0.0f, -1.0f, 0.0f), 1.0f, 1.0f, color);
}

void MapRenderer::addCylinder(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                             const glm::vec3& base, float radius, float height, int segments, const glm::vec4& color)
{
    unsigned int baseIndex = static_cast<unsigned int>(vertices.size());

    for (int i = 0; i <= segments; ++i)
    {
        float angle = static_cast<float>(i) * 2.0f * static_cast<float>(M_PI) / static_cast<float>(segments);
        float x = std::cos(angle);
        float z = std::sin(angle);
        glm::vec3 norm(x, 0.0f, z);

        vertices.push_back({base + glm::vec3(x * radius, height, z * radius), norm, {static_cast<float>(i) / segments, 1.0f}, color});
        vertices.push_back({base + glm::vec3(x * radius, 0.0f,   z * radius), norm, {static_cast<float>(i) / segments, 0.0f}, color});
    }

    for (int i = 0; i < segments; ++i)
    {
        unsigned int t1 = baseIndex + i * 2;
        unsigned int b1 = baseIndex + i * 2 + 1;
        unsigned int t2 = baseIndex + (i + 1) * 2;
        unsigned int b2 = baseIndex + (i + 1) * 2 + 1;

        indices.push_back(t1); indices.push_back(b1); indices.push_back(t2);
        indices.push_back(t2); indices.push_back(b1); indices.push_back(b2);
    }
}

void MapRenderer::addTree(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos)
{
    glm::vec4 trunkColor(0.35f, 0.24f, 0.15f, 1.0f);
    glm::vec4 foliage1(0.12f, 0.48f, 0.18f, 1.0f);
    glm::vec4 foliage2(0.16f, 0.58f, 0.24f, 1.0f);
    glm::vec4 foliage3(0.20f, 0.68f, 0.30f, 1.0f);

    // Trunk
    addCylinder(vertices, indices, pos, 0.22f, 2.0f, 8, trunkColor);

    // Layer 1 Canopy
    addCube(vertices, indices, pos + glm::vec3(0.0f, 2.5f, 0.0f), glm::vec3(1.8f, 1.2f, 1.8f), foliage1);
    // Layer 2 Canopy
    addCube(vertices, indices, pos + glm::vec3(0.0f, 3.4f, 0.0f), glm::vec3(1.3f, 1.0f, 1.3f), foliage2);
    // Layer 3 Canopy top
    addCube(vertices, indices, pos + glm::vec3(0.0f, 4.2f, 0.0f), glm::vec3(0.8f, 0.8f, 0.8f), foliage3);
}

void MapRenderer::addPalmTree(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos)
{
    glm::vec4 trunkColor(0.50f, 0.38f, 0.25f, 1.0f);
    glm::vec4 frondColor(0.22f, 0.68f, 0.18f, 1.0f);

    // Slender curved palm trunk
    addCylinder(vertices, indices, pos, 0.18f, 3.8f, 8, trunkColor);

    // Spreading palm fronds (cross quads at top)
    glm::vec3 top = pos + glm::vec3(0.0f, 3.8f, 0.0f);
    float frondSpan = 2.2f;

    addCube(vertices, indices, top + glm::vec3(0.0f, 0.1f, 0.0f), glm::vec3(frondSpan, 0.15f, 0.5f), frondColor);
    addCube(vertices, indices, top + glm::vec3(0.0f, 0.1f, 0.0f), glm::vec3(0.5f, 0.15f, frondSpan), frondColor);

    // Diagonal fronds
    addCube(vertices, indices, top + glm::vec3(0.0f, -0.1f, 0.0f), glm::vec3(frondSpan * 0.7f, 0.12f, frondSpan * 0.7f), frondColor);
    // Top crown
    addCube(vertices, indices, top + glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(0.6f, 0.4f, 0.6f), frondColor);
}

void MapRenderer::addLampPost(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos)
{
    glm::vec4 poleColor(0.22f, 0.24f, 0.28f, 1.0f);
    glm::vec4 baseColor(0.18f, 0.18f, 0.20f, 1.0f);

    // Base pedestal
    addCube(vertices, indices, pos + glm::vec3(0.0f, 0.15f, 0.0f), glm::vec3(0.45f, 0.3f, 0.45f), baseColor);
    // Tall lamp post pole
    addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.3f, 0.0f), 0.08f, 3.2f, 8, poleColor);
    // Top lantern fixture frame
    addCube(vertices, indices, pos + glm::vec3(0.0f, 3.65f, 0.0f), glm::vec3(0.35f, 0.4f, 0.35f), poleColor);
}

void MapRenderer::addBarrel(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos)
{
    glm::vec4 barrelColor(0.32f, 0.22f, 0.16f, 1.0f);
    glm::vec4 bandColor(0.18f, 0.19f, 0.22f, 1.0f);

    addCylinder(vertices, indices, pos, 0.32f, 1.15f, 10, barrelColor);
    // Metal reinforcing bands
    addCube(vertices, indices, pos + glm::vec3(0.0f, 0.25f, 0.0f), glm::vec3(0.68f, 0.06f, 0.68f), bandColor);
    addCube(vertices, indices, pos + glm::vec3(0.0f, 0.90f, 0.0f), glm::vec3(0.68f, 0.06f, 0.68f), bandColor);
}

void MapRenderer::addPlanter(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const glm::vec3& pos)
{
    glm::vec4 stoneBox(0.45f, 0.45f, 0.48f, 1.0f);
    glm::vec4 bushColor(0.18f, 0.62f, 0.25f, 1.0f);

    // Stone planter box
    addCube(vertices, indices, pos + glm::vec3(0.0f, 0.35f, 0.0f), glm::vec3(1.1f, 0.7f, 1.1f), stoneBox);
    // Green shrub / hedge
    addCube(vertices, indices, pos + glm::vec3(0.0f, 0.95f, 0.0f), glm::vec3(0.95f, 0.6f, 0.95f), bushColor);
}

void MapRenderer::buildSkyDome()
{
    // Generate an open Sky Dome (hemisphere) with beautiful atmospheric zenith-to-horizon gradient!
    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;

    int rings = 20;
    int sectors = 24;
    float radius = 120.0f;

    for (int r = 0; r < rings; ++r)
    {
        float phi = (static_cast<float>(r) / (rings - 1)) * (static_cast<float>(M_PI) * 0.5f); // 0 to 90 deg (zenith to horizon)
        float y = std::cos(phi);
        float ringRadius = std::sin(phi);

        // Zenith is deep sky blue; horizon is warm hazy light blue
        float t = static_cast<float>(r) / (rings - 1);
        glm::vec4 skyColor = glm::mix(
            glm::vec4(0.16f, 0.45f, 0.88f, 1.0f), // Zenith deep blue
            glm::vec4(0.72f, 0.82f, 0.92f, 1.0f), // Horizon haze
            t
        );

        for (int s = 0; s < sectors; ++s)
        {
            float theta = (static_cast<float>(s) / sectors) * (static_cast<float>(M_PI) * 2.0f);
            float x = std::cos(theta) * ringRadius;
            float z = std::sin(theta) * ringRadius;

            glm::vec3 pos = glm::vec3(x, y, z) * radius;
            glm::vec3 norm = -glm::normalize(pos); // Inward facing

            verts.push_back({pos, norm, {static_cast<float>(s) / sectors, t}, skyColor});
        }
    }

    for (int r = 0; r < rings - 1; ++r)
    {
        for (int s = 0; s < sectors; ++s)
        {
            int nextS = (s + 1) % sectors;
            unsigned int cur = r * sectors + s;
            unsigned int next = (r + 1) * sectors + s;
            unsigned int curNext = r * sectors + nextS;
            unsigned int nextNext = (r + 1) * sectors + nextS;

            idx.push_back(cur);
            idx.push_back(next);
            idx.push_back(curNext);

            idx.push_back(curNext);
            idx.push_back(next);
            idx.push_back(nextNext);
        }
    }

    mSkyDomeMesh.setup(verts, idx, false);
}

void MapRenderer::build(const Map& map)
{
    buildSkyDome();

    std::vector<Vertex> floorVerts, wallVerts, ceilingVerts;
    std::vector<unsigned int> floorIdx, wallIdx, ceilingIdx;

    std::vector<Vertex> radVerts, metalVerts;
    std::vector<unsigned int> radIdx, metalIdx;

    std::vector<Vertex> propsVerts, lampLightVerts;
    std::vector<unsigned int> propsIdx, lampLightIdx;

    std::vector<Vertex> siteAVerts, siteBVerts, siteCVerts;
    std::vector<unsigned int> siteAIdx, siteBIdx, siteCIdx;

    switch (map.getMapId())
    {
        case MapId::Bind:
            mFloorTex = GameTexture::BindFloor;
            mWallTex = GameTexture::BindWall;
            break;
        case MapId::Haven:
            mFloorTex = GameTexture::HavenFloor;
            mWallTex = GameTexture::HavenWall;
            break;
        case MapId::Ascent:
            mFloorTex = GameTexture::AscentFloor;
            mWallTex = GameTexture::AscentWall;
            break;
    }

    float ts = Map::TILE_SIZE;
    float wh = Map::WALL_HEIGHT;
    float bh = Map::BOX_HEIGHT;

    for (int z = 0; z < Map::HEIGHT; ++z)
    {
        for (int x = 0; x < Map::WIDTH; ++x)
        {
            float wx = x * ts;
            float wz = z * ts;
            glm::vec3 tileCenter(wx + ts * 0.5f, 0.0f, wz + ts * 0.5f);

            // Ground / Floor Quad
            addQuad(floorVerts, floorIdx,
                    {wx, 0.0f, wz + ts},
                    {wx + ts, 0.0f, wz + ts},
                    {wx + ts, 0.0f, wz},
                    {wx, 0.0f, wz},
                    {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);

            TileType t = map.getTile(x, z);

            if (t == TileType::Wall || t == TileType::Pillar)
            {
                // Wall top
                addQuad(wallVerts, wallIdx,
                        {wx, wh, wz + ts},
                        {wx + ts, wh, wz + ts},
                        {wx + ts, wh, wz},
                        {wx, wh, wz},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);

                // Exposed side faces
                if (!map.isSolid(x, z - 1))
                {
                    addQuad(wallVerts, wallIdx,
                            {wx + ts, 0.0f, wz}, {wx, 0.0f, wz},
                            {wx, wh, wz}, {wx + ts, wh, wz},
                            {0.0f, 0.0f, -1.0f}, 1.0f, 2.0f);
                }
                if (!map.isSolid(x, z + 1))
                {
                    addQuad(wallVerts, wallIdx,
                            {wx, 0.0f, wz + ts}, {wx + ts, 0.0f, wz + ts},
                            {wx + ts, wh, wz + ts}, {wx, wh, wz + ts},
                            {0.0f, 0.0f, 1.0f}, 1.0f, 2.0f);
                }
                if (!map.isSolid(x - 1, z))
                {
                    addQuad(wallVerts, wallIdx,
                            {wx, 0.0f, wz}, {wx, 0.0f, wz + ts},
                            {wx, wh, wz + ts}, {wx, wh, wz},
                            {-1.0f, 0.0f, 0.0f}, 1.0f, 2.0f);
                }
                if (!map.isSolid(x + 1, z))
                {
                    addQuad(wallVerts, wallIdx,
                            {wx + ts, 0.0f, wz + ts}, {wx + ts, 0.0f, wz},
                            {wx + ts, wh, wz}, {wx + ts, wh, wz + ts},
                            {1.0f, 0.0f, 0.0f}, 1.0f, 2.0f);
                }
            }
            else if (t == TileType::RadianiteBox)
            {
                addCube(radVerts, radIdx, glm::vec3(wx + ts * 0.5f, bh * 0.5f, wz + ts * 0.5f), glm::vec3(ts * 0.96f, bh, ts * 0.96f));
            }
            else if (t == TileType::MetalBox)
            {
                addCube(metalVerts, metalIdx, glm::vec3(wx + ts * 0.5f, bh * 0.5f, wz + ts * 0.5f), glm::vec3(ts * 0.96f, bh, ts * 0.96f));
            }
            else if (t == TileType::Tree)
            {
                addTree(propsVerts, propsIdx, tileCenter);
            }
            else if (t == TileType::PalmTree)
            {
                addPalmTree(propsVerts, propsIdx, tileCenter);
            }
            else if (t == TileType::LampPost)
            {
                addLampPost(propsVerts, propsIdx, tileCenter);
                // Emissive glowing lantern bulb at top of lamp post
                addCube(lampLightVerts, lampLightIdx, tileCenter + glm::vec3(0.0f, 3.65f, 0.0f), glm::vec3(0.25f, 0.25f, 0.25f), glm::vec4(1.0f, 0.95f, 0.65f, 1.0f));
            }
            else if (t == TileType::Barrel)
            {
                addBarrel(propsVerts, propsIdx, tileCenter);
            }
            else if (t == TileType::Planter)
            {
                addPlanter(propsVerts, propsIdx, tileCenter);
            }
            else if (t == TileType::IndoorCeiling)
            {
                addQuad(ceilingVerts, ceilingIdx,
                        {wx, wh, wz}, {wx + ts, wh, wz},
                        {wx + ts, wh, wz + ts}, {wx, wh, wz + ts},
                        {0.0f, -1.0f, 0.0f}, 1.0f, 1.0f);
            }
            else if (t == TileType::SiteA)
            {
                float dy = 0.02f;
                addQuad(siteAVerts, siteAIdx,
                        {wx + 0.2f, dy, wz + ts - 0.2f}, {wx + ts - 0.2f, dy, wz + ts - 0.2f},
                        {wx + ts - 0.2f, dy, wz + 0.2f}, {wx + 0.2f, dy, wz + 0.2f},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);
            }
            else if (t == TileType::SiteB)
            {
                float dy = 0.02f;
                addQuad(siteBVerts, siteBIdx,
                        {wx + 0.2f, dy, wz + ts - 0.2f}, {wx + ts - 0.2f, dy, wz + ts - 0.2f},
                        {wx + ts - 0.2f, dy, wz + 0.2f}, {wx + 0.2f, dy, wz + 0.2f},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);
            }
            else if (t == TileType::SiteC)
            {
                float dy = 0.02f;
                addQuad(siteCVerts, siteCIdx,
                        {wx + 0.2f, dy, wz + ts - 0.2f}, {wx + ts - 0.2f, dy, wz + ts - 0.2f},
                        {wx + ts - 0.2f, dy, wz + 0.2f}, {wx + 0.2f, dy, wz + 0.2f},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);
            }
        }
    }

    mFloorMesh.setup(floorVerts, floorIdx, false);
    mWallMesh.setup(wallVerts, wallIdx, false);
    mCeilingMesh.setup(ceilingVerts, ceilingIdx, false);
    mRadianiteMesh.setup(radVerts, radIdx, false);
    mMetalBoxMesh.setup(metalVerts, metalIdx, false);
    mPropsMesh.setup(propsVerts, propsIdx, false);
    mLampLightMesh.setup(lampLightVerts, lampLightIdx, false);
    mSiteAMesh.setup(siteAVerts, siteAIdx, false);
    mSiteBMesh.setup(siteBVerts, siteBIdx, false);
    mSiteCMesh.setup(siteCVerts, siteCIdx, false);
}

void MapRenderer::renderSky(const Shader& shader, const glm::vec3& cameraPos) const
{
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE); // Don't write depth for sky dome

    glm::mat4 skyModel = glm::translate(glm::mat4(1.0f), cameraPos);

    shader.use();
    shader.setMat4("uModel", skyModel);
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 0.65f);

    mSkyDomeMesh.draw();

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    shader.setFloat("uEmissive", 0.0f);
}

void MapRenderer::render(const Shader& shader, const Map& /*map*/) const
{
    auto& tm = TextureManager::get();

    // Floor
    tm.bind(mFloorTex, 0);
    shader.setInt("uTexture", 0);
    shader.setInt("uUseTexture", 1);
    shader.setFloat("uEmissive", 0.0f);
    mFloorMesh.draw();

    // Walls
    tm.bind(mWallTex, 0);
    mWallMesh.draw();

    // Indoor ceilings (if any)
    if (mCeilingMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::CeilingTile, 0);
        mCeilingMesh.draw();
    }

    // Metal boxes
    tm.bind(GameTexture::MetalCrate, 0);
    mMetalBoxMesh.draw();

    // Radianite boxes (glowing energy crates)
    tm.bind(GameTexture::RadianiteCrate, 0);
    shader.setFloat("uEmissive", 0.35f);
    mRadianiteMesh.draw();
    shader.setFloat("uEmissive", 0.0f);

    // Props: Trees, Palm trees, Barrels, Planters, Lamp posts
    if (mPropsMesh.getIndexCount() > 0)
    {
        shader.setInt("uUseTexture", 0);
        mPropsMesh.draw();
    }

    // Glowing Lamp Post Lantern Bulbs
    if (mLampLightMesh.getIndexCount() > 0)
    {
        shader.setInt("uUseTexture", 0);
        shader.setFloat("uEmissive", 1.0f); // Bright lantern glow
        mLampLightMesh.draw();
        shader.setFloat("uEmissive", 0.0f);
    }

    // Site decals
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader.setFloat("uEmissive", 0.5f);
    shader.setInt("uUseTexture", 1);

    if (mSiteAMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::SiteA_Decal, 0);
        mSiteAMesh.draw();
    }
    if (mSiteBMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::SiteB_Decal, 0);
        mSiteBMesh.draw();
    }
    if (mSiteCMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::SiteC_Decal, 0);
        mSiteCMesh.draw();
    }

    shader.setFloat("uEmissive", 0.0f);
}
