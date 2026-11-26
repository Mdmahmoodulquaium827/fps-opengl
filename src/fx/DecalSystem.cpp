#include "fx/DecalSystem.h"
#include <algorithm>

DecalSystem::DecalSystem()
{
}

void DecalSystem::addDecal(const glm::vec3& position, const glm::vec3& normal, float size)
{
    // Limit total decals to 64
    if (mDecals.size() >= 64)
    {
        mDecals.erase(mDecals.begin());
    }

    Decal d;
    d.position = position + normal * 0.005f; // Small bias to prevent z-fighting
    d.normal = normal;
    d.size = size;
    d.life = d.maxLife = 15.0f;
    mDecals.push_back(d);
}

void DecalSystem::update(float dt)
{
    for (auto it = mDecals.begin(); it != mDecals.end();)
    {
        it->life -= dt;
        if (it->life <= 0.0f)
            it = mDecals.erase(it);
        else
            ++it;
    }
}

void DecalSystem::render(const Shader& shader) const
{
    if (mDecals.empty()) return;

    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;

    for (const auto& d : mDecals)
    {
        float alpha = std::min(1.0f, d.life / 2.0f);
        glm::vec4 color(0.12f, 0.12f, 0.14f, alpha);

        // Find tangent basis
        glm::vec3 up = (std::abs(d.normal.y) < 0.9f) ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
        glm::vec3 right = glm::normalize(glm::cross(d.normal, up)) * (d.size * 0.5f);
        up = glm::normalize(glm::cross(right, d.normal)) * (d.size * 0.5f);

        unsigned int b = static_cast<unsigned int>(verts.size());

        verts.push_back({d.position - right - up, d.normal, {0.0f, 0.0f}, color});
        verts.push_back({d.position + right - up, d.normal, {1.0f, 0.0f}, color});
        verts.push_back({d.position + right + up, d.normal, {1.0f, 1.0f}, color});
        verts.push_back({d.position - right + up, d.normal, {0.0f, 1.0f}, color});

        idx.push_back(b + 0); idx.push_back(b + 1); idx.push_back(b + 2);
        idx.push_back(b + 2); idx.push_back(b + 3); idx.push_back(b + 0);
    }

    if (verts.empty()) return;

    mMesh.setup(verts, idx, true);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shader.use();
    shader.setMat4("uModel", glm::mat4(1.0f));
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 0.0f);

    mMesh.draw();
}

void DecalSystem::clear()
{
    mDecals.clear();
}
