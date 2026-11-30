#include "world/MapRenderer.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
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

void MapRenderer::addQuadAO(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                            const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3,
                            const glm::vec3& normal, float uvScaleX, float uvScaleY,
                            float ao0, float ao1, float ao2, float ao3)
{
    unsigned int baseIndex = static_cast<unsigned int>(vertices.size());

    vertices.push_back({p0, normal, {0.0f, 0.0f},         glm::vec4(ao0, ao0, ao0, 1.0f)});
    vertices.push_back({p1, normal, {uvScaleX, 0.0f},     glm::vec4(ao1, ao1, ao1, 1.0f)});
    vertices.push_back({p2, normal, {uvScaleX, uvScaleY}, glm::vec4(ao2, ao2, ao2, 1.0f)});
    vertices.push_back({p3, normal, {0.0f, uvScaleY},     glm::vec4(ao3, ao3, ao3, 1.0f)});

    indices.push_back(baseIndex + 0);
    indices.push_back(baseIndex + 1);
    indices.push_back(baseIndex + 2);

    indices.push_back(baseIndex + 2);
    indices.push_back(baseIndex + 3);
    indices.push_back(baseIndex + 0);
}

void MapRenderer::addCube(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                          const glm::vec3& center, const glm::vec3& size,
                          const glm::vec4& color, bool includeBottom)
{
    float hx = size.x * 0.5f;
    float hy = size.y * 0.5f;
    float hz = size.z * 0.5f;

    addQuad(vertices, indices,
            center + glm::vec3(-hx, -hy,  hz),
            center + glm::vec3( hx, -hy,  hz),
            center + glm::vec3( hx,  hy,  hz),
            center + glm::vec3(-hx,  hy,  hz),
            glm::vec3(0.0f, 0.0f, 1.0f), 1.0f, 1.0f, color);

    addQuad(vertices, indices,
            center + glm::vec3( hx, -hy, -hz),
            center + glm::vec3(-hx, -hy, -hz),
            center + glm::vec3(-hx,  hy, -hz),
            center + glm::vec3( hx,  hy, -hz),
            glm::vec3(0.0f, 0.0f, -1.0f), 1.0f, 1.0f, color);

    addQuad(vertices, indices,
            center + glm::vec3(-hx, -hy, -hz),
            center + glm::vec3(-hx, -hy,  hz),
            center + glm::vec3(-hx,  hy,  hz),
            center + glm::vec3(-hx,  hy, -hz),
            glm::vec3(-1.0f, 0.0f, 0.0f), 1.0f, 1.0f, color);

    addQuad(vertices, indices,
            center + glm::vec3( hx, -hy,  hz),
            center + glm::vec3( hx, -hy, -hz),
            center + glm::vec3( hx,  hy, -hz),
            center + glm::vec3( hx,  hy,  hz),
            glm::vec3(1.0f, 0.0f, 0.0f), 1.0f, 1.0f, color);

    addQuad(vertices, indices,
            center + glm::vec3(-hx,  hy,  hz),
            center + glm::vec3( hx,  hy,  hz),
            center + glm::vec3( hx,  hy, -hz),
            center + glm::vec3(-hx,  hy, -hz),
            glm::vec3(0.0f, 1.0f, 0.0f), 1.0f, 1.0f, color);

    if (includeBottom)
    {
        addQuad(vertices, indices,
                center + glm::vec3(-hx, -hy, -hz),
                center + glm::vec3( hx, -hy, -hz),
                center + glm::vec3( hx, -hy,  hz),
                center + glm::vec3(-hx, -hy,  hz),
                glm::vec3(0.0f, -1.0f, 0.0f), 1.0f, 1.0f, color);
    }
}

void MapRenderer::addRotatedBox(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                                const glm::vec3& pivot, const glm::vec3& size,
                                float yawRad, float pitchRad, const glm::vec4& color)
{
    unsigned int startVert = static_cast<unsigned int>(vertices.size());
    // Build centered along +Z from pivot so palm fronds / branches radiate cleanly
    addCube(vertices, indices, glm::vec3(0.0f, 0.0f, size.z * 0.5f), size, color, true);

    glm::mat4 rot = glm::rotate(glm::mat4(1.0f), yawRad, glm::vec3(0.0f, 1.0f, 0.0f));
    rot = glm::rotate(rot, pitchRad, glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat3 normMat(rot);

    for (size_t i = startVert; i < vertices.size(); ++i)
    {
        glm::vec4 tp = rot * glm::vec4(vertices[i].position, 1.0f);
        vertices[i].position = pivot + glm::vec3(tp);
        vertices[i].normal = glm::normalize(normMat * vertices[i].normal);
    }
}

void MapRenderer::addCylinder(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                              const glm::vec3& base, float radiusBottom, float radiusTop,
                              float height, int segments, const glm::vec4& color)
{
    unsigned int baseIndex = static_cast<unsigned int>(vertices.size());

    for (int i = 0; i <= segments; ++i)
    {
        float angle = static_cast<float>(i) * 2.0f * static_cast<float>(M_PI) / static_cast<float>(segments);
        float x = std::cos(angle);
        float z = std::sin(angle);
        glm::vec3 norm = glm::normalize(glm::vec3(x, (radiusBottom - radiusTop) / std::max(0.05f, height), z));

        vertices.push_back({base + glm::vec3(x * radiusTop,    height, z * radiusTop),    norm, {static_cast<float>(i) / segments, 1.0f}, color});
        vertices.push_back({base + glm::vec3(x * radiusBottom, 0.0f,   z * radiusBottom), norm, {static_cast<float>(i) / segments, 0.0f}, color});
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

    if (radiusTop > 0.01f)
    {
        unsigned int topCenter = static_cast<unsigned int>(vertices.size());
        vertices.push_back({base + glm::vec3(0.0f, height, 0.0f), {0.0f, 1.0f, 0.0f}, {0.5f, 0.5f}, color});
        for (int i = 0; i <= segments; ++i)
        {
            float angle = static_cast<float>(i) * 2.0f * static_cast<float>(M_PI) / static_cast<float>(segments);
            float x = std::cos(angle);
            float z = std::sin(angle);
            vertices.push_back({base + glm::vec3(x * radiusTop, height, z * radiusTop), {0.0f, 1.0f, 0.0f}, {0.5f, 0.5f}, color});
        }
        for (int i = 0; i < segments; ++i)
        {
            indices.push_back(topCenter);
            indices.push_back(topCenter + 2 + i);
            indices.push_back(topCenter + 1 + i);
        }
    }
}

void MapRenderer::addRampGeometry(std::vector<Vertex>& topVerts, std::vector<unsigned int>& topIdx,
                                  std::vector<Vertex>& sideVerts, std::vector<unsigned int>& sideIdx,
                                  float wx, float wz, float ts, float maxH, TileType rampType)
{
    // Corner heights: h00 = (wx, wz), h10 = (wx+ts, wz), h01 = (wx, wz+ts), h11 = (wx+ts, wz+ts)
    float h00 = 0.0f, h10 = 0.0f, h01 = 0.0f, h11 = 0.0f;
    glm::vec3 slopeN(0.0f, 1.0f, 0.0f);

    if (rampType == TileType::RampNorth)
    {
        h00 = maxH; h10 = maxH; h01 = 0.0f; h11 = 0.0f;
        slopeN = glm::normalize(glm::vec3(0.0f, ts, maxH));
    }
    else if (rampType == TileType::RampSouth)
    {
        h00 = 0.0f; h10 = 0.0f; h01 = maxH; h11 = maxH;
        slopeN = glm::normalize(glm::vec3(0.0f, ts, -maxH));
    }
    else if (rampType == TileType::RampEast)
    {
        h00 = 0.0f; h10 = maxH; h01 = 0.0f; h11 = maxH;
        slopeN = glm::normalize(glm::vec3(-maxH, ts, 0.0f));
    }
    else // RampWest
    {
        h00 = maxH; h10 = 0.0f; h01 = maxH; h11 = 0.0f;
        slopeN = glm::normalize(glm::vec3(maxH, ts, 0.0f));
    }

    // Inclined walkable ramp deck
    addQuad(topVerts, topIdx,
            {wx,      h01, wz + ts},
            {wx + ts, h11, wz + ts},
            {wx + ts, h10, wz},
            {wx,      h00, wz},
            slopeN, 1.0f, 1.25f, glm::vec4(0.96f, 0.96f, 0.96f, 1.0f));

    // North vertical face (z = wz)
    if (h00 > 0.01f || h10 > 0.01f)
    {
        addQuad(sideVerts, sideIdx,
                {wx + ts, 0.0f, wz}, {wx, 0.0f, wz},
                {wx, h00, wz}, {wx + ts, h10, wz},
                {0.0f, 0.0f, -1.0f}, 1.0f, 1.0f);
    }
    // South vertical face (z = wz + ts)
    if (h01 > 0.01f || h11 > 0.01f)
    {
        addQuad(sideVerts, sideIdx,
                {wx, 0.0f, wz + ts}, {wx + ts, 0.0f, wz + ts},
                {wx + ts, h11, wz + ts}, {wx, h01, wz + ts},
                {0.0f, 0.0f, 1.0f}, 1.0f, 1.0f);
    }
    // West vertical face (x = wx)
    if (h00 > 0.01f || h01 > 0.01f)
    {
        addQuad(sideVerts, sideIdx,
                {wx, 0.0f, wz}, {wx, 0.0f, wz + ts},
                {wx, h01, wz + ts}, {wx, h00, wz},
                {-1.0f, 0.0f, 0.0f}, 1.0f, 1.0f);
    }
    // East vertical face (x = wx + ts)
    if (h10 > 0.01f || h11 > 0.01f)
    {
        addQuad(sideVerts, sideIdx,
                {wx + ts, 0.0f, wz + ts}, {wx + ts, 0.0f, wz},
                {wx + ts, h10, wz}, {wx + ts, h11, wz + ts},
                {1.0f, 0.0f, 0.0f}, 1.0f, 1.0f);
    }
}

void MapRenderer::addArchwayGeometry(std::vector<Vertex>& wallVerts, std::vector<unsigned int>& wallIdx,
                                     std::vector<Vertex>& trimVerts, std::vector<unsigned int>& trimIdx,
                                     const Map& map, int gx, int gz, float wx, float wz, float ts, float wh)
{
    // Upper masonry lintel spanning y = 2.85 .. wh
    float lintelY = 2.85f;
    float lintelH = wh - lintelY;
    glm::vec3 lintelCenter(wx + ts * 0.5f, lintelY + lintelH * 0.5f, wz + ts * 0.5f);
    addCube(wallVerts, wallIdx, lintelCenter, glm::vec3(ts, lintelH, ts), glm::vec4(1.0f), true);

    // Determine arch orientation by checking adjacent walls/archways along X vs Z
    auto isArchSupport = [&](int nx, int nz) {
        TileType nt = map.getTile(nx, nz);
        return nt == TileType::Wall || nt == TileType::Archway || nt == TileType::Pillar;
    };
    bool spanAlongX = isArchSupport(gx - 1, gz) || isArchSupport(gx + 1, gz);

    glm::vec4 trimCol(0.82f, 0.78f, 0.72f, 1.0f);
    if (map.getMapId() == MapId::Haven) trimCol = glm::vec4(0.55f, 0.22f, 0.18f, 1.0f); // Crimson monastery timber arch!
    else if (map.getMapId() == MapId::Bind) trimCol = glm::vec4(0.76f, 0.60f, 0.40f, 1.0f); // Carved sandstone arch

    // Corbeled arch haunches & side pilasters (thin 0.16m decorative jambs)
    if (spanAlongX)
    {
        addCube(trimVerts, trimIdx, glm::vec3(wx + 0.12f,      1.42f, wz + ts * 0.5f), glm::vec3(0.22f, 2.84f, ts * 0.88f), trimCol, false);
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts - 0.12f, 1.42f, wz + ts * 0.5f), glm::vec3(0.22f, 2.84f, ts * 0.88f), trimCol, false);
        addCube(trimVerts, trimIdx, glm::vec3(wx + 0.34f,      2.58f, wz + ts * 0.5f), glm::vec3(0.42f, 0.52f, ts * 0.92f), trimCol, true);
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts - 0.34f, 2.58f, wz + ts * 0.5f), glm::vec3(0.42f, 0.52f, ts * 0.92f), trimCol, true);
        // Keystone
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts * 0.5f,  2.92f, wz + ts * 0.5f), glm::vec3(0.36f, 0.34f, ts + 0.10f), trimCol, true);
    }
    else
    {
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts * 0.5f, 1.42f, wz + 0.12f),      glm::vec3(ts * 0.88f, 2.84f, 0.22f), trimCol, false);
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts * 0.5f, 1.42f, wz + ts - 0.12f), glm::vec3(ts * 0.88f, 2.84f, 0.22f), trimCol, false);
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts * 0.5f, 2.58f, wz + 0.34f),      glm::vec3(ts * 0.92f, 0.52f, 0.42f), trimCol, true);
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts * 0.5f, 2.58f, wz + ts - 0.34f), glm::vec3(ts * 0.92f, 0.52f, 0.42f), trimCol, true);
        addCube(trimVerts, trimIdx, glm::vec3(wx + ts * 0.5f, 2.92f, wz + ts * 0.5f),  glm::vec3(ts + 0.10f, 0.34f, 0.36f), trimCol, true);
    }
}

void MapRenderer::addPillarGeometry(std::vector<Vertex>& wallVerts, std::vector<unsigned int>& wallIdx,
                                    std::vector<Vertex>& trimVerts, std::vector<unsigned int>& trimIdx,
                                    const glm::vec3& center, float wh, MapId mapId)
{
    glm::vec4 plinthCol(0.62f, 0.60f, 0.58f, 1.0f);
    if (mapId == MapId::Bind) plinthCol = glm::vec4(0.76f, 0.62f, 0.44f, 1.0f);
    else if (mapId == MapId::Haven) plinthCol = glm::vec4(0.58f, 0.18f, 0.16f, 1.0f);

    // Base plinth, textured column shaft, and upper capital
    addCube(trimVerts, trimIdx, center + glm::vec3(0.0f, 0.20f, 0.0f), glm::vec3(1.16f, 0.40f, 1.16f), plinthCol, false);
    addCube(wallVerts, wallIdx, center + glm::vec3(0.0f, wh * 0.5f, 0.0f), glm::vec3(0.96f, wh - 0.50f, 0.96f), glm::vec4(1.0f), false);
    addCube(trimVerts, trimIdx, center + glm::vec3(0.0f, wh - 0.18f, 0.0f), glm::vec3(1.20f, 0.36f, 1.20f), plinthCol, true);
}

void MapRenderer::addDesertPalm(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                                const glm::vec3& pos, int gx, int gz)
{
    // Curved segmented desert date-palm trunk + coconuts + 8 radiating arched frond blades
    float leanDir = static_cast<float>((gx * 7 + gz * 13) % 8) * (static_cast<float>(M_PI) * 0.25f);
    glm::vec2 leanVec(std::cos(leanDir), std::sin(leanDir));

    glm::vec3 curBase = pos;
    const int segs = 5;
    float segH = 0.78f;
    for (int i = 0; i < segs; ++i)
    {
        float r0 = 0.24f - i * 0.022f;
        float r1 = 0.22f - i * 0.022f;
        glm::vec4 bark = (i % 2 == 0) ? glm::vec4(0.52f, 0.39f, 0.25f, 1.0f) : glm::vec4(0.44f, 0.33f, 0.21f, 1.0f);
        addCylinder(vertices, indices, curBase, r0, r1, segH + 0.05f, 8, bark);
        float curve = (i + 1) * 0.045f;
        curBase += glm::vec3(leanVec.x * curve, segH, leanVec.y * curve);
    }

    // Coconut / date crown cluster
    glm::vec4 dateCol(0.36f, 0.24f, 0.12f, 1.0f);
    addCube(vertices, indices, curBase + glm::vec3(0.0f, -0.05f, 0.0f), glm::vec3(0.48f, 0.28f, 0.48f), dateCol, true);

    // 8 radiating arched green fronds
    for (int f = 0; f < 8; ++f)
    {
        float yaw = f * (static_cast<float>(M_PI) * 0.25f) + 0.2f;
        glm::vec4 frondCol = (f % 2 == 0) ? glm::vec4(0.20f, 0.62f, 0.18f, 1.0f) : glm::vec4(0.28f, 0.70f, 0.22f, 1.0f);
        // Inner rising rib
        addRotatedBox(vertices, indices, curBase + glm::vec3(0.0f, 0.08f, 0.0f),
                      glm::vec3(0.38f, 0.08f, 1.05f), yaw, -0.22f, frondCol);
        // Outer drooping tip
        glm::vec3 midTip = curBase + glm::vec3(std::sin(yaw) * 0.98f, 0.28f, std::cos(yaw) * 0.98f);
        addRotatedBox(vertices, indices, midTip,
                      glm::vec3(0.30f, 0.06f, 0.95f), yaw, 0.38f, frondCol * glm::vec4(0.92f, 0.95f, 0.90f, 1.0f));
    }
}

void MapRenderer::addThemedTree(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                                const glm::vec3& pos, MapId mapId, int gx, int gz)
{
    if (mapId == MapId::Haven)
    {
        // Himalayan Sakura Cherry-Blossom & Temple Bonsai Tree!
        glm::vec4 darkBark(0.28f, 0.18f, 0.14f, 1.0f);
        glm::vec4 blossom1(0.94f, 0.58f, 0.68f, 1.0f);
        glm::vec4 blossom2(0.98f, 0.72f, 0.80f, 1.0f);
        glm::vec4 blossom3(0.88f, 0.46f, 0.58f, 1.0f);

        addCylinder(vertices, indices, pos, 0.28f, 0.20f, 2.05f, 8, darkBark);
        // Angled gnarled boughs
        addRotatedBox(vertices, indices, pos + glm::vec3(0.0f, 1.75f, 0.0f), glm::vec3(0.14f, 0.14f, 0.95f), 0.6f, -0.55f, darkBark);
        addRotatedBox(vertices, indices, pos + glm::vec3(0.0f, 1.80f, 0.0f), glm::vec3(0.14f, 0.14f, 0.90f), 2.7f, -0.50f, darkBark);
        addRotatedBox(vertices, indices, pos + glm::vec3(0.0f, 1.85f, 0.0f), glm::vec3(0.12f, 0.12f, 0.85f), 4.6f, -0.58f, darkBark);

        // Layered cloud-like blossom pads
        addCube(vertices, indices, pos + glm::vec3( 0.0f, 2.65f,  0.0f), glm::vec3(2.05f, 0.78f, 2.05f), blossom1, true);
        addCube(vertices, indices, pos + glm::vec3( 0.55f, 2.35f,  0.45f), glm::vec3(1.35f, 0.62f, 1.35f), blossom3, true);
        addCube(vertices, indices, pos + glm::vec3(-0.55f, 2.40f, -0.40f), glm::vec3(1.40f, 0.62f, 1.40f), blossom2, true);
        addCube(vertices, indices, pos + glm::vec3( 0.0f, 3.35f,  0.0f), glm::vec3(1.55f, 0.72f, 1.55f), blossom2, true);
        addCube(vertices, indices, pos + glm::vec3( 0.15f, 3.95f, -0.10f), glm::vec3(0.95f, 0.58f, 0.95f), blossom1, true);

        // Fallen sakura petals ring around trunk base
        addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.015f, 0.0f), 0.85f, 0.85f, 0.02f, 8, glm::vec4(0.95f, 0.68f, 0.76f, 1.0f));
    }
    else if (mapId == MapId::Ascent)
    {
        // Tall tapered Italian Mediterranean Cypress Spire (or grand olive canopy in Tree Atrium)
        bool isAtriumCenterpiece = (gx >= 30 && gx <= 38 && gz >= 16 && gz <= 24);
        glm::vec4 trunkCol(0.34f, 0.25f, 0.17f, 1.0f);

        if (isAtriumCenterpiece)
        {
            // Grand Venetian Olive/Oak Atrium Tree
            addCylinder(vertices, indices, pos, 0.34f, 0.24f, 2.3f, 10, trunkCol);
            glm::vec4 olive1(0.24f, 0.48f, 0.26f, 1.0f);
            glm::vec4 olive2(0.32f, 0.56f, 0.32f, 1.0f);
            addCube(vertices, indices, pos + glm::vec3(0.0f, 2.85f, 0.0f), glm::vec3(2.35f, 1.05f, 2.35f), olive1, true);
            addCube(vertices, indices, pos + glm::vec3(0.0f, 3.75f, 0.0f), glm::vec3(1.75f, 0.90f, 1.75f), olive2, true);
            addCube(vertices, indices, pos + glm::vec3(0.0f, 4.45f, 0.0f), glm::vec3(1.05f, 0.65f, 1.05f), olive1, true);
        }
        else
        {
            // Classic slender Tuscan/Venetian columnar cypress spire (5.4m tall!)
            addCylinder(vertices, indices, pos, 0.20f, 0.16f, 1.15f, 8, trunkCol);
            const float radii[5]   = {0.68f, 0.62f, 0.50f, 0.36f, 0.20f};
            const float heights[5] = {0.95f, 0.95f, 0.90f, 0.85f, 0.75f};
            float curY = 1.05f;
            for (int t = 0; t < 5; ++t)
            {
                glm::vec4 cyp = (t % 2 == 0) ? glm::vec4(0.10f, 0.34f, 0.18f, 1.0f) : glm::vec4(0.14f, 0.40f, 0.22f, 1.0f);
                float nextR = (t < 4) ? radii[t + 1] * 0.92f : 0.04f;
                addCylinder(vertices, indices, pos + glm::vec3(0.0f, curY, 0.0f), radii[t], nextR, heights[t], 8, cyp);
                curY += heights[t] * 0.88f;
            }
        }
    }
    else
    {
        addDesertPalm(vertices, indices, pos, gx, gz);
    }
}

void MapRenderer::addThemedLamp(std::vector<Vertex>& propVerts, std::vector<unsigned int>& propIdx,
                                std::vector<Vertex>& glowVerts, std::vector<unsigned int>& glowIdx,
                                const glm::vec3& pos, MapId mapId)
{
    if (mapId == MapId::Bind)
    {
        // Ornate Brass Moroccan Street Lantern
        glm::vec4 sandstoneBase(0.76f, 0.62f, 0.42f, 1.0f);
        glm::vec4 agedBronze(0.32f, 0.24f, 0.14f, 1.0f);
        glm::vec4 warmAmber(1.0f, 0.82f, 0.42f, 1.0f);

        addCylinder(propVerts, propIdx, pos, 0.28f, 0.22f, 0.45f, 8, sandstoneBase);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 0.45f, 0.0f), 0.09f, 0.07f, 2.95f, 8, agedBronze);
        addCube(propVerts, propIdx, pos + glm::vec3(0.0f, 3.45f, 0.0f), glm::vec3(0.46f, 0.10f, 0.46f), agedBronze, true);
        addCylinder(glowVerts, glowIdx, pos + glm::vec3(0.0f, 3.50f, 0.0f), 0.18f, 0.22f, 0.36f, 6, warmAmber);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 3.86f, 0.0f), 0.28f, 0.03f, 0.26f, 6, agedBronze);

        tryAddPointLight(pos + glm::vec3(0.0f, 3.65f, 0.0f), glm::vec3(0.95f, 0.68f, 0.32f), 12.0f, 4.0f);
    }
    else if (mapId == MapId::Haven)
    {
        // Traditional Carved Stone Toro Pagoda Lantern
        glm::vec4 stoneCol(0.46f, 0.48f, 0.52f, 1.0f);
        glm::vec4 darkRoof(0.24f, 0.26f, 0.30f, 1.0f);
        glm::vec4 paperGlow(1.0f, 0.86f, 0.52f, 1.0f);

        addCube(propVerts, propIdx, pos + glm::vec3(0.0f, 0.16f, 0.0f), glm::vec3(0.68f, 0.32f, 0.68f), stoneCol, false);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 0.32f, 0.0f), 0.16f, 0.14f, 1.55f, 8, stoneCol);
        addCube(propVerts, propIdx, pos + glm::vec3(0.0f, 1.95f, 0.0f), glm::vec3(0.58f, 0.16f, 0.58f), stoneCol, true);
        // Glowing shoji lantern box
        addCube(glowVerts, glowIdx, pos + glm::vec3(0.0f, 2.22f, 0.0f), glm::vec3(0.38f, 0.38f, 0.38f), paperGlow, false);
        // Swept pagoda cap stone + finial
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 2.41f, 0.0f), 0.56f, 0.12f, 0.30f, 4, darkRoof);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 2.71f, 0.0f), 0.08f, 0.02f, 0.20f, 6, stoneCol);

        tryAddPointLight(pos + glm::vec3(0.0f, 2.30f, 0.0f), glm::vec3(0.95f, 0.72f, 0.40f), 11.5f, 4.0f);
    }
    else
    {
        // Venetian Wrought-Iron Twin-Globe Piazza Lamp Post
        glm::vec4 ironCol(0.15f, 0.20f, 0.19f, 1.0f);
        glm::vec4 globeGlow(1.0f, 0.94f, 0.74f, 1.0f);

        addCylinder(propVerts, propIdx, pos, 0.24f, 0.16f, 0.50f, 8, ironCol);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 0.50f, 0.0f), 0.08f, 0.06f, 3.05f, 8, ironCol);
        // Horizontal wrought-iron cross-arm + twin glowing globes
        addCube(propVerts, propIdx, pos + glm::vec3(0.0f, 3.45f, 0.0f), glm::vec3(0.88f, 0.08f, 0.08f), ironCol, true);
        addCube(glowVerts, glowIdx, pos + glm::vec3(-0.38f, 3.64f, 0.0f), glm::vec3(0.24f, 0.28f, 0.24f), globeGlow, true);
        addCube(glowVerts, glowIdx, pos + glm::vec3( 0.38f, 3.64f, 0.0f), glm::vec3(0.24f, 0.28f, 0.24f), globeGlow, true);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 3.55f, 0.0f), 0.06f, 0.01f, 0.35f, 6, ironCol);

        tryAddPointLight(pos + glm::vec3(0.0f, 3.65f, 0.0f), glm::vec3(0.92f, 0.84f, 0.62f), 12.5f, 4.0f);
    }
}

void MapRenderer::addThemedFountain(std::vector<Vertex>& propVerts, std::vector<unsigned int>& propIdx,
                                    std::vector<Vertex>& glowVerts, std::vector<unsigned int>& glowIdx,
                                    const glm::vec3& pos, MapId mapId)
{
    if (mapId == MapId::Bind)
    {
        // Octagonal Moroccan Zellige Tiled Oasis Fountain
        glm::vec4 sandRim(0.80f, 0.66f, 0.46f, 1.0f);
        glm::vec4 tealTile(0.12f, 0.56f, 0.55f, 1.0f);
        glm::vec4 oasisWater(0.14f, 0.86f, 0.88f, 1.0f);

        addCylinder(propVerts, propIdx, pos, 0.84f, 0.86f, 0.68f, 8, sandRim);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 0.48f, 0.0f), 0.88f, 0.88f, 0.14f, 8, tealTile);
        addCylinder(glowVerts, glowIdx, pos + glm::vec3(0.0f, 0.58f, 0.0f), 0.72f, 0.72f, 0.12f, 8, oasisWater);
        // Tiered center water column
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 0.65f, 0.0f), 0.22f, 0.16f, 0.55f, 8, sandRim);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 1.12f, 0.0f), 0.44f, 0.36f, 0.14f, 8, tealTile);
        addCylinder(glowVerts, glowIdx, pos + glm::vec3(0.0f, 1.24f, 0.0f), 0.16f, 0.06f, 0.20f, 8, oasisWater);

        tryAddPointLight(pos + glm::vec3(0.0f, 1.35f, 0.0f), glm::vec3(0.15f, 0.75f, 0.80f), 9.0f, 3.0f);
    }
    else if (mapId == MapId::Haven)
    {
        // Highland Monastery Bronze Incense Brazier & Stepped Granite Shrine Pedestal
        glm::vec4 granite(0.44f, 0.46f, 0.50f, 1.0f);
        glm::vec4 bronze(0.28f, 0.22f, 0.16f, 1.0f);
        glm::vec4 crimsonTrim(0.68f, 0.18f, 0.16f, 1.0f);
        glm::vec4 emberGlow(1.0f, 0.58f, 0.18f, 1.0f);

        addCube(propVerts, propIdx, pos + glm::vec3(0.0f, 0.18f, 0.0f), glm::vec3(1.56f, 0.36f, 1.56f), granite, false);
        addCube(propVerts, propIdx, pos + glm::vec3(0.0f, 0.46f, 0.0f), glm::vec3(1.16f, 0.22f, 1.16f), crimsonTrim, true);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 0.57f, 0.0f), 0.42f, 0.56f, 0.58f, 8, bronze);
        addCylinder(glowVerts, glowIdx, pos + glm::vec3(0.0f, 1.06f, 0.0f), 0.44f, 0.44f, 0.12f, 8, emberGlow);

        tryAddPointLight(pos + glm::vec3(0.0f, 1.35f, 0.0f), glm::vec3(0.95f, 0.55f, 0.22f), 9.5f, 3.0f);
    }
    else
    {
        // Venetian Istrian-Stone Courtyard Wellhead (Vera da Pozzo) with Wrought-Iron Arch
        glm::vec4 istrianStone(0.86f, 0.83f, 0.77f, 1.0f);
        glm::vec4 iron(0.16f, 0.19f, 0.20f, 1.0f);
        glm::vec4 wellWater(0.16f, 0.62f, 0.85f, 1.0f);

        addCube(propVerts, propIdx, pos + glm::vec3(0.0f, 0.12f, 0.0f), glm::vec3(1.62f, 0.24f, 1.62f), istrianStone, false);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 0.24f, 0.0f), 0.68f, 0.66f, 0.88f, 8, istrianStone);
        addCylinder(propVerts, propIdx, pos + glm::vec3(0.0f, 1.04f, 0.0f), 0.74f, 0.74f, 0.14f, 8, istrianStone * glm::vec4(0.94f, 0.94f, 0.94f, 1.0f));
        addCylinder(glowVerts, glowIdx, pos + glm::vec3(0.0f, 0.88f, 0.0f), 0.52f, 0.52f, 0.30f, 8, wellWater);
        // Wrought-iron pulley arch above well
        addCube(propVerts, propIdx, pos + glm::vec3(-0.62f, 1.85f, 0.0f), glm::vec3(0.07f, 1.45f, 0.07f), iron, false);
        addCube(propVerts, propIdx, pos + glm::vec3( 0.62f, 1.85f, 0.0f), glm::vec3(0.07f, 1.45f, 0.07f), iron, false);
        addCube(propVerts, propIdx, pos + glm::vec3( 0.0f,  2.55f, 0.0f), glm::vec3(1.34f, 0.08f, 0.08f), iron, true);
    }
}

void MapRenderer::addThemedBarrel(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                                  const glm::vec3& pos, MapId mapId)
{
    if (mapId == MapId::Bind)
    {
        // Moroccan Terracotta Clay Amphorae & Spice Jar Cluster on Wooden Pallet
        glm::vec4 pallet(0.52f, 0.38f, 0.22f, 1.0f);
        glm::vec4 terracotta(0.74f, 0.38f, 0.24f, 1.0f);
        glm::vec4 tealGlaze(0.14f, 0.54f, 0.52f, 1.0f);

        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.05f, 0.0f), glm::vec3(0.76f, 0.10f, 0.76f), pallet, false);
        // Tall belly amphora
        addCylinder(vertices, indices, pos + glm::vec3(-0.10f, 0.10f, -0.06f), 0.20f, 0.30f, 0.55f, 10, terracotta);
        addCylinder(vertices, indices, pos + glm::vec3(-0.10f, 0.65f, -0.06f), 0.30f, 0.14f, 0.38f, 10, terracotta);
        addCylinder(vertices, indices, pos + glm::vec3(-0.10f, 1.03f, -0.06f), 0.16f, 0.18f, 0.12f, 10, tealGlaze);
        // Companion glazed pot
        addCylinder(vertices, indices, pos + glm::vec3(0.20f, 0.10f, 0.18f), 0.16f, 0.20f, 0.58f, 8, tealGlaze);
    }
    else if (mapId == MapId::Haven)
    {
        // Lacquered Cedar Monastery Supply Cask with Brass Hoops
        glm::vec4 cedar(0.44f, 0.20f, 0.14f, 1.0f);
        glm::vec4 brass(0.72f, 0.58f, 0.26f, 1.0f);
        addCylinder(vertices, indices, pos, 0.32f, 0.35f, 0.58f, 10, cedar);
        addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.58f, 0.0f), 0.35f, 0.32f, 0.57f, 10, cedar);
        addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.22f, 0.0f), 0.355f, 0.355f, 0.07f, 10, brass);
        addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.88f, 0.0f), 0.355f, 0.355f, 0.07f, 10, brass);
    }
    else
    {
        // Venetian Oak Wine / Olive-Oil Cask with Wrought-Iron Hoops
        glm::vec4 oak(0.46f, 0.31f, 0.18f, 1.0f);
        glm::vec4 hoop(0.20f, 0.22f, 0.25f, 1.0f);
        addCylinder(vertices, indices, pos, 0.31f, 0.35f, 0.58f, 10, oak);
        addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.58f, 0.0f), 0.35f, 0.31f, 0.57f, 10, oak);
        addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.20f, 0.0f), 0.355f, 0.355f, 0.06f, 10, hoop);
        addCylinder(vertices, indices, pos + glm::vec3(0.0f, 0.90f, 0.0f), 0.355f, 0.355f, 0.06f, 10, hoop);
    }
}

void MapRenderer::addThemedPlanter(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                                   const glm::vec3& pos, MapId mapId)
{
    if (mapId == MapId::Bind)
    {
        // Sandstone & Turquoise Planter with Spiky Desert Agave Blades
        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.32f, 0.0f), glm::vec3(1.14f, 0.64f, 1.14f), glm::vec4(0.78f, 0.64f, 0.44f, 1.0f), false);
        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.58f, 0.0f), glm::vec3(1.18f, 0.12f, 1.18f), glm::vec4(0.14f, 0.56f, 0.54f, 1.0f), true);
        glm::vec4 agave(0.24f, 0.58f, 0.36f, 1.0f);
        for (int b = 0; b < 6; ++b)
        {
            float yaw = b * (static_cast<float>(M_PI) / 3.0f);
            addRotatedBox(vertices, indices, pos + glm::vec3(0.0f, 0.62f, 0.0f), glm::vec3(0.16f, 0.08f, 0.58f), yaw, -0.62f, agave);
        }
    }
    else if (mapId == MapId::Haven)
    {
        // Carved Granite Monastery Planter with Manicured Bonsai Shrub & Pink Blossoms
        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.32f, 0.0f), glm::vec3(1.14f, 0.64f, 1.14f), glm::vec4(0.42f, 0.45f, 0.49f, 1.0f), false);
        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.80f, 0.0f), glm::vec3(0.96f, 0.42f, 0.96f), glm::vec4(0.16f, 0.52f, 0.24f, 1.0f), true);
        addCube(vertices, indices, pos + glm::vec3(-0.22f, 1.05f, 0.15f), glm::vec3(0.36f, 0.18f, 0.36f), glm::vec4(0.96f, 0.62f, 0.72f, 1.0f), true);
        addCube(vertices, indices, pos + glm::vec3( 0.24f, 1.04f, -0.18f), glm::vec3(0.32f, 0.16f, 0.32f), glm::vec4(0.96f, 0.62f, 0.72f, 1.0f), true);
    }
    else
    {
        // Venetian Istrian-Stone Trough with Blooming Red Geraniums & Lavender
        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.32f, 0.0f), glm::vec3(1.16f, 0.64f, 1.16f), glm::vec4(0.84f, 0.81f, 0.75f, 1.0f), false);
        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.62f, 0.0f), glm::vec3(1.22f, 0.10f, 1.22f), glm::vec4(0.74f, 0.38f, 0.28f, 1.0f), true);
        addCube(vertices, indices, pos + glm::vec3(0.0f, 0.84f, 0.0f), glm::vec3(0.98f, 0.38f, 0.98f), glm::vec4(0.18f, 0.56f, 0.24f, 1.0f), true);
        // Red & violet flower clusters
        addCube(vertices, indices, pos + glm::vec3(-0.26f, 1.06f, -0.20f), glm::vec3(0.28f, 0.16f, 0.28f), glm::vec4(0.92f, 0.22f, 0.22f, 1.0f), true);
        addCube(vertices, indices, pos + glm::vec3( 0.24f, 1.06f,  0.22f), glm::vec3(0.28f, 0.16f, 0.28f), glm::vec4(0.92f, 0.22f, 0.22f, 1.0f), true);
        addCube(vertices, indices, pos + glm::vec3( 0.18f, 1.05f, -0.24f), glm::vec3(0.26f, 0.15f, 0.26f), glm::vec4(0.58f, 0.36f, 0.84f, 1.0f), true);
    }
}

void MapRenderer::addTeleporterArch(std::vector<Vertex>& frameVerts, std::vector<unsigned int>& frameIdx,
                                    std::vector<Vertex>& glowVerts, std::vector<unsigned int>& glowIdx,
                                    const glm::vec3& pos)
{
    glm::vec4 darkFrame(0.16f, 0.19f, 0.23f, 1.0f);
    glm::vec4 cyanGlow(0.05f, 0.95f, 0.92f, 1.0f);

    addCylinder(frameVerts, frameIdx, pos, 0.88f, 0.84f, 0.09f, 12, darkFrame);
    addCylinder(glowVerts, glowIdx, pos + glm::vec3(0.0f, 0.02f, 0.0f), 0.70f, 0.70f, 0.09f, 12, cyanGlow);

    addCube(frameVerts, frameIdx, pos + glm::vec3(-0.78f, 1.50f, 0.0f), glm::vec3(0.20f, 3.0f, 0.26f), darkFrame, false);
    addCube(frameVerts, frameIdx, pos + glm::vec3( 0.78f, 1.50f, 0.0f), glm::vec3(0.20f, 3.0f, 0.26f), darkFrame, false);
    addCube(frameVerts, frameIdx, pos + glm::vec3( 0.0f,  3.05f, 0.0f), glm::vec3(1.90f, 0.24f, 0.34f), darkFrame, true);

    addCube(glowVerts, glowIdx, pos + glm::vec3(-0.66f, 1.50f, 0.0f), glm::vec3(0.07f, 2.8f, 0.14f), cyanGlow, false);
    addCube(glowVerts, glowIdx, pos + glm::vec3( 0.66f, 1.50f, 0.0f), glm::vec3(0.07f, 2.8f, 0.14f), cyanGlow, false);
    addCube(glowVerts, glowIdx, pos + glm::vec3( 0.0f,  2.90f, 0.0f), glm::vec3(1.42f, 0.09f, 0.16f), cyanGlow, true);
}

void MapRenderer::tryAddPointLight(const glm::vec3& pos, const glm::vec3& color, float radius, float minMergeDist)
{
    if (static_cast<int>(mPointLights.size()) >= MAX_POINT_LIGHTS)
        return;

    for (const auto& pl : mPointLights)
    {
        if (glm::length(pl.position - pos) < minMergeDist)
            return;
    }
    mPointLights.push_back({pos, color, radius});
}

void MapRenderer::configureAtmosphere(MapId mapId)
{
    if (mapId == MapId::Bind)
    {
        // Scorching Moroccan Desert Noon
        mAtmosphere.zenithColor  = glm::vec3(0.11f, 0.43f, 0.84f);
        mAtmosphere.horizonColor = glm::vec3(0.92f, 0.78f, 0.56f);
        mAtmosphere.sunDir       = glm::normalize(glm::vec3(0.38f, 0.90f, 0.24f));
        mAtmosphere.sunColor     = glm::vec3(1.05f, 0.93f, 0.76f);
        mAtmosphere.ambientColor = glm::vec3(0.43f, 0.38f, 0.31f);
        mAtmosphere.fogColor     = glm::vec3(0.86f, 0.75f, 0.56f);
        mAtmosphere.fogStart     = 38.0f;
        mAtmosphere.fogSpan      = 68.0f;
    }
    else if (mapId == MapId::Haven)
    {
        // Golden-Hour Highland Monastery Sunset
        mAtmosphere.zenithColor  = glm::vec3(0.14f, 0.24f, 0.56f);
        mAtmosphere.horizonColor = glm::vec3(0.94f, 0.62f, 0.44f);
        mAtmosphere.sunDir       = glm::normalize(glm::vec3(-0.56f, 0.52f, 0.44f));
        mAtmosphere.sunColor     = glm::vec3(1.06f, 0.80f, 0.56f);
        mAtmosphere.ambientColor = glm::vec3(0.35f, 0.37f, 0.48f);
        mAtmosphere.fogColor     = glm::vec3(0.78f, 0.62f, 0.56f);
        mAtmosphere.fogStart     = 36.0f;
        mAtmosphere.fogSpan      = 64.0f;
    }
    else
    {
        // Crisp Mediterranean Floating Piazza Morning
        mAtmosphere.zenithColor  = glm::vec3(0.14f, 0.50f, 0.92f);
        mAtmosphere.horizonColor = glm::vec3(0.78f, 0.89f, 0.97f);
        mAtmosphere.sunDir       = glm::normalize(glm::vec3(0.48f, 0.78f, -0.38f));
        mAtmosphere.sunColor     = glm::vec3(1.02f, 0.98f, 0.92f);
        mAtmosphere.ambientColor = glm::vec3(0.38f, 0.43f, 0.50f);
        mAtmosphere.fogColor     = glm::vec3(0.76f, 0.87f, 0.95f);
        mAtmosphere.fogStart     = 42.0f;
        mAtmosphere.fogSpan      = 70.0f;
    }
}

void MapRenderer::buildSkyDome(MapId mapId)
{
    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;

    int rings = 24;
    int sectors = 36;
    float radius = 140.0f;
    glm::vec3 sunDir = mAtmosphere.sunDir;

    for (int r = 0; r < rings; ++r)
    {
        float phi = (static_cast<float>(r) / (rings - 1)) * (static_cast<float>(M_PI) * 0.52f);
        float y = std::cos(phi);
        float ringRadius = std::sin(phi);

        float t = static_cast<float>(r) / (rings - 1);
        glm::vec4 baseSky = glm::mix(
            glm::vec4(mAtmosphere.zenithColor, 1.0f),
            glm::vec4(mAtmosphere.horizonColor, 1.0f),
            std::pow(t, 1.75f)
        );

        for (int s = 0; s < sectors; ++s)
        {
            float theta = (static_cast<float>(s) / sectors) * (static_cast<float>(M_PI) * 2.0f);
            float x = std::cos(theta) * ringRadius;
            float z = std::sin(theta) * ringRadius;

            glm::vec3 dir = glm::normalize(glm::vec3(x, y, z));
            float sunDot = std::max(0.0f, glm::dot(dir, sunDir));
            float sunHalo = std::pow(sunDot, 18.0f) * 0.52f + std::pow(sunDot, 220.0f) * 0.98f;

            // Soft procedural cloud band in mid-sky on Ascent & Haven
            float cloudBand = 0.0f;
            if (mapId != MapId::Bind && y > 0.14f && y < 0.62f)
            {
                float cWave = std::sin(theta * 5.0f + y * 9.0f) * std::cos(theta * 3.0f - y * 6.0f);
                cloudBand = std::max(0.0f, cWave - 0.35f) * 0.28f;
            }

            glm::vec4 skyColor = baseSky
                               + glm::vec4(mAtmosphere.sunColor, 0.0f) * sunHalo
                               + glm::vec4(0.98f, 0.94f, 0.90f, 0.0f) * cloudBand;
            skyColor = glm::clamp(skyColor, glm::vec4(0.0f), glm::vec4(1.0f));

            verts.push_back({dir * radius, -dir, {static_cast<float>(s) / sectors, t}, skyColor});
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

            idx.push_back(cur);     idx.push_back(next); idx.push_back(curNext);
            idx.push_back(curNext); idx.push_back(next); idx.push_back(nextNext);
        }
    }

    // Distant Horizon Silhouette Ring (Desert Mesas on Bind, Himalayan Peaks on Haven, Floating Islands on Ascent)
    int silSegs = 48;
    float silR = 122.0f;
    unsigned int silBase = static_cast<unsigned int>(verts.size());
    for (int i = 0; i <= silSegs; ++i)
    {
        float ang = (static_cast<float>(i) / silSegs) * 2.0f * static_cast<float>(M_PI);
        float cx = std::cos(ang) * silR;
        float cz = std::sin(ang) * silR;

        float hPeak = 8.0f;
        float hBase = -8.0f;
        glm::vec4 topCol(0.5f), botCol(mAtmosphere.horizonColor, 1.0f);

        if (mapId == MapId::Bind)
        {
            // Flat-topped sandstone desert mesas & sweeping dunes
            float mesa = std::clamp(std::sin(ang * 4.0f + 0.6f) * 1.6f, -0.5f, 0.85f);
            float dune = std::sin(ang * 7.0f) * 3.5f;
            hPeak = 11.0f + mesa * 12.0f + dune;
            topCol = glm::vec4(0.76f, 0.56f, 0.38f, 1.0f);
            botCol = glm::vec4(0.88f, 0.74f, 0.54f, 1.0f);
        }
        else if (mapId == MapId::Haven)
        {
            // Towering jagged snow-kissed Himalayan mountain peaks
            float ridge = std::abs(std::sin(ang * 5.0f + 0.3f)) * 18.0f + std::abs(std::cos(ang * 9.0f)) * 8.0f;
            hPeak = 10.0f + ridge;
            topCol = (hPeak > 26.0f) ? glm::vec4(0.88f, 0.80f, 0.82f, 1.0f) : glm::vec4(0.34f, 0.32f, 0.46f, 1.0f);
            botCol = glm::vec4(0.62f, 0.48f, 0.52f, 1.0f);
        }
        else
        {
            // Floating Venetian crag islands drifting in Mediterranean sky mist
            float islandMask = std::sin(ang * 6.0f + 0.4f);
            if (islandMask > 0.25f)
            {
                hPeak = 12.0f + (islandMask - 0.25f) * 18.0f;
                hBase = 2.0f - (islandMask - 0.25f) * 10.0f;
                topCol = glm::vec4(0.54f, 0.66f, 0.58f, 1.0f);
                botCol = glm::vec4(0.68f, 0.78f, 0.88f, 1.0f);
            }
            else
            {
                hPeak = -6.0f;
                hBase = -8.0f;
                topCol = botCol = glm::vec4(mAtmosphere.horizonColor, 1.0f);
            }
        }

        verts.push_back({{cx, hPeak, cz}, {-std::cos(ang), 0.0f, -std::sin(ang)}, {0.0f, 1.0f}, topCol});
        verts.push_back({{cx, hBase, cz}, {-std::cos(ang), 0.0f, -std::sin(ang)}, {0.0f, 0.0f}, botCol});
    }

    for (int i = 0; i < silSegs; ++i)
    {
        unsigned int t1 = silBase + i * 2;
        unsigned int b1 = silBase + i * 2 + 1;
        unsigned int t2 = silBase + (i + 1) * 2;
        unsigned int b2 = silBase + (i + 1) * 2 + 1;
        idx.push_back(t1); idx.push_back(b1); idx.push_back(t2);
        idx.push_back(t2); idx.push_back(b1); idx.push_back(b2);
    }

    mSkyDomeMesh.setup(verts, idx, false);
}

namespace
{

float computeCornerAO(const Map& map, int cx, int cz)
{
    int occluders = 0;
    if (map.isSolid(cx - 1, cz - 1)) occluders++;
    if (map.isSolid(cx,     cz - 1)) occluders++;
    if (map.isSolid(cx - 1, cz    )) occluders++;
    if (map.isSolid(cx,     cz    )) occluders++;
    return 1.0f - static_cast<float>(occluders) * 0.11f;
}

} // namespace

void MapRenderer::build(const Map& map)
{
    MapId mapId = map.getMapId();
    configureAtmosphere(mapId);
    buildSkyDome(mapId);
    mPointLights.clear();

    std::array<std::vector<Vertex>, 3> floorVerts;
    std::array<std::vector<unsigned int>, 3> floorIdx;

    std::array<std::vector<Vertex>, 2> wallVerts;
    std::array<std::vector<unsigned int>, 2> wallIdx;

    std::vector<Vertex> ceilingVerts, canopyVerts;
    std::vector<unsigned int> ceilingIdx, canopyIdx;

    std::vector<Vertex> radVerts, metalVerts, woodCrateVerts;
    std::vector<unsigned int> radIdx, metalIdx, woodCrateIdx;

    std::vector<Vertex> propsVerts, lampLightVerts, tpGlowVerts;
    std::vector<unsigned int> propsIdx, lampLightIdx, tpGlowIdx;

    std::vector<Vertex> siteAVerts, siteBVerts, siteCVerts;
    std::vector<unsigned int> siteAIdx, siteBIdx, siteCIdx;

    if (mapId == MapId::Bind)
    {
        mFloorTextures = {GameTexture::BindFloorSand, GameTexture::BindFloorMosaic, GameTexture::BindFloorMetal};
        mWallTextures  = {GameTexture::BindWallSandstone, GameTexture::BindWallAdobe};
    }
    else if (mapId == MapId::Haven)
    {
        mFloorTextures = {GameTexture::HavenFloorSlate, GameTexture::HavenFloorGrass, GameTexture::HavenFloorWood};
        mWallTextures  = {GameTexture::HavenWallMonastery, GameTexture::HavenWallStone};
    }
    else
    {
        mFloorTextures = {GameTexture::AscentFloorCobble, GameTexture::AscentFloorTravertine, GameTexture::AscentFloorMarble};
        mWallTextures  = {GameTexture::AscentWallBrick, GameTexture::AscentWallStucco};
    }

    float ts = Map::TILE_SIZE;
    float wh = Map::WALL_HEIGHT;
    float ph = Map::PLATFORM_HEIGHT;
    float bh = Map::BOX_HEIGHT;
    float hwh = Map::HALF_WALL_HEIGHT;
    float sh = Map::STEP_HEIGHT;

    glm::vec4 corniceColor(0.68f, 0.56f, 0.38f, 1.0f);
    if (mapId == MapId::Haven) corniceColor = glm::vec4(0.24f, 0.22f, 0.26f, 1.0f);
    else if (mapId == MapId::Ascent) corniceColor = glm::vec4(0.84f, 0.80f, 0.74f, 1.0f);

    for (int z = 0; z < Map::HEIGHT; ++z)
    {
        for (int x = 0; x < Map::WIDTH; ++x)
        {
            float wx = x * ts;
            float wz = z * ts;
            glm::vec3 tileCenter(wx + ts * 0.5f, 0.0f, wz + ts * 0.5f);

            TileType t = map.getTile(x, z);
            int fZone = std::clamp(static_cast<int>(map.getFloorZone(x, z)), 0, 2);
            int wStyle = std::clamp(static_cast<int>(map.getWallStyle(x, z)), 0, 1);
            CeilingType ceil = map.getCeiling(x, z);

            // Ground floor quad (skip under full-height solid Walls and 2m Platforms)
            if (t != TileType::Wall && t != TileType::Platform)
            {
                float shade = (ceil == CeilingType::IndoorVault || ceil == CeilingType::PagodaRoof) ? 0.90f : 1.0f;
                float ao00 = computeCornerAO(map, x,     z)     * shade;
                float ao10 = computeCornerAO(map, x + 1, z)     * shade;
                float ao01 = computeCornerAO(map, x,     z + 1) * shade;
                float ao11 = computeCornerAO(map, x + 1, z + 1) * shade;

                addQuadAO(floorVerts[fZone], floorIdx[fZone],
                          {wx, 0.0f, wz + ts},
                          {wx + ts, 0.0f, wz + ts},
                          {wx + ts, 0.0f, wz},
                          {wx, 0.0f, wz},
                          {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f,
                          ao01, ao11, ao10, ao00);
            }

            // Overhead Ceilings, Striped Market Canopies & Pagoda Roof Eaves
            if (ceil == CeilingType::IndoorVault || ceil == CeilingType::PagodaRoof)
            {
                addQuad(ceilingVerts, ceilingIdx,
                        {wx, wh, wz}, {wx + ts, wh, wz},
                        {wx + ts, wh, wz + ts}, {wx, wh, wz + ts},
                        {0.0f, -1.0f, 0.0f}, 1.0f, 1.0f);

                // Recessed warm interior ceiling fixture every 5x5 grid center inside rooms
                if ((x % 5 == 2) && (z % 5 == 2) && t != TileType::Wall)
                {
                    glm::vec4 ceilBulb = (mapId == MapId::Bind)
                        ? glm::vec4(0.55f, 0.95f, 0.96f, 1.0f)
                        : glm::vec4(1.0f, 0.90f, 0.68f, 1.0f);
                    addCube(lampLightVerts, lampLightIdx,
                            glm::vec3(wx + ts * 0.5f, wh - 0.05f, wz + ts * 0.5f),
                            glm::vec3(0.55f, 0.08f, 0.55f), ceilBulb, true);

                    glm::vec3 lightTint = (mapId == MapId::Bind)
                        ? glm::vec3(0.35f, 0.72f, 0.78f)
                        : glm::vec3(0.82f, 0.68f, 0.44f);
                    tryAddPointLight(glm::vec3(wx + ts * 0.5f, wh - 0.35f, wz + ts * 0.5f), lightTint, 11.0f, 5.5f);
                }

                // Exterior upturned Pagoda Roof eaves along boundary of PagodaRoof zones!
                if (ceil == CeilingType::PagodaRoof)
                {
                    glm::vec4 slateRoof(0.20f, 0.22f, 0.27f, 1.0f);
                    glm::vec4 crimsonBeam(0.66f, 0.16f, 0.15f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, wh + 0.32f, wz + ts * 0.5f),
                            glm::vec3(ts + 0.04f, 0.52f, ts + 0.04f), slateRoof, false);

                    if (map.getCeiling(x, z - 1) != CeilingType::PagodaRoof)
                        addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, wh + 0.14f, wz - 0.32f), glm::vec3(ts + 0.55f, 0.20f, 0.68f), crimsonBeam, true);
                    if (map.getCeiling(x, z + 1) != CeilingType::PagodaRoof)
                        addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, wh + 0.14f, wz + ts + 0.32f), glm::vec3(ts + 0.55f, 0.20f, 0.68f), crimsonBeam, true);
                    if (map.getCeiling(x - 1, z) != CeilingType::PagodaRoof)
                        addCube(propsVerts, propsIdx, glm::vec3(wx - 0.32f, wh + 0.14f, wz + ts * 0.5f), glm::vec3(0.68f, 0.20f, ts + 0.55f), crimsonBeam, true);
                    if (map.getCeiling(x + 1, z) != CeilingType::PagodaRoof)
                        addCube(propsVerts, propsIdx, glm::vec3(wx + ts + 0.32f, wh + 0.14f, wz + ts * 0.5f), glm::vec3(0.68f, 0.20f, ts + 0.55f), crimsonBeam, true);
                }
            }
            else if (ceil == CeilingType::MarketCanopy && t != TileType::Wall)
            {
                float cy = 3.55f;
                // Underside & topside of striped market cloth awning + cedar rafters
                addQuad(canopyVerts, canopyIdx,
                        {wx, cy, wz}, {wx + ts, cy, wz},
                        {wx + ts, cy, wz + ts}, {wx, cy, wz + ts},
                        {0.0f, -1.0f, 0.0f}, 1.0f, 1.0f);
                addQuad(canopyVerts, canopyIdx,
                        {wx, cy + 0.06f, wz + ts}, {wx + ts, cy + 0.06f, wz + ts},
                        {wx + ts, cy + 0.06f, wz}, {wx, cy + 0.06f, wz},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);
                addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, cy - 0.06f, wz + 0.08f),
                        glm::vec3(ts, 0.10f, 0.12f), glm::vec4(0.38f, 0.24f, 0.14f, 1.0f), true);
            }

            // Tile-specific 3D Architecture & Props
            if (t == TileType::Wall)
            {
                addQuad(wallVerts[wStyle], wallIdx[wStyle],
                        {wx, wh, wz + ts}, {wx + ts, wh, wz + ts},
                        {wx + ts, wh, wz}, {wx, wh, wz},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);

                constexpr float baseAO = 0.72f;
                auto isFullWall = [&](int nx, int nz) {
                    return map.getTile(nx, nz) == TileType::Wall;
                };

                if (!isFullWall(x, z - 1))
                {
                    addQuadAO(wallVerts[wStyle], wallIdx[wStyle],
                              {wx + ts, 0.0f, wz}, {wx, 0.0f, wz},
                              {wx, wh, wz}, {wx + ts, wh, wz},
                              {0.0f, 0.0f, -1.0f}, 1.0f, 2.0f, baseAO, baseAO, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, wh + 0.09f, wz - 0.04f),
                            glm::vec3(ts + 0.08f, 0.18f, 0.18f), corniceColor, true);
                }
                if (!isFullWall(x, z + 1))
                {
                    addQuadAO(wallVerts[wStyle], wallIdx[wStyle],
                              {wx, 0.0f, wz + ts}, {wx + ts, 0.0f, wz + ts},
                              {wx + ts, wh, wz + ts}, {wx, wh, wz + ts},
                              {0.0f, 0.0f, 1.0f}, 1.0f, 2.0f, baseAO, baseAO, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, wh + 0.09f, wz + ts + 0.04f),
                            glm::vec3(ts + 0.08f, 0.18f, 0.18f), corniceColor, true);
                }
                if (!isFullWall(x - 1, z))
                {
                    addQuadAO(wallVerts[wStyle], wallIdx[wStyle],
                              {wx, 0.0f, wz}, {wx, 0.0f, wz + ts},
                              {wx, wh, wz + ts}, {wx, wh, wz},
                              {-1.0f, 0.0f, 0.0f}, 1.0f, 2.0f, baseAO, baseAO, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx - 0.04f, wh + 0.09f, wz + ts * 0.5f),
                            glm::vec3(0.18f, 0.18f, ts + 0.08f), corniceColor, true);
                }
                if (!isFullWall(x + 1, z))
                {
                    addQuadAO(wallVerts[wStyle], wallIdx[wStyle],
                              {wx + ts, 0.0f, wz + ts}, {wx + ts, 0.0f, wz},
                              {wx + ts, wh, wz}, {wx + ts, wh, wz + ts},
                              {1.0f, 0.0f, 0.0f}, 1.0f, 2.0f, baseAO, baseAO, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + ts + 0.04f, wh + 0.09f, wz + ts * 0.5f),
                            glm::vec3(0.18f, 0.18f, ts + 0.08f), corniceColor, true);
                }
            }
            else if (t == TileType::Platform)
            {
                // 2.0m walkable high-ground terrace / catwalk / tower deck
                addQuad(floorVerts[1], floorIdx[1],
                        {wx, ph, wz + ts}, {wx + ts, ph, wz + ts},
                        {wx + ts, ph, wz}, {wx, ph, wz},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);

                auto isHighDeck = [&](int nx, int nz) {
                    TileType nt = map.getTile(nx, nz);
                    return nt == TileType::Wall || nt == TileType::Platform;
                };
                if (!isHighDeck(x, z - 1))
                {
                    addQuad(wallVerts[1], wallIdx[1],
                            {wx + ts, 0.0f, wz}, {wx, 0.0f, wz},
                            {wx, ph, wz}, {wx + ts, ph, wz},
                            {0.0f, 0.0f, -1.0f}, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, ph + 0.06f, wz + 0.06f),
                            glm::vec3(ts, 0.12f, 0.14f), corniceColor, true);
                }
                if (!isHighDeck(x, z + 1))
                {
                    addQuad(wallVerts[1], wallIdx[1],
                            {wx, 0.0f, wz + ts}, {wx + ts, 0.0f, wz + ts},
                            {wx + ts, ph, wz + ts}, {wx, ph, wz + ts},
                            {0.0f, 0.0f, 1.0f}, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + ts * 0.5f, ph + 0.06f, wz + ts - 0.06f),
                            glm::vec3(ts, 0.12f, 0.14f), corniceColor, true);
                }
                if (!isHighDeck(x - 1, z))
                {
                    addQuad(wallVerts[1], wallIdx[1],
                            {wx, 0.0f, wz}, {wx, 0.0f, wz + ts},
                            {wx, ph, wz + ts}, {wx, ph, wz},
                            {-1.0f, 0.0f, 0.0f}, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + 0.06f, ph + 0.06f, wz + ts * 0.5f),
                            glm::vec3(0.14f, 0.12f, ts), corniceColor, true);
                }
                if (!isHighDeck(x + 1, z))
                {
                    addQuad(wallVerts[1], wallIdx[1],
                            {wx + ts, 0.0f, wz + ts}, {wx + ts, 0.0f, wz},
                            {wx + ts, ph, wz}, {wx + ts, ph, wz + ts},
                            {1.0f, 0.0f, 0.0f}, 1.0f, 1.0f);
                    addCube(propsVerts, propsIdx, glm::vec3(wx + ts - 0.06f, ph + 0.06f, wz + ts * 0.5f),
                            glm::vec3(0.14f, 0.12f, ts), corniceColor, true);
                }
            }
            else if (Map::isRamp(t))
            {
                addRampGeometry(floorVerts[1], floorIdx[1], wallVerts[1], wallIdx[1], wx, wz, ts, ph, t);
            }
            else if (t == TileType::HalfWall)
            {
                // 1.22m crouch-cover parapet wall + stone coping slab
                addCube(wallVerts[1], wallIdx[1],
                        glm::vec3(wx + ts * 0.5f, (hwh - 0.10f) * 0.5f, wz + ts * 0.5f),
                        glm::vec3(ts, hwh - 0.10f, ts), glm::vec4(1.0f), false);
                addCube(propsVerts, propsIdx,
                        glm::vec3(wx + ts * 0.5f, hwh - 0.05f, wz + ts * 0.5f),
                        glm::vec3(ts + 0.08f, 0.11f, ts + 0.08f), corniceColor, true);
            }
            else if (t == TileType::Archway)
            {
                addArchwayGeometry(wallVerts[wStyle], wallIdx[wStyle], propsVerts, propsIdx,
                                   map, x, z, wx, wz, ts, wh);
            }
            else if (t == TileType::Pillar)
            {
                addPillarGeometry(wallVerts[wStyle], wallIdx[wStyle], propsVerts, propsIdx,
                                  tileCenter, wh, mapId);
            }
            else if (t == TileType::RadianiteBox)
            {
                addCube(radVerts, radIdx, glm::vec3(wx + ts * 0.5f, bh * 0.5f, wz + ts * 0.5f), glm::vec3(ts * 0.96f, bh, ts * 0.96f));
                tryAddPointLight(tileCenter + glm::vec3(0.0f, 1.6f, 0.0f), glm::vec3(0.06f, 0.68f, 0.65f), 9.5f, 5.0f);
            }
            else if (t == TileType::MetalBox)
            {
                addCube(metalVerts, metalIdx, glm::vec3(wx + ts * 0.5f, bh * 0.5f, wz + ts * 0.5f), glm::vec3(ts * 0.96f, bh, ts * 0.96f));
            }
            else if (t == TileType::StepBox)
            {
                addCube(woodCrateVerts, woodCrateIdx, glm::vec3(wx + ts * 0.5f, sh * 0.5f, wz + ts * 0.5f), glm::vec3(ts * 0.92f, sh, ts * 0.92f));
            }
            else if (t == TileType::Tree)
            {
                addThemedTree(propsVerts, propsIdx, tileCenter, mapId, x, z);
            }
            else if (t == TileType::PalmTree)
            {
                addDesertPalm(propsVerts, propsIdx, tileCenter, x, z);
            }
            else if (t == TileType::LampPost)
            {
                addThemedLamp(propsVerts, propsIdx, lampLightVerts, lampLightIdx, tileCenter, mapId);
            }
            else if (t == TileType::Fountain)
            {
                addThemedFountain(propsVerts, propsIdx, tpGlowVerts, tpGlowIdx, tileCenter, mapId);
            }
            else if (t == TileType::Barrel)
            {
                addThemedBarrel(propsVerts, propsIdx, tileCenter, mapId);
            }
            else if (t == TileType::Planter)
            {
                addThemedPlanter(propsVerts, propsIdx, tileCenter, mapId);
            }
            else if (t == TileType::Teleporter)
            {
                addTeleporterArch(propsVerts, propsIdx, tpGlowVerts, tpGlowIdx, tileCenter);
                tryAddPointLight(tileCenter + glm::vec3(0.0f, 1.6f, 0.0f), glm::vec3(0.10f, 0.92f, 0.92f), 11.0f, 3.0f);
            }
            else if (t == TileType::SiteA)
            {
                float dy = 0.025f;
                addQuad(siteAVerts, siteAIdx,
                        {wx + 0.15f, dy, wz + ts - 0.15f}, {wx + ts - 0.15f, dy, wz + ts - 0.15f},
                        {wx + ts - 0.15f, dy, wz + 0.15f}, {wx + 0.15f, dy, wz + 0.15f},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);
            }
            else if (t == TileType::SiteB)
            {
                float dy = 0.025f;
                addQuad(siteBVerts, siteBIdx,
                        {wx + 0.15f, dy, wz + ts - 0.15f}, {wx + ts - 0.15f, dy, wz + ts - 0.15f},
                        {wx + ts - 0.15f, dy, wz + 0.15f}, {wx + 0.15f, dy, wz + 0.15f},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);
            }
            else if (t == TileType::SiteC)
            {
                float dy = 0.025f;
                addQuad(siteCVerts, siteCIdx,
                        {wx + 0.15f, dy, wz + ts - 0.15f}, {wx + ts - 0.15f, dy, wz + ts - 0.15f},
                        {wx + ts - 0.15f, dy, wz + 0.15f}, {wx + 0.15f, dy, wz + 0.15f},
                        {0.0f, 1.0f, 0.0f}, 1.0f, 1.0f);
            }
        }
    }

    for (int i = 0; i < 3; ++i)
        mFloorMeshes[i].setup(floorVerts[i], floorIdx[i], false);
    for (int i = 0; i < 2; ++i)
        mWallMeshes[i].setup(wallVerts[i], wallIdx[i], false);

    mCeilingMesh.setup(ceilingVerts, ceilingIdx, false);
    mCanopyMesh.setup(canopyVerts, canopyIdx, false);
    mRadianiteMesh.setup(radVerts, radIdx, false);
    mMetalBoxMesh.setup(metalVerts, metalIdx, false);
    mWoodCrateMesh.setup(woodCrateVerts, woodCrateIdx, false);
    mPropsMesh.setup(propsVerts, propsIdx, false);
    mLampLightMesh.setup(lampLightVerts, lampLightIdx, false);
    mTeleporterGlowMesh.setup(tpGlowVerts, tpGlowIdx, false);
    mSiteAMesh.setup(siteAVerts, siteAIdx, false);
    mSiteBMesh.setup(siteBVerts, siteBIdx, false);
    mSiteCMesh.setup(siteCVerts, siteCIdx, false);
}

void MapRenderer::renderSky(const Shader& shader, const glm::vec3& cameraPos) const
{
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    glm::mat4 skyModel = glm::translate(glm::mat4(1.0f), cameraPos);

    shader.use();
    shader.setMat4("uModel", skyModel);
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 0.75f);

    mSkyDomeMesh.draw();

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    shader.setFloat("uEmissive", 0.0f);
}

void MapRenderer::render(const Shader& shader, const Map& /*map*/) const
{
    auto& tm = TextureManager::get();

    int numLights = std::min(static_cast<int>(mPointLights.size()), MAX_POINT_LIGHTS);
    shader.setInt("uNumPointLights", numLights);
    for (int i = 0; i < numLights; ++i)
    {
        std::string idxStr = std::to_string(i);
        shader.setVec3(("uPointLightPos[" + idxStr + "]").c_str(), mPointLights[i].position);
        shader.setVec3(("uPointLightColor[" + idxStr + "]").c_str(), mPointLights[i].color);
        shader.setFloat(("uPointLightRadius[" + idxStr + "]").c_str(), mPointLights[i].radius);
    }

    shader.setInt("uTexture", 0);
    shader.setInt("uUseTexture", 1);
    shader.setFloat("uEmissive", 0.0f);

    // 3 Multi-zone Floors + Elevated Platform / Ramp decks
    for (int i = 0; i < 3; ++i)
    {
        if (mFloorMeshes[i].getIndexCount() > 0)
        {
            tm.bind(mFloorTextures[i], 0);
            mFloorMeshes[i].draw();
        }
    }

    // 2 Architectural Wall & Retaining Wall Styles
    for (int i = 0; i < 2; ++i)
    {
        if (mWallMeshes[i].getIndexCount() > 0)
        {
            tm.bind(mWallTextures[i], 0);
            mWallMeshes[i].draw();
        }
    }

    // Indoor Vaulted Ceilings
    if (mCeilingMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::CeilingTile, 0);
        mCeilingMesh.draw();
    }

    // Striped Market & Cafe Canopies
    if (mCanopyMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::StripedCanopy, 0);
        mCanopyMesh.draw();
    }

    // Industrial Metal Crates
    if (mMetalBoxMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::MetalCrate, 0);
        mMetalBoxMesh.draw();
    }

    // Tactical Wooden Step-Boxes
    if (mWoodCrateMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::WoodCrate, 0);
        mWoodCrateMesh.draw();
    }

    // Glowing Radianite Crates
    if (mRadianiteMesh.getIndexCount() > 0)
    {
        tm.bind(GameTexture::RadianiteCrate, 0);
        shader.setFloat("uEmissive", 0.36f);
        mRadianiteMesh.draw();
        shader.setFloat("uEmissive", 0.0f);
    }

    // Map-Themed 3D Props, Cornices, Pagoda Eaves, Trees, Fountains & Lantern Frames
    if (mPropsMesh.getIndexCount() > 0)
    {
        shader.setInt("uUseTexture", 0);
        mPropsMesh.draw();
    }

    // Emissive Lanterns, Water Pools & Teleporter Energy Cores
    if (mLampLightMesh.getIndexCount() > 0 || mTeleporterGlowMesh.getIndexCount() > 0)
    {
        shader.setInt("uUseTexture", 0);
        shader.setFloat("uEmissive", 1.0f);
        if (mLampLightMesh.getIndexCount() > 0) mLampLightMesh.draw();
        if (mTeleporterGlowMesh.getIndexCount() > 0) mTeleporterGlowMesh.draw();
        shader.setFloat("uEmissive", 0.0f);
    }

    // Site A / B / C Ground Decals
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
