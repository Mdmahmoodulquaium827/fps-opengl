#include "world/TextureGen.h"
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>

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

void setPixel(std::vector<unsigned char>& buffer, int width, int x, int y, unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255)
{
    if (x < 0 || x >= width || y < 0 || y >= width) return;
    int idx = (y * width + x) * 4;
    buffer[idx + 0] = r;
    buffer[idx + 1] = g;
    buffer[idx + 2] = b;
    buffer[idx + 3] = a;
}

std::unique_ptr<Texture> createRadianiteCrateTexture(int size)
{
    std::vector<unsigned char> data(size * size * 4);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            // Dark futuristic metal frame with glowing cyan/green Radianite crystal in center
            int border = 24;
            bool isBorder = (x < border || x >= size - border || y < border || y >= size - border);
            bool isDiagonal = (std::abs(x - y) < 8) || (std::abs(x - (size - y)) < 8);

            if (isBorder || isDiagonal)
            {
                // Gunmetal steel frame
                unsigned char metal = 45 + ((x + y) % 5);
                setPixel(data, size, x, y, metal, metal + 5, metal + 10, 255);
            }
            else
            {
                // Glowing cyan radianite core with pulse/hex grid
                float cx = size * 0.5f;
                float cy = size * 0.5f;
                float dist = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (size * 0.5f);
                float glow = std::clamp(1.0f - dist * 0.7f, 0.0f, 1.0f);

                int hex = ((x / 16) + (y / 16)) % 2;
                float brightness = glow * (0.85f + hex * 0.15f);

                unsigned char r = static_cast<unsigned char>(10.0f * brightness);
                unsigned char g = static_cast<unsigned char>(220.0f * brightness);
                unsigned char b = static_cast<unsigned char>(210.0f * brightness);
                setPixel(data, size, x, y, r, g, b, 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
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
            int stripe = (x + y) / 24;

            if (isBorder)
            {
                setPixel(data, size, x, y, 50, 52, 55, 255);
            }
            else if (y > size - 40 && (stripe % 2 == 0))
            {
                // Caution stripes (yellow)
                setPixel(data, size, x, y, 220, 180, 20, 255);
            }
            else if (y > size - 40)
            {
                // Caution stripes (black)
                setPixel(data, size, x, y, 30, 30, 30, 255);
            }
            else
            {
                // Industrial plate
                int noise = ((x * 17 + y * 23) % 15) - 7;
                unsigned char val = static_cast<unsigned char>(std::clamp(110 + noise, 0, 255));
                setPixel(data, size, x, y, val, val + 2, val + 5, 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createSandstoneWallTexture(int size)
{
    // Bind Moroccan Sandstone brick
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
            bool mortar = (y % brickH < 3) || (bx < 3);

            if (mortar)
            {
                setPixel(data, size, x, y, 160, 135, 105, 255);
            }
            else
            {
                int noise = ((x * 11 + y * 19) % 24) - 12;
                int r = std::clamp(210 + noise, 0, 255);
                int g = std::clamp(175 + noise, 0, 255);
                int b = std::clamp(130 + noise / 2, 0, 255);
                setPixel(data, size, x, y, static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b), 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createSandFloorTexture(int size)
{
    std::vector<unsigned char> data(size * size * 4);
    int tileSize = 64;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            bool grout = (x % tileSize < 2) || (y % tileSize < 2);
            if (grout)
            {
                setPixel(data, size, x, y, 140, 120, 95, 255);
            }
            else
            {
                int noise = ((x * 7 + y * 13) % 20) - 10;
                int wave = static_cast<int>(std::sin(x * 0.1f + y * 0.05f) * 8);
                int r = std::clamp(195 + noise + wave, 0, 255);
                int g = std::clamp(165 + noise + wave, 0, 255);
                int b = std::clamp(120 + noise / 2, 0, 255);
                setPixel(data, size, x, y, static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b), 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createMonasteryStoneTexture(int size)
{
    // Haven monastery grey stone
    std::vector<unsigned char> data(size * size * 4);
    int brickH = 40;
    int brickW = 80;

    for (int y = 0; y < size; ++y)
    {
        int row = y / brickH;
        int shift = (row % 2) * (brickW / 2);

        for (int x = 0; x < size; ++x)
        {
            int bx = (x + shift) % brickW;
            bool mortar = (y % brickH < 3) || (bx < 3);

            if (mortar)
            {
                setPixel(data, size, x, y, 60, 62, 65, 255);
            }
            else
            {
                int noise = ((x * 13 + y * 29) % 30) - 15;
                int moss = ((x + y * 2) % 40 == 0) ? 15 : 0;
                int val = std::clamp(120 + noise, 0, 255);
                setPixel(data, size, x, y, static_cast<unsigned char>(val - moss / 2),
                                            static_cast<unsigned char>(val + moss),
                                            static_cast<unsigned char>(val - moss / 2), 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createWoodPlankTexture(int size)
{
    // Haven dark cedar / Asian pagoda wood
    std::vector<unsigned char> data(size * size * 4);
    int plankW = 48;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            bool seam = (x % plankW < 2);
            if (seam)
            {
                setPixel(data, size, x, y, 40, 25, 15, 255);
            }
            else
            {
                int grain = static_cast<int>(std::sin(y * 0.25f + (x % plankW) * 0.05f) * 12);
                int noise = ((x * 5 + y * 17) % 15) - 7;
                int r = std::clamp(105 + grain + noise, 0, 255);
                int g = std::clamp(65 + grain / 2 + noise / 2, 0, 255);
                int b = std::clamp(35 + grain / 3, 0, 255);
                setPixel(data, size, x, y, static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b), 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createVenetianBrickTexture(int size)
{
    // Ascent Venetian brick / stucco
    std::vector<unsigned char> data(size * size * 4);
    int brickH = 28;
    int brickW = 56;

    for (int y = 0; y < size; ++y)
    {
        int row = y / brickH;
        int shift = (row % 2) * (brickW / 2);

        for (int x = 0; x < size; ++x)
        {
            int bx = (x + shift) % brickW;
            bool mortar = (y % brickH < 2) || (bx < 2);

            if (mortar)
            {
                setPixel(data, size, x, y, 175, 170, 160, 255);
            }
            else
            {
                int noise = ((x * 9 + y * 23) % 25) - 12;
                int r = std::clamp(175 + noise, 0, 255);
                int g = std::clamp(95 + noise / 2, 0, 255);
                int b = std::clamp(75 + noise / 3, 0, 255);
                setPixel(data, size, x, y, static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b), 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createCobblestoneTexture(int size)
{
    // Ascent cobblestone courtyard
    std::vector<unsigned char> data(size * size * 4);
    int step = 32;

    for (int y = 0; y < size; ++y)
    {
        int row = y / step;
        int shift = (row % 2) * (step / 2);

        for (int x = 0; x < size; ++x)
        {
            int cx = ((x + shift) % step) - step / 2;
            int cy = (y % step) - step / 2;
            float dist = std::sqrt(cx * cx + cy * cy) / (step * 0.5f);

            if (dist > 0.85f)
            {
                setPixel(data, size, x, y, 50, 50, 55, 255);
            }
            else
            {
                int noise = ((x * 19 + y * 13) % 20) - 10;
                int val = std::clamp(130 + noise - static_cast<int>(dist * 25), 0, 255);
                setPixel(data, size, x, y, static_cast<unsigned char>(val), static_cast<unsigned char>(val), static_cast<unsigned char>(val + 6), 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createSiteDecalTexture(int size, char letter)
{
    std::vector<unsigned char> data(size * size * 4, 0); // Transparent base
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
                // Circular outer ring (bright cyan)
                setPixel(data, size, x, y, 0, 230, 215, 230);
            }
            else if (d < r)
            {
                // Semi-transparent background
                setPixel(data, size, x, y, 15, 25, 30, 180);
            }
        }
    }

    // Draw bold letter in center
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
    else // 'C'
    {
        drawRect(midX - 25, midY - 35, 14, 70);
        drawRect(midX - 25, midY + 23, 50, 12);
        drawRect(midX - 25, midY - 35, 50, 12);
    }

    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

std::unique_ptr<Texture> createCeilingTexture(int size)
{
    std::vector<unsigned char> data(size * size * 4);
    int panel = 64;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            bool seam = (x % panel < 3) || (y % panel < 3);
            if (seam)
            {
                setPixel(data, size, x, y, 35, 38, 42, 255);
            }
            else
            {
                int noise = ((x * 11 + y * 13) % 10) - 5;
                unsigned char val = static_cast<unsigned char>(std::clamp(65 + noise, 0, 255));
                setPixel(data, size, x, y, val, val, val + 4, 255);
            }
        }
    }
    auto tex = std::make_unique<Texture>();
    tex->loadFromMemory(data.data(), size, size, 4, true);
    return tex;
}

} // namespace

void TextureManager::generateAllProceduralTextures()
{
    const int S = 256;

    mTextures[static_cast<int>(GameTexture::BindWall)] = createSandstoneWallTexture(S);
    mTextures[static_cast<int>(GameTexture::BindFloor)] = createSandFloorTexture(S);
    mTextures[static_cast<int>(GameTexture::BindTrim)] = createMonasteryStoneTexture(S);

    mTextures[static_cast<int>(GameTexture::HavenWall)] = createMonasteryStoneTexture(S);
    mTextures[static_cast<int>(GameTexture::HavenFloor)] = createCobblestoneTexture(S);
    mTextures[static_cast<int>(GameTexture::HavenWood)] = createWoodPlankTexture(S);

    mTextures[static_cast<int>(GameTexture::AscentWall)] = createVenetianBrickTexture(S);
    mTextures[static_cast<int>(GameTexture::AscentFloor)] = createCobblestoneTexture(S);
    mTextures[static_cast<int>(GameTexture::AscentPlaster)] = createSandstoneWallTexture(S);

    mTextures[static_cast<int>(GameTexture::RadianiteCrate)] = createRadianiteCrateTexture(S);
    mTextures[static_cast<int>(GameTexture::MetalCrate)] = createMetalCrateTexture(S);
    mTextures[static_cast<int>(GameTexture::CeilingTile)] = createCeilingTexture(S);

    mTextures[static_cast<int>(GameTexture::SiteA_Decal)] = createSiteDecalTexture(S, 'A');
    mTextures[static_cast<int>(GameTexture::SiteB_Decal)] = createSiteDecalTexture(S, 'B');
    mTextures[static_cast<int>(GameTexture::SiteC_Decal)] = createSiteDecalTexture(S, 'C');
}
