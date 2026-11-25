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

void Shader::setMat4(const char* name, const glm::mat4& value) const
{
    glUniformMatrix4fv(glGetUniformLocation(mProgram, name), 1, GL_FALSE, &value[0][0]);
}

void Shader::setVec4(const char* name, const glm::vec4& value) const
{
    glUniform4fv(glGetUniformLocation(mProgram, name), 1, &value[0]);
}

void Shader::setVec3(const char* name, const glm::vec3& value) const
{
    glUniform3fv(glGetUniformLocation(mProgram, name), 1, &value[0]);
}

void Shader::setVec2(const char* name, const glm::vec2& value) const
{
    glUniform2fv(glGetUniformLocation(mProgram, name), 1, &value[0]);
}

void Shader::setFloat(const char* name, float value) const
{
    glUniform1f(glGetUniformLocation(mProgram, name), value);
}

void Shader::setInt(const char* name, int value) const
{
    glUniform1i(glGetUniformLocation(mProgram, name), value);
}

void Shader::setBool(const char* name, bool value) const
{
    glUniform1i(glGetUniformLocation(mProgram, name), value ? 1 : 0);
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
