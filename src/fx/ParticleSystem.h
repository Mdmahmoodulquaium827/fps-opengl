#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <glm/glm.hpp>
#include <vector>

struct Particle
{
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    glm::vec4 color{1.0f};
    float size = 0.1f;
    float life = 1.0f;
    float maxLife = 1.0f;
    int type = 0; // 0: Radianite spark, 1: Wall spark, 2: Smoke, 3: Shell casing
};

class ParticleSystem
{
public:
    ParticleSystem();

    void spawn(const glm::vec3& position, const glm::vec3& direction, int type, int count = 5);
    void spawnEliminationBurst(const glm::vec3& position, const glm::vec4& color, int count = 25);

    void update(float dt);
    void render(const Shader& shader, const glm::vec3& cameraPos) const;
    void clear();

private:
    std::vector<Particle> mParticles;
    mutable Mesh mDynamicMesh;
};
