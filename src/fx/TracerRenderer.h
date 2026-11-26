#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <glm/glm.hpp>
#include <vector>

struct Tracer
{
    glm::vec3 start{0.0f};
    glm::vec3 end{0.0f};
    glm::vec4 color{1.0f};
    float life = 0.15f;
    float maxLife = 0.15f;
    float width = 0.03f;
};

class TracerRenderer
{
public:
    TracerRenderer();

    void addTracer(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color, float width = 0.035f, float life = 0.15f);
    void update(float dt);
    void render(const Shader& shader, const glm::vec3& cameraPos) const;
    void clear();

private:
    std::vector<Tracer> mTracers;
    mutable Mesh mMesh;
};
