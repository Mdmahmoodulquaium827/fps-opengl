#include "ui/Renderer2D.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace
{

const char* kVert2D = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec4 aColor;

uniform mat4 uOrtho;

out vec2 vTexCoord;
out vec4 vColor;

void main()
{
    vTexCoord = aTexCoord;
    vColor = aColor;
    gl_Position = uOrtho * vec4(aPos.xy, 0.0, 1.0);
}
)";

const char* kFrag2D = R"(
#version 330 core
in vec2 vTexCoord;
in vec4 vColor;

uniform sampler2D uTexture;
uniform int uUseTexture;

out vec4 FragColor;

void main()
{
    if (uUseTexture == 1)
    {
        FragColor = texture(uTexture, vTexCoord) * vColor;
    }
    else
    {
        FragColor = vColor;
    }
}
)";

} // namespace

bool Renderer2D::init()
{
    mVertices.reserve(2048);
    mIndices.reserve(3072);
    return mShader.loadFromSource(kVert2D, kFrag2D);
}

void Renderer2D::begin(int screenWidth, int screenHeight)
{
    mWidth = screenWidth;
    mHeight = screenHeight;

    mVertices.clear();
    mIndices.clear();
    mCurrentTexture = 0;

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void Renderer2D::end()
{
    flush();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

void Renderer2D::flush()
{
    if (mVertices.empty()) return;

    mMesh.uploadDynamic(mVertices, mIndices);

    mShader.use();
    glm::mat4 ortho = glm::ortho(0.0f, static_cast<float>(mWidth), static_cast<float>(mHeight), 0.0f, -1.0f, 1.0f);
    mShader.setMat4("uOrtho", ortho);

    if (mCurrentTexture != 0)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, mCurrentTexture);
        mShader.setInt("uTexture", 0);
        mShader.setInt("uUseTexture", 1);
    }
    else
    {
        mShader.setInt("uUseTexture", 0);
    }

    mMesh.draw();

    mVertices.clear();
    mIndices.clear();
}

void Renderer2D::drawRect(float x, float y, float w, float h, const glm::vec4& color)
{
    if (mCurrentTexture != 0) flush();
    mCurrentTexture = 0;

    unsigned int b = static_cast<unsigned int>(mVertices.size());

    mVertices.push_back({{x,     y,     0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, color});
    mVertices.push_back({{x + w, y,     0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, color});
    mVertices.push_back({{x + w, y + h, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, color});
    mVertices.push_back({{x,     y + h, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, color});

    mIndices.push_back(b + 0); mIndices.push_back(b + 1); mIndices.push_back(b + 2);
    mIndices.push_back(b + 2); mIndices.push_back(b + 3); mIndices.push_back(b + 0);
}

void Renderer2D::drawRectOutline(float x, float y, float w, float h, float thickness, const glm::vec4& color)
{
    drawRect(x, y, w, thickness, color);
    drawRect(x, y + h - thickness, w, thickness, color);
    drawRect(x, y, thickness, h, color);
    drawRect(x + w - thickness, y, thickness, h, color);
}

void Renderer2D::drawLine(float x1, float y1, float x2, float y2, const glm::vec4& color, float thickness)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;

    float nx = -dy / len * (thickness * 0.5f);
    float ny =  dx / len * (thickness * 0.5f);

    if (mCurrentTexture != 0) flush();
    mCurrentTexture = 0;

    unsigned int b = static_cast<unsigned int>(mVertices.size());

    mVertices.push_back({{x1 + nx, y1 + ny, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, color});
    mVertices.push_back({{x2 + nx, y2 + ny, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, color});
    mVertices.push_back({{x2 - nx, y2 - ny, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, color});
    mVertices.push_back({{x1 - nx, y1 - ny, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, color});

    mIndices.push_back(b + 0); mIndices.push_back(b + 1); mIndices.push_back(b + 2);
    mIndices.push_back(b + 2); mIndices.push_back(b + 3); mIndices.push_back(b + 0);
}

void Renderer2D::drawCircle(float cx, float cy, float radius, const glm::vec4& color, int segments)
{
    if (mCurrentTexture != 0) flush();
    mCurrentTexture = 0;

    unsigned int centerIdx = static_cast<unsigned int>(mVertices.size());
    mVertices.push_back({{cx, cy, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.5f, 0.5f}, color});

    for (int i = 0; i <= segments; ++i)
    {
        float angle = static_cast<float>(i) * 2.0f * 3.14159265f / static_cast<float>(segments);
        float x = cx + std::cos(angle) * radius;
        float y = cy + std::sin(angle) * radius;
        mVertices.push_back({{x, y, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.5f, 0.5f}, color});
    }

    for (int i = 0; i < segments; ++i)
    {
        mIndices.push_back(centerIdx);
        mIndices.push_back(centerIdx + 1 + i);
        mIndices.push_back(centerIdx + 2 + i);
    }
}

void Renderer2D::drawTexturedRect(float x, float y, float w, float h, GLuint textureId, const glm::vec4& color)
{
    drawTexturedQuadUV(x, y, x + w, y + h, 0.0f, 0.0f, 1.0f, 1.0f, textureId, color);
}

void Renderer2D::drawTexturedQuadUV(float x0, float y0, float x1, float y1,
                                    float u0, float v0, float u1, float v1,
                                    GLuint textureId, const glm::vec4& color)
{
    if (mCurrentTexture != textureId) flush();
    mCurrentTexture = textureId;

    unsigned int b = static_cast<unsigned int>(mVertices.size());

    mVertices.push_back({{x0, y0, 0.0f}, {0.0f, 0.0f, 1.0f}, {u0, v0}, color});
    mVertices.push_back({{x1, y0, 0.0f}, {0.0f, 0.0f, 1.0f}, {u1, v0}, color});
    mVertices.push_back({{x1, y1, 0.0f}, {0.0f, 0.0f, 1.0f}, {u1, v1}, color});
    mVertices.push_back({{x0, y1, 0.0f}, {0.0f, 0.0f, 1.0f}, {u0, v1}, color});

    mIndices.push_back(b + 0); mIndices.push_back(b + 1); mIndices.push_back(b + 2);
    mIndices.push_back(b + 2); mIndices.push_back(b + 3); mIndices.push_back(b + 0);
}
