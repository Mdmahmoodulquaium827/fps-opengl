#include "world/TextureGen.h"
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

TextureManager& TextureManager::get()
{
    static TextureManager instance;
    return instance;
}

const Texture* TextureManager::getTexture(GameTexture type) const
{
    auto it = mTextures.find(static_cast<int>(type));
    if (it != mTextures.end())
        return it->second.get();
    return nullptr;
}

void TextureManager::bind(GameTexture type, unsigned int unit) const
{
    const Texture* tex = getTexture(type);
    if (tex)
        tex->bind(unit);
}

void TextureManager::init()
{
    generateAllProceduralTextures();
}

namespace
{

inline uint32_t hash2D(int x, int y, uint32_t seed = 0x9E3779B9u)
{
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

inline int grain(int x, int y, int amp, uint32_t seed = 1337u)
{
    if (amp <= 0) return 0;
    return static_cast<int>(hash2D(x, y, seed) % static_cast<uint32_t>(amp * 2 + 1)) - amp;
}

inline unsigned char clampU8(int v)
{
    return static_cast<unsigned char>(std::clamp(v, 0, 255));
}

void setPixel(std::vector<unsigned char>& buffer, int width, int x, int y,
              int r, int g, int b, int a = 255)
{
    if (x < 0 || x >= width || y < 0 || y >= width) return;
    int idx = (y * width + x) * 4;
    buffer[idx + 0] = clampU8(r);
    buffer[idx + 1] = clampU8(g);
    buffer[idx + 2] = clampU8(b);
    buffer[idx + 3] = clampU8(a);
}

std::unique_ptr<Texture> uploadRGBA(const std::vector<unsigned char>& data, int size)
{
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

// ============================================================================
// BIND TEXTURES (Moroccan Desert Outpost)
// ============================================================================

std::unique_ptr<Texture> createBindSandFloor(int size)
{
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            // Seamless wind-blown desert ripples + fine quartz/pebble grain
            float u = static_cast<float>(x) / size * 2.0f * static_cast<float>(M_PI);
            float v = static_cast<float>(y) / size * 2.0f * static_cast<float>(M_PI);
            float ripple1 = std::sin(v * 6.0f + std::sin(u * 2.0f) * 0.9f);
            float ripple2 = std::sin(v * 12.0f - u * 3.0f) * 0.35f;
            int wave = static_cast<int>((ripple1 + ripple2) * 11.0f);
            int n = grain(x, y, 9, 101u);

            // Occasional small desert pebble
            bool pebble = (hash2D(x / 3, y / 3, 777u) % 67u) == 0u;
            int pb = pebble ? -22 : 0;

            setPixel(data, size, x, y,
                     218 + wave + n + pb,
                     184 + wave + n + pb,
                     132 + (wave * 2) / 3 + n / 2 + pb);
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createBindMosaicFloor(int size)
{
    // Intricate geometric Moroccan zellige tilework (cream, turquoise, terracotta & ochre stars)
    std::vector<unsigned char> data(size * size * 4);
    int cell = 64;
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int lx = x % cell;
            int ly = y % cell;
            float cx = lx - cell * 0.5f + 0.5f;
            float cy = ly - cell * 0.5f + 0.5f;
            float ax = std::abs(cx);
            float ay = std::abs(cy);

            // Outer grout border
            bool outerGrout = (lx < 2 || ly < 2 || lx >= cell - 1 || ly >= cell - 1);
            // 8-point geometric star math: union of axis-aligned square & 45-deg rotated square
            float s1 = std::max(ax, ay);
            float s2 = (ax + ay) * 0.70710678f;
            float starDist = std::min(s1, s2);
            float starRing = std::abs(starDist - 16.5f);
            float innerDiamond = ax + ay;

            int n = grain(x, y, 6, 202u);

            if (outerGrout || starRing < 1.6f)
            {
                // Warm limestone mortar line
                setPixel(data, size, x, y, 128 + n, 112 + n, 92 + n);
            }
            else if (innerDiamond < 11.0f)
            {
                // Center ochre/gold diamond rosette
                setPixel(data, size, x, y, 214 + n, 162 + n, 68 + n);
            }
            else if (starDist < 16.5f)
            {
                // Iconic Moroccan turquoise-teal zellige star glaze
                setPixel(data, size, x, y, 28 + n, 148 + n, 146 + n);
            }
            else if (ax > 23.0f && ay > 23.0f)
            {
                // Corner terracotta accent diamond
                setPixel(data, size, x, y, 182 + n, 94 + n, 62 + n);
            }
            else
            {
                // Warm sand-ivory limestone field
                setPixel(data, size, x, y, 224 + n, 208 + n, 178 + n);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createBindMetalFloor(int size)
{
    // Brushed steel industrial lab / Showers / Teleporter floor plate with tread ribs
    std::vector<unsigned char> data(size * size * 4);
    int plate = 64;
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int lx = x % plate;
            int ly = y % plate;
            bool seam = (lx < 2 || ly < 2);
            bool bevelHi = (lx == 2 || ly == 2);
            int n = grain(x, y, 6, 303u);

            // Diamond tread pattern inside plate
            int tx = lx % 16;
            int ty = ly % 16;
            bool treadA = (std::abs(tx - ty) <= 1 && tx >= 4 && tx <= 11);
            bool treadB = (std::abs(tx - (15 - ty)) <= 1 && tx >= 4 && tx <= 11);
            bool tread = ((lx / 16 + ly / 16) % 2 == 0) ? treadA : treadB;

            // Subtle teal-steel industrial finish
            if (seam)
                setPixel(data, size, x, y, 34, 40, 46);
            else if (bevelHi)
                setPixel(data, size, x, y, 128 + n, 138 + n, 146 + n);
            else if (ly >= plate - 8 && ((x + y) / 10) % 2 == 0)
                setPixel(data, size, x, y, 205 + n, 165 + n, 38 + n); // Hazard caution strip
            else if (tread)
                setPixel(data, size, x, y, 112 + n, 122 + n, 130 + n);
            else
                setPixel(data, size, x, y, 82 + n, 92 + n, 102 + n);
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createBindSandstoneWall(int size)
{
    // Warm Moroccan sandstone blocks with lower geometric dado band & beveled courses
    std::vector<unsigned char> data(size * size * 4);
    int brickH = 32;
    int brickW = 64;

    for (int y = 0; y < size; ++y)
    {
        int row = y / brickH;
        int shift = (row % 2) * (brickW / 2);

        for (int x = 0; x < size; ++x)
        {
            int bx = (x + shift) % brickW;
            int by = y % brickH;
            int n = grain(x, y, 10, 404u);

            // Decorative carved geometric frieze along row 1
            if (row == 1)
            {
                int gx = x % 32;
                bool motif = (std::abs(gx - 16) + std::abs(by - 16)) < 11 &&
                             (std::abs(gx - 16) + std::abs(by - 16)) > 6;
                if (by < 3 || by >= brickH - 2)
                    setPixel(data, size, x, y, 135, 108, 78);
                else if (motif)
                    setPixel(data, size, x, y, 42 + n / 2, 138 + n / 2, 136 + n / 2);
                else
                    setPixel(data, size, x, y, 204 + n, 164 + n, 116 + n);
                continue;
            }

            int blockTone = static_cast<int>(hash2D(row, (x + shift) / brickW, 405u) % 22u) - 11;
            bool mortar = (by < 3) || (bx < 3);
            bool topHighlight = (by == 3 || bx == 3);

            if (mortar)
            {
                setPixel(data, size, x, y, 146 + n / 2, 120 + n / 2, 88 + n / 2);
            }
            else
            {
                int boost = topHighlight ? 16 : 0;
                setPixel(data, size, x, y,
                         216 + blockTone + n + boost,
                         176 + blockTone + n + boost,
                         124 + blockTone / 2 + n / 2 + boost);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createBindAdobeWall(int size)
{
    // Sun-bleached terracotta-cream stucco plaster with dark cedar timber tie-beams
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int n = grain(x, y, 8, 505u);
            float wave = std::sin(x * 0.08f) * std::cos(y * 0.09f) * 7.0f;
            int w = static_cast<int>(wave);

            // Horizontal cedar timber tie-beams & lower terracotta dado
            bool timberBeam = (y >= 116 && y < 130) || (y >= 242);
            if (timberBeam)
            {
                int woodGrain = static_cast<int>(std::sin(y * 1.1f + x * 0.05f) * 8.0f);
                setPixel(data, size, x, y, 88 + woodGrain + n / 2, 56 + woodGrain / 2, 34 + n / 3);
            }
            else if (y < 44)
            {
                // Warm terracotta lower wainscot
                setPixel(data, size, x, y, 188 + w + n, 108 + w / 2 + n, 76 + n / 2);
            }
            else
            {
                // Sun-warmed desert cream stucco
                setPixel(data, size, x, y, 232 + w + n, 212 + w + n, 182 + w / 2 + n);
            }
        }
    }
    return uploadRGBA(data, size);
}

// ============================================================================
// HAVEN TEXTURES (Highland Monastery & Pagoda Gardens)
// ============================================================================

std::unique_ptr<Texture> createHavenSlateFloor(int size)
{
    // Himalayan dark blue-grey cut slate flagstones with crisp bevels
    std::vector<unsigned char> data(size * size * 4);
    int tileH = 64;
    int tileW = 64;

    for (int y = 0; y < size; ++y)
    {
        int row = y / tileH;
        int shift = (row % 2) * (tileW / 2);
        for (int x = 0; x < size; ++x)
        {
            int lx = (x + shift) % tileW;
            int ly = y % tileH;
            int n = grain(x, y, 8, 606u);
            int slabShift = static_cast<int>(hash2D((x + shift) / tileW, row, 607u) % 20u) - 10;

            bool mortar = (lx < 3 || ly < 3);
            bool bevel = (lx == 3 || ly == 3);

            if (mortar)
            {
                setPixel(data, size, x, y, 48 + n / 2, 54 + n / 2, 60 + n / 2);
            }
            else
            {
                int hi = bevel ? 14 : 0;
                int base = 98 + slabShift + n + hi;
                setPixel(data, size, x, y, base - 4, base + 4, base + 14);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createHavenGrassFloor(int size)
{
    // Lush monastery garden turf & clover with embedded stone stepping-slab border
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int n = grain(x, y, 12, 707u);
            int blade = ((x * 7 + y * 13) % 11) - 5;
            float patch = std::sin(x * 0.049f) * std::cos(y * 0.049f);

            // Center stepping stone medallion in each 128x128 quadrant
            int qx = (x % 128) - 64;
            int qy = (y % 128) - 64;
            float stoneDist = std::max(std::abs(qx) * 0.85f, std::abs(qy) * 1.15f);

            if (stoneDist < 22.0f)
            {
                int sn = grain(x, y, 7, 708u);
                int edge = (stoneDist > 19.0f) ? -18 : 0;
                setPixel(data, size, x, y, 122 + sn + edge, 126 + sn + edge, 132 + sn + edge);
            }
            else
            {
                int gShift = static_cast<int>(patch * 16.0f);
                setPixel(data, size, x, y,
                         52 + gShift / 2 + n / 2,
                         126 + gShift + blade + n,
                         56 + gShift / 3 + n / 2);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createHavenWoodFloor(int size)
{
    // Rich crimson-cedar lacquered monastery pavilion planks
    std::vector<unsigned char> data(size * size * 4);
    int plankW = 32;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int col = x / plankW;
            int lx = x % plankW;
            int endOffset = (col % 2) * 128;
            int ly = (y + endOffset) % 256;

            bool seam = (lx < 2) || (ly < 2);
            int plankTone = static_cast<int>(hash2D(col, (y + endOffset) / 256, 808u) % 16u) - 8;
            int grainWave = static_cast<int>(std::sin(y * 0.22f + std::sin(x * 0.35f) * 1.6f) * 10.0f);
            int n = grain(x, y, 5, 809u);

            if (seam)
            {
                setPixel(data, size, x, y, 36, 20, 14);
            }
            else
            {
                setPixel(data, size, x, y,
                         132 + plankTone + grainWave + n,
                         66 + plankTone / 2 + grainWave / 2 + n / 2,
                         42 + plankTone / 3 + grainWave / 3);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createHavenMonasteryWall(int size)
{
    // Iconic Bhutanese/Himalayan monastery wall:
    // Dark ashlar stone plinth (bottom) + crisp whitewashed plaster + bold crimson-red upper frieze & gold trim!
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int n = grain(x, y, 7, 901u);

            if (y < 42)
            {
                // Dark carved granite base plinth
                bool seam = (y >= 39) || ((x % 64) < 2) || ((y % 20) < 2);
                int v = seam ? 48 : (92 + n);
                setPixel(data, size, x, y, v, v + 3, v + 8);
            }
            else if (y >= 196 && y < 204)
            {
                // Gold-ochre architectural band beneath crimson frieze
                setPixel(data, size, x, y, 212 + n, 168 + n, 64 + n / 2);
            }
            else if (y >= 204 && y < 244)
            {
                // Traditional Himalayan monastery deep crimson-red upper band (khemar)
                bool timberDentil = (y >= 236) && ((x % 16) < 8);
                if (timberDentil)
                    setPixel(data, size, x, y, 64 + n / 2, 38 + n / 2, 28 + n / 2);
                else
                    setPixel(data, size, x, y, 158 + n, 38 + n / 2, 36 + n / 2);
            }
            else if (y >= 244)
            {
                // Dark cedar eaves beam
                setPixel(data, size, x, y, 58 + n / 2, 36 + n / 2, 26 + n / 2);
            }
            else
            {
                // Clean whitewashed lime plaster with subtle vertical timber pilasters every 128px
                bool pilaster = (x % 128) < 10;
                if (pilaster)
                {
                    setPixel(data, size, x, y, 92 + n / 2, 48 + n / 2, 34 + n / 2);
                }
                else
                {
                    int plasterWave = static_cast<int>(std::sin(x * 0.07f + y * 0.05f) * 4.0f);
                    int v = 228 + plasterWave + n;
                    setPixel(data, size, x, y, v, v - 2, v - 6);
                }
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createHavenStoneWall(int size)
{
    // Aged mountain ashlar stone masonry with subtle highland moss in lower mortar joints
    std::vector<unsigned char> data(size * size * 4);
    int brickH = 32;
    int brickW = 64;

    for (int y = 0; y < size; ++y)
    {
        int row = y / brickH;
        int shift = (row % 2) * (brickW / 2);

        for (int x = 0; x < size; ++x)
        {
            int bx = (x + shift) % brickW;
            int by = y % brickH;
            bool mortar = (by < 3 || bx < 3);
            int n = grain(x, y, 11, 902u);
            int blockTone = static_cast<int>(hash2D(row, (x + shift) / brickW, 903u) % 28u) - 14;

            if (mortar)
            {
                bool mossy = (y < 96) && ((hash2D(x / 2, y / 2, 904u) % 3u) == 0u);
                if (mossy)
                    setPixel(data, size, x, y, 52, 88, 50);
                else
                    setPixel(data, size, x, y, 56, 60, 66);
            }
            else
            {
                int v = 126 + blockTone + n + ((by == 3) ? 12 : 0);
                setPixel(data, size, x, y, v - 4, v, v + 6);
            }
        }
    }
    return uploadRGBA(data, size);
}

// ============================================================================
// ASCENT TEXTURES (Floating Venetian Piazza & Palazzo)
// ============================================================================

std::unique_ptr<Texture> createAscentCobbleFloor(int size)
{
    // Italian sampietrini arched-fan porphyry piazza cobblestones
    std::vector<unsigned char> data(size * size * 4);
    int fanW = 64;
    int ringStep = 16;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int rowFan = y / 32;
            int shift = (rowFan % 2) * (fanW / 2);
            float fx = static_cast<float>((x + shift) % fanW) - fanW * 0.5f;
            float fy = static_cast<float>(y % 32) + 14.0f;

            float r = std::sqrt(fx * fx + fy * fy);
            float ang = std::atan2(fy, fx) * 14.0f;

            float rFrac = std::fmod(r, static_cast<float>(ringStep));
            float aFrac = std::fmod(std::abs(ang), 1.0f);

            bool seam = (rFrac < 2.1f) || (aFrac < 0.14f);
            int stoneId = static_cast<int>(r / ringStep) * 31 + static_cast<int>(ang);
            int tone = static_cast<int>(hash2D(stoneId, rowFan, 1001u) % 24u) - 12;
            int n = grain(x, y, 7, 1002u);

            if (seam)
            {
                setPixel(data, size, x, y, 68 + n / 2, 66 + n / 2, 70 + n / 2);
            }
            else
            {
                int v = 148 + tone + n;
                // Warm grey-lavender Italian porphyry tint
                setPixel(data, size, x, y, v + 4, v, v + 6);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createAscentMarbleFloor(int size)
{
    // Venetian palazzo checkered Istrian cream & Rosso Verona terracotta marble tiles
    std::vector<unsigned char> data(size * size * 4);
    int tile = 64;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int tx = x / tile;
            int ty = y / tile;
            int lx = x % tile;
            int ly = y % tile;

            bool grout = (lx < 2 || ly < 2);
            bool checker = ((tx + ty) % 2) == 0;
            float vein = std::sin((x + y) * 0.09f + std::sin(x * 0.05f - y * 0.07f) * 2.5f);
            int v = static_cast<int>(vein * 9.0f);
            int n = grain(x, y, 4, 1101u);

            if (grout)
            {
                setPixel(data, size, x, y, 120, 114, 108);
            }
            else if (checker)
            {
                // Polished cream Istrian marble
                setPixel(data, size, x, y, 232 + v + n, 224 + v + n, 208 + v + n);
            }
            else
            {
                // Rosso Verona warm salmon-terracotta marble
                setPixel(data, size, x, y, 186 + v + n, 108 + v / 2 + n, 92 + v / 2 + n);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createAscentTravertineFloor(int size)
{
    // Clean pale travertine limestone slabs for Site A / Site B decks
    std::vector<unsigned char> data(size * size * 4);
    int slabW = 128;
    int slabH = 64;

    for (int y = 0; y < size; ++y)
    {
        int row = y / slabH;
        int shift = (row % 2) * (slabW / 2);
        for (int x = 0; x < size; ++x)
        {
            int lx = (x + shift) % slabW;
            int ly = y % slabH;
            bool seam = (lx < 2 || ly < 2);
            bool bevel = (lx == 2 || ly == 2);
            int streak = static_cast<int>(std::sin(y * 0.35f + x * 0.02f) * 6.0f);
            int n = grain(x, y, 5, 1201u);

            if (seam)
                setPixel(data, size, x, y, 142, 136, 126);
            else
            {
                int hi = bevel ? 12 : 0;
                setPixel(data, size, x, y, 218 + streak + n + hi, 210 + streak + n + hi, 194 + streak + n + hi);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createAscentBrickWall(int size)
{
    // Warm Venetian red-terracotta brickwork with pale Istrian limestone base wainscot & cornice
    std::vector<unsigned char> data(size * size * 4);
    int brickH = 24;
    int brickW = 52;

    for (int y = 0; y < size; ++y)
    {
        int row = y / brickH;
        int shift = (row % 2) * (brickW / 2);

        for (int x = 0; x < size; ++x)
        {
            int n = grain(x, y, 9, 1301u);

            // Istrian pale limestone base plinth & upper stringcourse
            if (y < 36 || y >= 238)
            {
                bool stoneSeam = (y == 35 || y == 238 || (x % 64) < 2);
                int sv = stoneSeam ? 145 : (214 + n / 2);
                setPixel(data, size, x, y, sv, sv - 4, sv - 10);
                continue;
            }

            int bx = (x + shift) % brickW;
            int by = y % brickH;
            bool mortar = (by < 3 || bx < 3);
            int brickTone = static_cast<int>(hash2D(row, (x + shift) / brickW, 1302u) % 26u) - 13;

            if (mortar)
            {
                setPixel(data, size, x, y, 186 + n / 2, 178 + n / 2, 166 + n / 2);
            }
            else
            {
                setPixel(data, size, x, y,
                         184 + brickTone + n,
                         94 + brickTone / 2 + n / 2,
                         74 + brickTone / 3 + n / 2);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createAscentStuccoWall(int size)
{
    // Pastel Venetian warm apricot-cream palazzo plaster with recessed molding & sage shutter trim
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int n = grain(x, y, 6, 1401u);
            int lx = x % 128;

            // Stone base & cornice
            if (y < 34 || y >= 240)
            {
                int sv = (y == 33 || y == 240) ? 148 : (216 + n / 2);
                setPixel(data, size, x, y, sv, sv - 3, sv - 8);
                continue;
            }

            // Recessed Venetian architectural panel / sage-green louvered blind accent in upper story
            bool inPanelX = (lx >= 36 && lx < 92);
            bool inPanelY = (y >= 112 && y < 214);
            bool panelFrame = (lx >= 32 && lx < 96 && y >= 108 && y < 218) && !(inPanelX && inPanelY);

            if (panelFrame)
            {
                setPixel(data, size, x, y, 224 + n / 2, 218 + n / 2, 206 + n / 2);
            }
            else if (inPanelX && inPanelY)
            {
                // Classic Venetian sage-teal louvered shutter slats
                bool slatShadow = (y % 8) < 2;
                int s = slatShadow ? -18 : 0;
                setPixel(data, size, x, y, 78 + s + n / 2, 118 + s + n / 2, 106 + s + n / 2);
            }
            else
            {
                // Warm Venetian cream-apricot stucco
                int wave = static_cast<int>(std::sin(x * 0.06f + y * 0.05f) * 5.0f);
                setPixel(data, size, x, y, 236 + wave + n, 214 + wave + n, 186 + wave / 2 + n);
            }
        }
    }
    return uploadRGBA(data, size);
}

// ============================================================================
// PROPS & TACTICAL STRUCTURES
// ============================================================================

std::unique_ptr<Texture> createRadianiteCrateTexture(int size)
{
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int border = 22;
            bool isBorder = (x < border || x >= size - border || y < border || y >= size - border);
            bool isDiagonal = (std::abs(x - y) < 8) || (std::abs(x - (size - y)) < 8);

            if (isBorder || isDiagonal)
            {
                int metal = 44 + ((x + y) % 6);
                setPixel(data, size, x, y, metal, metal + 6, metal + 12);
            }
            else
            {
                float cx = size * 0.5f;
                float cy = size * 0.5f;
                float dist = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (size * 0.5f);
                float glow = std::clamp(1.0f - dist * 0.68f, 0.0f, 1.0f);

                int hex = ((x / 16) + (y / 16)) % 2;
                float brightness = glow * (0.86f + hex * 0.14f);

                setPixel(data, size, x, y,
                         static_cast<int>(14.0f * brightness),
                         static_cast<int>(226.0f * brightness),
                         static_cast<int>(214.0f * brightness));
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createMetalCrateTexture(int size)
{
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int border = 18;
            bool isBorder = (x < border || x >= size - border || y < border || y >= size - border);
            int stripe = (x + y) / 22;
            int n = grain(x, y, 7, 1501u);

            if (isBorder)
            {
                bool rivet = ((x % 32 < 4) && (y < 10 || y > size - 10)) || ((y % 32 < 4) && (x < 10 || x > size - 10));
                int rv = rivet ? 82 : 50;
                setPixel(data, size, x, y, rv, rv + 4, rv + 8);
            }
            else if (y > size - 38 && (stripe % 2 == 0))
            {
                setPixel(data, size, x, y, 224, 182, 24);
            }
            else if (y > size - 38)
            {
                setPixel(data, size, x, y, 30, 32, 36);
            }
            else
            {
                bool rib = ((y % 28) < 4);
                int val = 108 + n + (rib ? -16 : 6);
                setPixel(data, size, x, y, val, val + 4, val + 10);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createWoodCrateTexture(int size)
{
    // Tactical wooden supply crate with diagonal brace & dark iron corner brackets
    std::vector<unsigned char> data(size * size * 4);
    int frame = 22;
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            bool cornerIron = (x < 28 && y < 28) || (x >= size - 28 && y < 28) ||
                              (x < 28 && y >= size - 28) || (x >= size - 28 && y >= size - 28);
            bool outerFrame = (x < frame || x >= size - frame || y < frame || y >= size - frame);
            bool diagBrace = std::abs(x - y) < 14;
            int n = grain(x, y, 6, 1601u);

            if (cornerIron)
            {
                setPixel(data, size, x, y, 48 + n / 2, 50 + n / 2, 54 + n / 2);
            }
            else if (outerFrame || diagBrace)
            {
                int wg = static_cast<int>(std::sin((x + y) * 0.25f) * 8.0f);
                setPixel(data, size, x, y, 164 + wg + n, 122 + wg / 2 + n, 74 + n / 2);
            }
            else
            {
                bool plankSeam = (y % 32) < 2;
                int wg = static_cast<int>(std::sin(x * 0.20f + (y / 32) * 1.7f) * 10.0f);
                if (plankSeam)
                    setPixel(data, size, x, y, 72, 48, 28);
                else
                    setPixel(data, size, x, y, 146 + wg + n, 104 + wg / 2 + n, 60 + n / 2);
            }
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createStripedCanopyTexture(int size)
{
    // Woven market / cafe awning cloth with warm terracotta & cream stripes
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int weave = ((x % 4 < 2) ^ (y % 4 < 2)) ? 6 : -6;
            int n = grain(x, y, 5, 1701u);
            bool redStripe = ((x / 32) % 2) == 0;

            if (redStripe)
                setPixel(data, size, x, y, 196 + weave + n, 68 + weave / 2 + n, 48 + weave / 2 + n);
            else
                setPixel(data, size, x, y, 238 + weave + n, 226 + weave + n, 198 + weave + n);
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createCeilingTexture(int size)
{
    // Coffered architectural interior ceiling with warm recessed panel frames
    std::vector<unsigned char> data(size * size * 4);
    int panel = 64;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            int lx = x % panel;
            int ly = y % panel;
            bool beam = (lx < 6 || ly < 6 || lx >= panel - 6 || ly >= panel - 6);
            bool innerStep = (lx == 6 || ly == 6 || lx == panel - 7 || ly == panel - 7);
            int n = grain(x, y, 5, 1801u);

            if (beam)
                setPixel(data, size, x, y, 56 + n / 2, 52 + n / 2, 48 + n / 2);
            else if (innerStep)
                setPixel(data, size, x, y, 42, 40, 38);
            else
                setPixel(data, size, x, y, 108 + n, 106 + n, 104 + n);
        }
    }
    return uploadRGBA(data, size);
}

std::unique_ptr<Texture> createSiteDecalTexture(int size, char letter)
{
    std::vector<unsigned char> data(size * size * 4, 0);
    int cx = size / 2;
    int cy = size / 2;
    int r = size * 3 / 8;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            if (std::abs(d - r) < 8.0f)
            {
                setPixel(data, size, x, y, 0, 235, 220, 235);
            }
            else if (d < r)
            {
                setPixel(data, size, x, y, 15, 25, 32, 185);
            }
        }
    }

    auto drawRect = [&](int rx, int ry, int rw, int rh) {
        for (int y = ry; y < ry + rh; ++y)
            for (int x = rx; x < rx + rw; ++x)
                setPixel(data, size, x, y, 255, 255, 255, 255);
    };

    int midX = size / 2;
    int midY = size / 2;

    if (letter == 'A')
    {
        drawRect(midX - 28, midY - 35, 12, 70);
        drawRect(midX + 16, midY - 35, 12, 70);
        drawRect(midX - 28, midY + 23, 56, 12);
        drawRect(midX - 28, midY - 5, 56, 12);
    }
    else if (letter == 'B')
    {
        drawRect(midX - 25, midY - 35, 14, 70);
        drawRect(midX - 25, midY + 23, 40, 12);
        drawRect(midX - 25, midY - 5, 36, 12);
        drawRect(midX - 25, midY - 35, 40, 12);
        drawRect(midX + 15, midY + 3, 12, 28);
        drawRect(midX + 15, midY - 30, 12, 28);
    }
    else
    {
        drawRect(midX - 25, midY - 35, 14, 70);
        drawRect(midX - 25, midY + 23, 50, 12);
        drawRect(midX - 25, midY - 35, 50, 12);
    }

    return uploadRGBA(data, size);
}

} // namespace

void TextureManager::generateAllProceduralTextures()
{
    const int S = 256;

    // Bind (3 floor materials + 2 wall materials)
    mTextures[static_cast<int>(GameTexture::BindFloorSand)]     = createBindSandFloor(S);
    mTextures[static_cast<int>(GameTexture::BindFloorMosaic)]   = createBindMosaicFloor(S);
    mTextures[static_cast<int>(GameTexture::BindFloorMetal)]    = createBindMetalFloor(S);
    mTextures[static_cast<int>(GameTexture::BindWallSandstone)] = createBindSandstoneWall(S);
    mTextures[static_cast<int>(GameTexture::BindWallAdobe)]     = createBindAdobeWall(S);

    // Haven (3 floor materials + 2 wall materials)
    mTextures[static_cast<int>(GameTexture::HavenFloorSlate)]    = createHavenSlateFloor(S);
    mTextures[static_cast<int>(GameTexture::HavenFloorGrass)]    = createHavenGrassFloor(S);
    mTextures[static_cast<int>(GameTexture::HavenFloorWood)]     = createHavenWoodFloor(S);
    mTextures[static_cast<int>(GameTexture::HavenWallMonastery)] = createHavenMonasteryWall(S);
    mTextures[static_cast<int>(GameTexture::HavenWallStone)]     = createHavenStoneWall(S);

    // Ascent (3 floor materials + 2 wall materials)
    mTextures[static_cast<int>(GameTexture::AscentFloorCobble)]     = createAscentCobbleFloor(S);
    mTextures[static_cast<int>(GameTexture::AscentFloorMarble)]     = createAscentMarbleFloor(S);
    mTextures[static_cast<int>(GameTexture::AscentFloorTravertine)] = createAscentTravertineFloor(S);
    mTextures[static_cast<int>(GameTexture::AscentWallBrick)]       = createAscentBrickWall(S);
    mTextures[static_cast<int>(GameTexture::AscentWallStucco)]      = createAscentStuccoWall(S);

    // Tactical Props & Structures
    mTextures[static_cast<int>(GameTexture::RadianiteCrate)] = createRadianiteCrateTexture(S);
    mTextures[static_cast<int>(GameTexture::MetalCrate)]     = createMetalCrateTexture(S);
    mTextures[static_cast<int>(GameTexture::WoodCrate)]      = createWoodCrateTexture(S);
    mTextures[static_cast<int>(GameTexture::StripedCanopy)]  = createStripedCanopyTexture(S);
    mTextures[static_cast<int>(GameTexture::CeilingTile)]    = createCeilingTexture(S);

    mTextures[static_cast<int>(GameTexture::SiteA_Decal)] = createSiteDecalTexture(S, 'A');
    mTextures[static_cast<int>(GameTexture::SiteB_Decal)] = createSiteDecalTexture(S, 'B');
    mTextures[static_cast<int>(GameTexture::SiteC_Decal)] = createSiteDecalTexture(S, 'C');
}
