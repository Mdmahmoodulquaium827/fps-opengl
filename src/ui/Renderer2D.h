#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <glm/glm.hpp>
#include <vector>

class Renderer2D
{
public:
    Renderer2D() = default;

    bool init();

    void begin(int screenWidth, int screenHeight);
    void end();

    void drawRect(float x, float y, float w, float h, const glm::vec4& color);
    void drawRectOutline(float x, float y, float w, float h, float thickness, const glm::vec4& color);
    void drawLine(float x1, float y1, float x2, float y2, const glm::vec4& color, float thickness = 1.0f);
    void drawCircle(float cx, float cy, float radius, const glm::vec4& color, int segments = 16);
    void drawTexturedRect(float x, float y, float w, float h, GLuint textureId, const glm::vec4& color = glm::vec4(1.0f));

private:
    void flush();

    std::vector<Vertex> mVertices;
    std::vector<unsigned int> mIndices;
    Mesh mMesh;
    Shader mShader;

    int mWidth = 1280;
    int mHeight = 720;
    GLuint mCurrentTexture = 0;
};
