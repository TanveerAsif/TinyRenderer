#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>


struct Pixel
{
    // ppm per pixel : RGB
    std::uint8_t r, g, b;    

    bool operator==(const Pixel&) const = default;
};



class FrameBuffer
{
    uint32_t mWidth, mHeight;
    std::vector<Pixel> mColorBuffer;
    std::vector<std::float_t> mDepthBuffer;

    uint32_t getIndex(uint32_t x, uint32_t y) const;

public:
    FrameBuffer(uint32_t width, uint32_t height);
    void clear(const Pixel& pixel, const std::float_t depth = 1.0F);
    
    void setPixel(uint32_t x, uint32_t y, const Pixel& pixel);
    Pixel getPixel(uint32_t x, uint32_t y) const;    

    void setDepth(uint32_t x, uint32_t y, const std::float_t depth);
    std::float_t getDepth(uint32_t x, uint32_t y) const;
    
    const std::vector<Pixel>& getColorBuffer() const;
    const std::vector<std::float_t>& getDepthBuffer() const;
    uint32_t getWidth() const;
    uint32_t getHeight() const;
};

 