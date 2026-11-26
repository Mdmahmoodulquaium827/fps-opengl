#include "fx/TracerRenderer.h"
#include <algorithm>

TracerRenderer::TracerRenderer()
{
}

void TracerRenderer::addTracer(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color, float width, float life)
{
    Tracer t;
    t.start = start;
    t.end = end;
    t.color = color;
    t.width = width;
    t.life = t.maxLife = life;
    mTracers.push_back(t);
}

void TracerRenderer::update(float dt)
{
    for (auto it = mTracers.begin(); it != mTracers.end();)
    {
        it->life -= dt;
        if (it->life <= 0.0f)
            it = mTracers.erase(it);
        else
            ++it;
    }
}

void TracerRenderer::render(const Shader& shader, const glm::vec3& cameraPos) const
{
    if (mTracers.empty()) return;

    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;

    for (const auto& t : mTracers)
    {
        float alpha = t.life / t.maxLife;
        glm::vec4 c = t.color;
        c.a *= alpha;

        glm::vec3 dir = t.end - t.start;
        if (glm::length(dir) < 0.001f) continue;
        dir = glm::normalize(dir);

        glm::vec3 toCam = cameraPos - (t.start + t.end) * 0.5f;
        glm::vec3 side = glm::cross(dir, toCam);
        if (glm::length(side) < 0.001f) continue;
        side = glm::normalize(side) * (t.width * 0.5f);

        unsigned int b = static_cast<unsigned int>(verts.size());

        verts.push_back({t.start - side, dir, {0.0f, 0.0f}, c});
        verts.push_back({t.start + side, dir, {1.0f, 0.0f}, c});
        verts.push_back({t.end + side, dir, {1.0f, 1.0f}, c});
        verts.push_back({t.end - side, dir, {0.0f, 1.0f}, c});

        idx.push_back(b + 0); idx.push_back(b + 1); idx.push_back(b + 2);
        idx.push_back(b + 2); idx.push_back(b + 3); idx.push_back(b + 0);
    }

    if (verts.empty()) return;

    mMesh.setup(verts, idx, true);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive laser beam glow
    glDepthMask(GL_FALSE);

    shader.use();
    shader.setMat4("uModel", glm::mat4(1.0f));
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 1.0f);

    mMesh.draw();

    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader.setFloat("uEmissive", 0.0f);
}

void TracerRenderer::clear()
{
    mTracers.clear();
}
