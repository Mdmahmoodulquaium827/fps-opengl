#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

struct Vertex
{
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoord{0.0f};
    glm::vec4 color{1.0f};
};

class Mesh
{
public:
    Mesh() = default;
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void setup(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, bool isDynamic = false);
    // Streams vertex/index data into persistent VAO/VBO/EBO without recreating GL handles every frame
    void uploadDynamic(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    void update(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    void draw(GLenum mode = GL_TRIANGLES) const;

    size_t getIndexCount() const { return mIndexCount; }
    size_t getVertexCount() const { return mVertexCount; }

    static Mesh createCube(const glm::vec3& size = glm::vec3(1.0f), const glm::vec4& color = glm::vec4(1.0f));
    static Mesh createQuad(float width = 1.0f, float height = 1.0f, const glm::vec4& color = glm::vec4(1.0f));
    static Mesh createCylinder(float radius = 0.5f, float height = 1.0f, int segments = 16, const glm::vec4& color = glm::vec4(1.0f));
    static Mesh createSphere(float radius = 0.5f, int rings = 16, int sectors = 16, const glm::vec4& color = glm::vec4(1.0f));

private:
    void release();
    void configureVertexAttributes();

    GLuint mVAO = 0;
    GLuint mVBO = 0;
    GLuint mEBO = 0;
    size_t mIndexCount = 0;
    size_t mVertexCount = 0;
    size_t mVertexCapacity = 0;
    size_t mIndexCapacity = 0;
    bool mIsDynamic = false;
};
