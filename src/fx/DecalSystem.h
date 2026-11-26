#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <glm/glm.hpp>
#include <vector>

struct Decal
{
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    float life = 15.0f;
    float maxLife = 15.0f;
    float size = 0.08f;
};

class DecalSystem
{
public:
    DecalSystem();

    void addDecal(const glm::vec3& position, const glm::vec3& normal, float size = 0.08f);
    void update(float dt);
    void render(const Shader& shader) const;
    void clear();

private:
    std::vector<Decal> mDecals;
    mutable Mesh mMesh;
};
