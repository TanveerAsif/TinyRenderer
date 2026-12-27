#include "Texture.h"

#include <stdexcept>

Texture makeCheckerboard(const uint32_t width, const uint32_t height, const uint32_t cellSize, const Pixel& colorA, const Pixel& colorB)
{
    Texture texture(width, height);
    for (uint32_t y = 0; y < height; ++y)
    {
        for (uint32_t x = 0; x < width; ++x)
        {
            const bool isWhite = ((x / cellSize) + (y / cellSize)) % 2 == 0;
            texture.setTexel(x, y, isWhite ? colorA : colorB);
        }
    }
    return texture;
}


Texture::Texture(uint32_t width, uint32_t height)
    : mWidth(width), mHeight(height), mPixels(width * height)
{
    
}


Pixel Texture::getTexel(uint32_t x, uint32_t y) const
{
    if (x >= mWidth || y >= mHeight) {
        throw std::out_of_range("Texture coordinates out of range");
    }
    return mPixels[y * mWidth + x];
}

void Texture::setTexel(uint32_t x, uint32_t y, const Pixel& pixel)
{
    if (x >= mWidth || y >= mHeight) {
        throw std::out_of_range("Texture coordinates out of range");
    }
    mPixels[y * mWidth + x] = pixel;
}