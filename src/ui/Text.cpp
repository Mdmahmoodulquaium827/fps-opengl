#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include "stb_easy_font.h"

#include "ui/Text.h"
#include <glad/glad.h>
#include <fstream>
#include <vector>

namespace
{

constexpr int kAtlasW = 512;
constexpr int kAtlasH = 512;
constexpr float kBakedPixelHeight = 28.0f;
// Maps legacy stb_easy_font scale (~9.5px at scale 1.0) to crisp baked TrueType scale
constexpr float kScaleRatio = 10.5f / kBakedPixelHeight;

stbtt_bakedchar gChars[96]{};
GLuint gFontTex = 0;
bool gUseTrueType = false;

bool tryLoadFontFile(const char* path, std::vector<unsigned char>& outData)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;

    std::streamsize size = file.tellg();
    if (size <= 0) return false;

    outData.resize(static_cast<size_t>(size));
    file.seekg(0, std::ios::beg);
    return static_cast<bool>(file.read(reinterpret_cast<char*>(outData.data()), size));
}

} // namespace

void Text::init()
{
    if (gFontTex != 0)
    {
        glDeleteTextures(1, &gFontTex);
        gFontTex = 0;
    }
    gUseTrueType = false;

    // Try project font first, then built-in Windows system fonts so standalone .exe works anywhere
    const char* candidates[] = {
        "assets/fonts/font.ttf",
        "../assets/fonts/font.ttf",
        "C:/Windows/Fonts/bahnschrift.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    std::vector<unsigned char> ttfBuffer;
    bool loaded = false;
    for (const char* path : candidates)
    {
        if (tryLoadFontFile(path, ttfBuffer))
        {
            loaded = true;
            break;
        }
    }

    if (!loaded) return;

    std::vector<unsigned char> alphaBitmap(kAtlasW * kAtlasH, 0);
    int res = stbtt_BakeFontBitmap(ttfBuffer.data(), 0, kBakedPixelHeight,
                                   alphaBitmap.data(), kAtlasW, kAtlasH, 32, 96, gChars);
    if (res <= 0) return;

    // Convert single-channel coverage into white RGBA so Renderer2D's shader tints cleanly
    std::vector<unsigned char> rgba(kAtlasW * kAtlasH * 4, 255);
    for (int i = 0; i < kAtlasW * kAtlasH; ++i)
    {
        rgba[i * 4 + 3] = alphaBitmap[i];
    }

    glGenTextures(1, &gFontTex);
    glBindTexture(GL_TEXTURE_2D, gFontTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kAtlasW, kAtlasH, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    gUseTrueType = true;
}

void Text::render(Renderer2D& renderer, const std::string& text, float x, float y, float scale, const glm::vec4& color)
{
    if (text.empty()) return;

    if (gUseTrueType && gFontTex != 0)
    {
        float s = scale * kScaleRatio;
        float penX = 0.0f;
        float penY = 0.0f;
        float baselineOffset = kBakedPixelHeight * 0.76f * s;

        for (unsigned char ch : text)
        {
            if (ch < 32 || ch >= 128) continue;
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(gChars, kAtlasW, kAtlasH, ch - 32, &penX, &penY, &q, 0);

            float x0 = x + q.x0 * s;
            float y0 = y + baselineOffset + q.y0 * s;
            float x1 = x + q.x1 * s;
            float y1 = y + baselineOffset + q.y1 * s;

            renderer.drawTexturedQuadUV(x0, y0, x1, y1, q.s0, q.t0, q.s1, q.t1, gFontTex, color);
        }
        return;
    }

    // Fallback to stb_easy_font
    static char buffer[99999];
    int numQuads = stb_easy_font_print(0, 0, const_cast<char*>(text.c_str()), nullptr, buffer, sizeof(buffer));

    struct EasyVertex {
        float x, y, z;
        unsigned char c[4];
    };

    auto* verts = reinterpret_cast<EasyVertex*>(buffer);
    for (int q = 0; q < numQuads; ++q)
    {
        EasyVertex v0 = verts[q * 4 + 0];
        EasyVertex v1 = verts[q * 4 + 1];
        EasyVertex v2 = verts[q * 4 + 2];

        float qx = x + v0.x * scale;
        float qy = y + v0.y * scale;
        float qw = (v1.x - v0.x) * scale;
        float qh = (v2.y - v1.y) * scale;

        renderer.drawRect(qx, qy, qw, qh, color);
    }
}

float Text::getWidth(const std::string& text, float scale)
{
    if (gUseTrueType)
    {
        float s = scale * kScaleRatio;
        float width = 0.0f;
        for (unsigned char ch : text)
        {
            if (ch >= 32 && ch < 128)
                width += gChars[ch - 32].xadvance * s;
        }
        return width;
    }

    int width = stb_easy_font_width(const_cast<char*>(text.c_str()));
    return static_cast<float>(width) * scale;
}

float Text::getHeight(float scale)
{
    return 10.0f * scale;
}
