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
    std::vector<Pixel> mImage;

public:
    FrameBuffer(uint32_t width, uint32_t height);
    void clear(const Pixel& pixel);
    void setPixel(uint32_t x, uint32_t y, const Pixel& pixel);
    
    const std::vector<Pixel>& getImage() const;
    uint32_t getWidth() const;
    uint32_t getHeight() const;
};

 