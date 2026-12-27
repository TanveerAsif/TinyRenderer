#pragma once
#include "Texture.h"

#include <cmath>



inline Pixel sampleNearest(const Texture& texture, float_t u, float_t v)
{
    const int32_t x = static_cast<int32_t>(std::floor(u * static_cast<float_t>(texture.getWidth())));
    const int32_t y = static_cast<int32_t>(std::floor(v * static_cast<float_t>(texture.getHeight())));
    
    const uint32_t clampedX = static_cast<uint32_t>(std::clamp(x, 0, static_cast<int32_t>(texture.getWidth()) - 1));
    const uint32_t clampedY = static_cast<uint32_t>(std::clamp(y, 0, static_cast<int32_t>(texture.getHeight()) - 1));
    return texture.getTexel(clampedX, clampedY);
}