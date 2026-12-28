#pragma once

#include "FrameBuffer.h"

class Texture
{

    uint32_t mWidth;
    uint32_t mHeight;
    std::vector<Pixel> mPixels;

public:    
    Texture(uint32_t width, uint32_t height);
   

    Pixel getTexel(uint32_t x, uint32_t y) const;
    void setTexel(uint32_t x, uint32_t y, const Pixel& pixel);
    
    uint32_t getWidth() const { return mWidth; }
    uint32_t getHeight() const { return mHeight; }

    const std::vector<Pixel>& getImage() const { return mPixels; }
};

Texture makeCheckerboard(const uint32_t width, const uint32_t height, const uint32_t cellSize, const Pixel& colorA, const Pixel& colorB);