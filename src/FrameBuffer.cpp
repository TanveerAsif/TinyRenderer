#include "FrameBuffer.h"
#include <print>


FrameBuffer::FrameBuffer(uint32_t width, uint32_t height)
    : mWidth(width), mHeight(height), mImage(width * height)
{    
    
    Pixel clearColor{0u, 0u, 0u};
    for (uint32_t r{0}; r < height; ++r) {
        for (uint32_t c{0}; c < width; ++c) {               
            setPixel(c, r, clearColor);
        }
    }

    std::println("Frame buffer created: {}x{} with background color ({}, {}, {})", width, height, clearColor.r, clearColor.g, clearColor.b);
}

void FrameBuffer::setPixel(uint32_t x, uint32_t y, const Pixel& pixel)
{
    if (x >= mWidth || y >= mHeight)
        return;
    mImage[y * mWidth + x] = pixel;
}

const std::vector<Pixel>& FrameBuffer::getImage() const
{
    return mImage;
}

uint32_t FrameBuffer::getWidth() const
{
    return mWidth;
}

uint32_t FrameBuffer::getHeight() const
{
    return mHeight;
}

void FrameBuffer::clear(const Pixel& pixel)
{
    std::fill(mImage.begin(), mImage.end(), pixel);
}