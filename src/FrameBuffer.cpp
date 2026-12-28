#include "FrameBuffer.h"
#include <print>


FrameBuffer::FrameBuffer(uint32_t width, uint32_t height)
    : mWidth(width), mHeight(height), mColorBuffer(width * height), mDepthBuffer(width * height, 1.0F)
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
    mColorBuffer[getIndex(x, y)] = pixel;
}

const std::vector<Pixel>& FrameBuffer::getColorBuffer() const
{
    return mColorBuffer;
}

const std::vector<float_t>& FrameBuffer::getDepthBuffer() const
{
    return mDepthBuffer;
}


uint32_t FrameBuffer::getWidth() const
{
    return mWidth;
}

uint32_t FrameBuffer::getHeight() const
{
    return mHeight;
}

void FrameBuffer::clear(const Pixel& pixel, const float_t depth)
{
    std::fill(mColorBuffer.begin(), mColorBuffer.end(), pixel);
    std::fill(mDepthBuffer.begin(), mDepthBuffer.end(), depth);
}

void FrameBuffer::setDepth(uint32_t x, uint32_t y, const float_t depth)
{
    if (x >= mWidth || y >= mHeight)
        return;        
    mDepthBuffer[getIndex(x, y)] = depth;
}

float_t FrameBuffer::getDepth(uint32_t x, uint32_t y) const
{
    if (x >= mWidth || y >= mHeight)
        return 1.0F;
    return mDepthBuffer[getIndex(x, y)];
}

uint32_t FrameBuffer::getIndex(uint32_t x, uint32_t y) const
{
    return y * mWidth + x;
}   


Pixel FrameBuffer::getPixel(uint32_t x, uint32_t y) const
{
    if (x >= mWidth || y >= mHeight)
        return Pixel{0u, 0u, 0u};
    return mColorBuffer[getIndex(x, y)];
}