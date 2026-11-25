#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "core/Texture.h"
#include <iostream>

Texture::~Texture()
{
    if (mTextureId != 0)
    {
        glDeleteTextures(1, &mTextureId);
        mTextureId = 0;
    }
}

Texture::Texture(Texture&& other) noexcept
    : mTextureId(other.mTextureId), mWidth(other.mWidth), mHeight(other.mHeight)
{
    other.mTextureId = 0;
    other.mWidth = 0;
    other.mHeight = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this != &other)
    {
        if (mTextureId != 0)
            glDeleteTextures(1, &mTextureId);

        mTextureId = other.mTextureId;
        mWidth = other.mWidth;
        mHeight = other.mHeight;

        other.mTextureId = 0;
        other.mWidth = 0;
        other.mHeight = 0;
    }
    return *this;
}

bool Texture::loadFromFile(const std::string& filepath, bool flipVertically)
{
    stbi_set_flip_vertically_on_load(flipVertically ? 1 : 0);

    int channels = 0;
    unsigned char* data = stbi_load(filepath.c_str(), &mWidth, &mHeight, &channels, 4);
    if (!data)
    {
        std::cerr << "[Texture] Failed to load image: " << filepath << " (" << stbi_failure_reason() << ")\n";
        return false;
    }

    bool success = loadFromMemory(data, mWidth, mHeight, 4, true);
    stbi_image_free(data);
    return success;
}

bool Texture::loadFromMemory(const unsigned char* data, int width, int height, int channels, bool generateMips)
{
    if (mTextureId != 0)
    {
        glDeleteTextures(1, &mTextureId);
        mTextureId = 0;
    }

    mWidth = width;
    mHeight = height;

    glGenTextures(1, &mTextureId);
    glBindTexture(GL_TEXTURE_2D, mTextureId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, generateMips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;
    GLint internalFormat = (channels == 4) ? GL_RGBA8 : GL_RGB8;

    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);

    if (generateMips)
    {
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}

void Texture::bind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, mTextureId);
}

void Texture::unbind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, 0);
}
