#include "core/Shader.h"
#include <iostream>

Shader::~Shader()
{
    if (mProgram != 0)
    {
        glDeleteProgram(mProgram);
        mProgram = 0;
    }
}

bool Shader::loadFromSource(const char* vertexSrc, const char* fragmentSrc)
{
    if (mProgram != 0)
    {
        glDeleteProgram(mProgram);
        mProgram = 0;
    }
    mUniformCache.clear();

    GLuint vertex = compileStage(GL_VERTEX_SHADER, vertexSrc);
    GLuint fragment = compileStage(GL_FRAGMENT_SHADER, fragmentSrc);
    if (vertex == 0 || fragment == 0)
    {
        if (vertex != 0) glDeleteShader(vertex);
        if (fragment != 0) glDeleteShader(fragment);
        return false;
    }

    mProgram = glCreateProgram();
    glAttachShader(mProgram, vertex);
    glAttachShader(mProgram, fragment);
    glLinkProgram(mProgram);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(mProgram, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE)
    {
        char log[1024];
        glGetProgramInfoLog(mProgram, sizeof(log), nullptr, log);
        logError("program link", log);
        glDeleteProgram(mProgram);
        mProgram = 0;
        return false;
    }

    return true;
}

void Shader::use() const
{
    if (mProgram != 0)
        glUseProgram(mProgram);
}

GLint Shader::getUniformLocation(const char* name) const
{
    auto it = mUniformCache.find(name);
    if (it != mUniformCache.end())
        return it->second;

    GLint loc = glGetUniformLocation(mProgram, name);
    mUniformCache.emplace(name, loc);
    return loc;
}

void Shader::setMat4(const char* name, const glm::mat4& value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, &value[0][0]);
}

void Shader::setMat3(const char* name, const glm::mat3& value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniformMatrix3fv(loc, 1, GL_FALSE, &value[0][0]);
}

void Shader::setVec4(const char* name, const glm::vec4& value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniform4fv(loc, 1, &value[0]);
}

void Shader::setVec3(const char* name, const glm::vec3& value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniform3fv(loc, 1, &value[0]);
}

void Shader::setVec2(const char* name, const glm::vec2& value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniform2fv(loc, 1, &value[0]);
}

void Shader::setFloat(const char* name, float value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniform1f(loc, value);
}

void Shader::setInt(const char* name, int value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniform1i(loc, value);
}

void Shader::setBool(const char* name, bool value) const
{
    GLint loc = getUniformLocation(name);
    if (loc >= 0) glUniform1i(loc, value ? 1 : 0);
}

GLuint Shader::compileStage(GLenum stage, const char* source)
{
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE)
    {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        logError(stage == GL_VERTEX_SHADER ? "vertex shader" : "fragment shader", log);
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

void Shader::logError(const char* what, const char* infoLog)
{
    std::cerr << "[Shader] " << what << " failed:\n" << infoLog << '\n';
}
