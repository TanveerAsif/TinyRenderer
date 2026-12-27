#pragma once
#include "FrameBuffer.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <print>

inline bool write(const char* filePath, const FrameBuffer& frameBuffer)
{
    FILE* file = std::fopen(filePath, "wb");
    if (!file)
    {
        std::println(stderr, "Failed to open {} for writing.", filePath);
        return false;
    }

    const uint32_t width = frameBuffer.getWidth();
    const uint32_t height = frameBuffer.getHeight();
    std::fprintf(file, "P6\n%u %u\n255\n", width, height);

    for (uint32_t r{height}; r > 0; r--)
    {
        for (uint32_t c{0}; c < width; ++c)
        {
            const auto& pixel = frameBuffer.getColorBuffer()[(r - 1) * width + c];
            std::fputc(pixel.r, file);
            std::fputc(pixel.g, file);
            std::fputc(pixel.b, file);
        }
    }

    std::fclose(file);
    std::println("Color buffer: Wrote {}", filePath);
    return true;
}

inline bool writeDepthBuffer(const char* filePath, const FrameBuffer& frameBuffer)
{
    FILE* file = std::fopen(filePath, "wb");
    if (!file)
    {
        std::println(stderr, "Failed to open {} for writing.", filePath);
        return false;
    }

    const uint32_t width = frameBuffer.getWidth();
    const uint32_t height = frameBuffer.getHeight();
    std::fprintf(file, "P6\n%u %u\n255\n", width, height);
    const auto& depthBuffer = frameBuffer.getDepthBuffer();
    const auto [minDepth, maxDepth] = std::minmax_element(depthBuffer.begin(), depthBuffer.end());
    const float depthRange = *maxDepth - *minDepth;

    for (uint32_t r{height}; r > 0; r--)
    {
        for (uint32_t c{0}; c < width; ++c)
        {
            const float depth = depthBuffer[(r - 1) * width + c];
            const uint8_t value = depthRange > 0.0F
                ? static_cast<uint8_t>(255.0F * (depth - *minDepth) / depthRange)
                : 0;
            std::fputc(value, file);
            std::fputc(value, file);
            std::fputc(value, file);
        }
    }

    std::fclose(file);
    std::println("Depth buffer: Wrote {}", filePath);
    return true;
}