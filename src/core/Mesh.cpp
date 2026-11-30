#include "core/Mesh.h"
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Mesh::~Mesh()
{
    release();
}

Mesh::Mesh(Mesh&& other) noexcept
    : mVAO(other.mVAO), mVBO(other.mVBO), mEBO(other.mEBO),
      mIndexCount(other.mIndexCount), mVertexCount(other.mVertexCount),
      mVertexCapacity(other.mVertexCapacity), mIndexCapacity(other.mIndexCapacity),
      mIsDynamic(other.mIsDynamic)
{
    other.mVAO = 0;
    other.mVBO = 0;
    other.mEBO = 0;
    other.mIndexCount = 0;
    other.mVertexCount = 0;
    other.mVertexCapacity = 0;
    other.mIndexCapacity = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
    if (this != &other)
    {
        release();
        mVAO = other.mVAO;
        mVBO = other.mVBO;
        mEBO = other.mEBO;
        mIndexCount = other.mIndexCount;
        mVertexCount = other.mVertexCount;
        mVertexCapacity = other.mVertexCapacity;
        mIndexCapacity = other.mIndexCapacity;
        mIsDynamic = other.mIsDynamic;

        other.mVAO = 0;
        other.mVBO = 0;
        other.mEBO = 0;
        other.mIndexCount = 0;
        other.mVertexCount = 0;
        other.mVertexCapacity = 0;
        other.mIndexCapacity = 0;
    }
    return *this;
}

void Mesh::release()
{
    if (mVAO != 0)
    {
        glDeleteVertexArrays(1, &mVAO);
        mVAO = 0;
    }
    if (mVBO != 0)
    {
        glDeleteBuffers(1, &mVBO);
        mVBO = 0;
    }
    if (mEBO != 0)
    {
        glDeleteBuffers(1, &mEBO);
        mEBO = 0;
    }
    mIndexCount = 0;
    mVertexCount = 0;
    mVertexCapacity = 0;
    mIndexCapacity = 0;
}

void Mesh::configureVertexAttributes()
{
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, texCoord)));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, color)));
}

void Mesh::setup(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, bool isDynamic)
{
    if (isDynamic)
    {
        uploadDynamic(vertices, indices);
        return;
    }

    release();

    mIsDynamic = false;
    mVertexCount = vertices.size();
    mIndexCount = indices.size();
    mVertexCapacity = mVertexCount;
    mIndexCapacity = mIndexCount;

    glGenVertexArrays(1, &mVAO);
    glGenBuffers(1, &mVBO);
    if (!indices.empty())
    {
        glGenBuffers(1, &mEBO);
    }

    glBindVertexArray(mVAO);

    glBindBuffer(GL_ARRAY_BUFFER, mVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    if (!indices.empty())
    {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    }

    configureVertexAttributes();

    glBindVertexArray(0);
}

void Mesh::uploadDynamic(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
{
    mIsDynamic = true;
    mVertexCount = vertices.size();
    mIndexCount = indices.size();

    if (mVAO == 0)
    {
        glGenVertexArrays(1, &mVAO);
        glGenBuffers(1, &mVBO);
        glGenBuffers(1, &mEBO);

        glBindVertexArray(mVAO);
        glBindBuffer(GL_ARRAY_BUFFER, mVBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEBO);
        configureVertexAttributes();
        glBindVertexArray(0);
    }

    glBindVertexArray(mVAO);

    glBindBuffer(GL_ARRAY_BUFFER, mVBO);
    if (mVertexCount > mVertexCapacity)
    {
        mVertexCapacity = std::max(mVertexCount * 2, static_cast<size_t>(256));
        glBufferData(GL_ARRAY_BUFFER, mVertexCapacity * sizeof(Vertex), nullptr, GL_STREAM_DRAW);
    }
    else
    {
        // Orphan previous buffer storage to avoid implicit driver synchronization stalls
        glBufferData(GL_ARRAY_BUFFER, mVertexCapacity * sizeof(Vertex), nullptr, GL_STREAM_DRAW);
    }
    if (mVertexCount > 0)
    {
        glBufferSubData(GL_ARRAY_BUFFER, 0, mVertexCount * sizeof(Vertex), vertices.data());
    }

    if (mIndexCount > 0)
    {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEBO);
        if (mIndexCount > mIndexCapacity)
        {
            mIndexCapacity = std::max(mIndexCount * 2, static_cast<size_t>(384));
        }
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, mIndexCapacity * sizeof(unsigned int), nullptr, GL_STREAM_DRAW);
        glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, mIndexCount * sizeof(unsigned int), indices.data());
    }

    glBindVertexArray(0);
}

void Mesh::update(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
{
    uploadDynamic(vertices, indices);
}

void Mesh::draw(GLenum mode) const
{
    if (mVAO == 0) return;

    glBindVertexArray(mVAO);
    if (mIndexCount > 0)
    {
        glDrawElements(mode, static_cast<GLsizei>(mIndexCount), GL_UNSIGNED_INT, 0);
    }
    else if (mVertexCount > 0)
    {
        glDrawArrays(mode, 0, static_cast<GLsizei>(mVertexCount));
    }
    glBindVertexArray(0);
}

Mesh Mesh::createCube(const glm::vec3& size, const glm::vec4& color)
{
    float hx = size.x * 0.5f;
    float hy = size.y * 0.5f;
    float hz = size.z * 0.5f;

    std::vector<Vertex> vertices = {
        {{-hx, -hy,  hz}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, color},
        {{ hx, -hy,  hz}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, color},
        {{ hx,  hy,  hz}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, color},
        {{-hx,  hy,  hz}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, color},

        {{ hx, -hy, -hz}, {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f}, color},
        {{-hx, -hy, -hz}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f}, color},
        {{-hx,  hy, -hz}, {0.0f, 0.0f, -1.0f}, {1.0f, 1.0f}, color},
        {{ hx,  hy, -hz}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f}, color},

        {{-hx, -hy, -hz}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}, color},
        {{-hx, -hy,  hz}, {-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}, color},
        {{-hx,  hy,  hz}, {-1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}, color},
        {{-hx,  hy, -hz}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}, color},

        {{ hx, -hy,  hz}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}, color},
        {{ hx, -hy, -hz}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}, color},
        {{ hx,  hy, -hz}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}, color},
        {{ hx,  hy,  hz}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}, color},

        {{-hx,  hy,  hz}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}, color},
        {{ hx,  hy,  hz}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}, color},
        {{ hx,  hy, -hz}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}, color},
        {{-hx,  hy, -hz}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}, color},

        {{-hx, -hy, -hz}, {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f}, color},
        {{ hx, -hy, -hz}, {0.0f, -1.0f, 0.0f}, {1.0f, 0.0f}, color},
        {{ hx, -hy,  hz}, {0.0f, -1.0f, 0.0f}, {1.0f, 1.0f}, color},
        {{-hx, -hy,  hz}, {0.0f, -1.0f, 0.0f}, {0.0f, 1.0f}, color},
    };

    std::vector<unsigned int> indices = {
        0,  1,  2,  2,  3,  0,
        4,  5,  6,  6,  7,  4,
        8,  9,  10, 10, 11, 8,
        12, 13, 14, 14, 15, 12,
        16, 17, 18, 18, 19, 16,
        20, 21, 22, 22, 23, 20
    };

    Mesh mesh;
    mesh.setup(vertices, indices, false);
    return mesh;
}

Mesh Mesh::createQuad(float width, float height, const glm::vec4& color)
{
    float hx = width * 0.5f;
    float hy = height * 0.5f;

    std::vector<Vertex> vertices = {
        {{-hx, -hy, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, color},
        {{ hx, -hy, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, color},
        {{ hx,  hy, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, color},
        {{-hx,  hy, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, color},
    };

    std::vector<unsigned int> indices = {0, 1, 2, 2, 3, 0};

    Mesh mesh;
    mesh.setup(vertices, indices, false);
    return mesh;
}

Mesh Mesh::createCylinder(float radius, float height, int segments, const glm::vec4& color)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    float hh = height * 0.5f;

    for (int i = 0; i <= segments; ++i)
    {
        float angle = static_cast<float>(i) * 2.0f * static_cast<float>(M_PI) / static_cast<float>(segments);
        float x = cosf(angle);
        float z = sinf(angle);
        float u = static_cast<float>(i) / static_cast<float>(segments);

        vertices.push_back({{x * radius, hh, z * radius}, {x, 0.0f, z}, {u, 1.0f}, color});
        vertices.push_back({{x * radius, -hh, z * radius}, {x, 0.0f, z}, {u, 0.0f}, color});
    }

    for (int i = 0; i < segments; ++i)
    {
        unsigned int t1 = i * 2;
        unsigned int b1 = i * 2 + 1;
        unsigned int t2 = (i + 1) * 2;
        unsigned int b2 = (i + 1) * 2 + 1;

        indices.push_back(t1);
        indices.push_back(b1);
        indices.push_back(t2);

        indices.push_back(t2);
        indices.push_back(b1);
        indices.push_back(b2);
    }

    unsigned int topCenterIdx = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0.0f, hh, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.5f, 0.5f}, color});
    for (int i = 0; i <= segments; ++i)
    {
        float angle = static_cast<float>(i) * 2.0f * static_cast<float>(M_PI) / static_cast<float>(segments);
        float x = cosf(angle);
        float z = sinf(angle);
        vertices.push_back({{x * radius, hh, z * radius}, {0.0f, 1.0f, 0.0f}, {x * 0.5f + 0.5f, z * 0.5f + 0.5f}, color});
    }
    for (int i = 0; i < segments; ++i)
    {
        indices.push_back(topCenterIdx);
        indices.push_back(topCenterIdx + 1 + i);
        indices.push_back(topCenterIdx + 2 + i);
    }

    unsigned int bottomCenterIdx = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0.0f, -hh, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.5f, 0.5f}, color});
    for (int i = 0; i <= segments; ++i)
    {
        float angle = static_cast<float>(i) * 2.0f * static_cast<float>(M_PI) / static_cast<float>(segments);
        float x = cosf(angle);
        float z = sinf(angle);
        vertices.push_back({{x * radius, -hh, z * radius}, {0.0f, -1.0f, 0.0f}, {x * 0.5f + 0.5f, z * 0.5f + 0.5f}, color});
    }
    for (int i = 0; i < segments; ++i)
    {
        indices.push_back(bottomCenterIdx);
        indices.push_back(bottomCenterIdx + 2 + i);
        indices.push_back(bottomCenterIdx + 1 + i);
    }

    Mesh mesh;
    mesh.setup(vertices, indices, false);
    return mesh;
}

Mesh Mesh::createSphere(float radius, int rings, int sectors, const glm::vec4& color)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    float const R = 1.0f / static_cast<float>(rings - 1);
    float const S = 1.0f / static_cast<float>(sectors - 1);

    for (int r = 0; r < rings; ++r)
    {
        for (int s = 0; s < sectors; ++s)
        {
            float const y = sinf(-static_cast<float>(M_PI) / 2.0f + static_cast<float>(M_PI) * static_cast<float>(r) * R);
            float const x = cosf(2.0f * static_cast<float>(M_PI) * static_cast<float>(s) * S) * sinf(static_cast<float>(M_PI) * static_cast<float>(r) * R);
            float const z = sinf(2.0f * static_cast<float>(M_PI) * static_cast<float>(s) * S) * sinf(static_cast<float>(M_PI) * static_cast<float>(r) * R);

            glm::vec3 norm(x, y, z);
            glm::vec3 pos = norm * radius;
            glm::vec2 uv(static_cast<float>(s) * S, static_cast<float>(r) * R);

            vertices.push_back({pos, norm, uv, color});
        }
    }

    for (int r = 0; r < rings - 1; ++r)
    {
        for (int s = 0; s < sectors - 1; ++s)
        {
            unsigned int cur = r * sectors + s;
            unsigned int next = (r + 1) * sectors + s;

            indices.push_back(cur);
            indices.push_back(next);
            indices.push_back(next + 1);

            indices.push_back(cur);
            indices.push_back(next + 1);
            indices.push_back(cur + 1);
        }
    }

    Mesh mesh;
    mesh.setup(vertices, indices, false);
    return mesh;
}
