#pragma once

#include <glad/glad.h>

#include <glm/glm.hpp>

// Minimal GLSL shader program: compiles source with error logging and
// exposes common uniform helpers. Grows more set* helpers as needed.
class Shader
{
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Compiles + links; returns false (errors logged to stderr) on failure.
    bool loadFromSource(const char* vertexSrc, const char* fragmentSrc);

    void use() const;

    void setMat4(const char* name, const glm::mat4& value) const;
    void setVec3(const char* name, const glm::vec3& value) const;
    void setFloat(const char* name, float value) const;

    GLuint id() const { return mProgram; }

private:
    static GLuint compileStage(GLenum stage, const char* source);
    static void logError(const char* what, const char* infoLog);

    GLuint mProgram = 0;
};
