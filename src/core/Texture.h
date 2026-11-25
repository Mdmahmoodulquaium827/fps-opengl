#pragma once

#include <glad/glad.h>
#include <string>
#include <vector>

class Texture
{
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    bool loadFromFile(const std::string& filepath, bool flipVertically = true);
    bool loadFromMemory(const unsigned char* data, int width, int height, int channels = 4, bool generateMips = true);

    void bind(unsigned int unit = 0) const;
    void unbind(unsigned int unit = 0) const;

    GLuint id() const { return mTextureId; }
    int getWidth() const { return mWidth; }
    int getHeight() const { return mHeight; }

private:
    GLuint mTextureId = 0;
    int mWidth = 0;
    int mHeight = 0;
};
