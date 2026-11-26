#include "fx/ParticleSystem.h"
#include "util/Math.h"
#include <algorithm>

ParticleSystem::ParticleSystem()
{
}

void ParticleSystem::spawn(const glm::vec3& position, const glm::vec3& direction, int type, int count)
{
    for (int i = 0; i < count; ++i)
    {
        Particle p;
        p.position = position;
        p.type = type;

        glm::vec3 spread(Math::randomFloat(-1.0f, 1.0f),
                         Math::randomFloat(-0.5f, 1.5f),
                         Math::randomFloat(-1.0f, 1.0f));
        spread = glm::normalize(spread);

        float speed = Math::randomFloat(2.0f, 6.0f);
        p.velocity = (direction + spread * 0.8f) * speed;

        if (type == 0) // Radianite Bot Hit Spark (cyan/teal glow)
        {
            p.color = glm::vec4(0.0f, 0.95f, 0.90f, 1.0f);
            p.size = Math::randomFloat(0.04f, 0.08f);
            p.life = p.maxLife = Math::randomFloat(0.25f, 0.45f);
        }
        else if (type == 1) // Wall Spark (bright gold/orange)
        {
            p.color = glm::vec4(1.0f, 0.85f, 0.25f, 1.0f);
            p.size = Math::randomFloat(0.03f, 0.06f);
            p.life = p.maxLife = Math::randomFloat(0.2f, 0.35f);
        }
        else if (type == 2) // Smoke Puff
        {
            p.color = glm::vec4(0.5f, 0.5f, 0.55f, 0.6f);
            p.size = Math::randomFloat(0.12f, 0.22f);
            p.life = p.maxLife = Math::randomFloat(0.4f, 0.8f);
            p.velocity *= 0.3f;
        }
        else // Shell casing
        {
            p.color = glm::vec4(0.9f, 0.8f, 0.3f, 1.0f);
            p.size = 0.03f;
            p.life = p.maxLife = 1.0f;
            p.velocity = glm::vec3(Math::randomFloat(-1.5f, 1.5f), Math::randomFloat(2.0f, 4.0f), Math::randomFloat(-1.5f, 1.5f));
        }

        mParticles.push_back(p);
    }
}

void ParticleSystem::spawnEliminationBurst(const glm::vec3& position, const glm::vec4& color, int count)
{
    for (int i = 0; i < count; ++i)
    {
        Particle p;
        p.position = position + glm::vec3(Math::randomFloat(-0.2f, 0.2f),
                                          Math::randomFloat(0.2f, 1.4f),
                                          Math::randomFloat(-0.2f, 0.2f));
        p.type = 0;
        p.color = color;
        p.size = Math::randomFloat(0.06f, 0.14f);
        p.life = p.maxLife = Math::randomFloat(0.4f, 0.9f);

        glm::vec3 dir(Math::randomFloat(-1.0f, 1.0f),
                      Math::randomFloat(-0.2f, 1.8f),
                      Math::randomFloat(-1.0f, 1.0f));
        p.velocity = glm::normalize(dir) * Math::randomFloat(3.0f, 8.0f);

        mParticles.push_back(p);
    }
}

void ParticleSystem::update(float dt)
{
    for (auto it = mParticles.begin(); it != mParticles.end();)
    {
        it->life -= dt;
        if (it->life <= 0.0f)
        {
            it = mParticles.erase(it);
            continue;
        }

        // Apply physics
        if (it->type != 2) // Smoke has low gravity
        {
            it->velocity.y -= 9.8f * dt;
        }
        else
        {
            it->velocity.y += 0.5f * dt; // Smoke rises
            it->size += dt * 0.15f;      // Smoke expands
        }

        it->position += it->velocity * dt;

        // Ground collision & bounce
        if (it->position.y < 0.05f)
        {
            it->position.y = 0.05f;
            it->velocity.y = -it->velocity.y * 0.4f;
            it->velocity.x *= 0.6f;
            it->velocity.z *= 0.6f;
        }

        ++it;
    }
}

void ParticleSystem::render(const Shader& shader, const glm::vec3& cameraPos) const
{
    if (mParticles.empty()) return;

    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;

    for (const auto& p : mParticles)
    {
        float alpha = p.life / p.maxLife;
        glm::vec4 c = p.color;
        c.a *= alpha;

        // Billboarding: face camera
        glm::vec3 toCam = cameraPos - p.position;
        if (glm::length(toCam) < 0.001f) continue;
        toCam = glm::normalize(toCam);

        glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), toCam));
        glm::vec3 up = glm::cross(toCam, right);

        float s = p.size;
        unsigned int b = static_cast<unsigned int>(verts.size());

        verts.push_back({p.position - right * s - up * s, toCam, {0.0f, 0.0f}, c});
        verts.push_back({p.position + right * s - up * s, toCam, {1.0f, 0.0f}, c});
        verts.push_back({p.position + right * s + up * s, toCam, {1.0f, 1.0f}, c});
        verts.push_back({p.position - right * s + up * s, toCam, {0.0f, 1.0f}, c});

        idx.push_back(b + 0); idx.push_back(b + 1); idx.push_back(b + 2);
        idx.push_back(b + 2); idx.push_back(b + 3); idx.push_back(b + 0);
    }

    if (verts.empty()) return;

    mDynamicMesh.setup(verts, idx, true);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glowing sparks
    glDepthMask(GL_FALSE); // No depth write for soft particles

    shader.use();
    shader.setMat4("uModel", glm::mat4(1.0f));
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 1.0f);

    mDynamicMesh.draw();

    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader.setFloat("uEmissive", 0.0f);
}

void ParticleSystem::clear()
{
    mParticles.clear();
}
