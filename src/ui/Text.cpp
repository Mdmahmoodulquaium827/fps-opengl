#include "ui/Text.h"
#include "stb_easy_font.h"
#include <vector>

void Text::init()
{
}

void Text::render(Renderer2D& renderer, const std::string& text, float x, float y, float scale, const glm::vec4& color)
{
    if (text.empty()) return;

    // stb_easy_font provides 4 vertices per quad
    static char buffer[99999];
    int numQuads = stb_easy_font_print(0, 0, const_cast<char*>(text.c_str()), nullptr, buffer, sizeof(buffer));

    // Each vertex in buffer is 16 bytes: float x, y, z; unsigned char color[4];
    struct EasyVertex {
        float x, y, z;
        unsigned char c[4];
    };

    auto* verts = reinterpret_cast<EasyVertex*>(buffer);

    for (int q = 0; q < numQuads; ++q)
    {
        // 4 vertices of quad
        EasyVertex v0 = verts[q * 4 + 0];
        EasyVertex v1 = verts[q * 4 + 1];
        EasyVertex v2 = verts[q * 4 + 2];
        EasyVertex v3 = verts[q * 4 + 3];

        float qx = x + v0.x * scale;
        float qy = y + v0.y * scale;
        float qw = (v1.x - v0.x) * scale;
        float qh = (v2.y - v1.y) * scale;

        renderer.drawRect(qx, qy, qw, qh, color);
    }
}

float Text::getWidth(const std::string& text, float scale)
{
    int width = stb_easy_font_width(const_cast<char*>(text.c_str()));
    return static_cast<float>(width) * scale;
}

float Text::getHeight(float scale)
{
    return 10.0f * scale;
}
