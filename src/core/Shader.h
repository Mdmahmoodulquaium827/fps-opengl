#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

class Shader
{
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    bool loadFromSource(const char* vertexSrc, const char* fragmentSrc);
    void use() const;

    void setMat4(const char* name, const glm::mat4& value) const;
    void setMat3(const char* name, const glm::mat3& value) const;
    void setVec4(const char* name, const glm::vec4& value) const;
    void setVec3(const char* name, const glm::vec3& value) const;
    void setVec2(const char* name, const glm::vec2& value) const;
    void setFloat(const char* name, float value) const;
    void setInt(const char* name, int value) const;
    void setBool(const char* name, bool value) const;

    GLuint id() const { return mProgram; }

private:
    GLint getUniformLocation(const char* name) const;
    static GLuint compileStage(GLenum stage, const char* source);
    static void logError(const char* what, const char* infoLog);

    GLuint mProgram = 0;
    mutable std::unordered_map<std::string, GLint> mUniformCache;
};
