#pragma once
#include "FrameBuffer.h"
#include "Geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdint>


inline void drawTriangle(FrameBuffer& frameBuffer, const Vec2& v1, const Vec2& v2, const Vec2& v3, const Pixel& color)
{
    // const std::float_t distance = edgeFunction(v1, v2, v3);
    // const std::float_t length = std::sqrt((v2.x - v1.x) * (v2.x - v1.x) + (v2.y - v1.y) * (v2.y - v1.y));
    // const std::float_t area = 0.5F * distance * length;
    const std::float_t area = edgeFunction(v1, v2, v3);
    
    if (area == 0.0F)
    {
        return;
    }

    const std::float_t minX = std::min({v1.x, v2.x, v3.x});
    const std::float_t maxX = std::max({v1.x, v2.x, v3.x});
    const std::float_t minY = std::min({v1.y, v2.y, v3.y});
    const std::float_t maxY = std::max({v1.y, v2.y, v3.y});
    const int32_t xMin = std::max(0, static_cast<int32_t>(std::floor(minX)));
    const int32_t xMax = std::min(static_cast<int32_t>(frameBuffer.getWidth()) - 1, static_cast<int32_t>(std::floor(maxX)));
    const int32_t yMin = std::max(0, static_cast<int32_t>(std::floor(minY)));
    const int32_t yMax = std::min(static_cast<int32_t>(frameBuffer.getHeight()) - 1, static_cast<int32_t>(std::floor(maxY)));

    for (int32_t y = yMin; y <= yMax; ++y)
    {
        for (int32_t x = xMin; x <= xMax; ++x)
        {
            const Vec2 p{static_cast<std::float_t>(x) + 0.5F, static_cast<std::float_t>(y) + 0.5F};
            const std::float_t e1 = edgeFunction(v1, v2, p);
            const std::float_t e2 = edgeFunction(v2, v3, p);
            const std::float_t e3 = edgeFunction(v3, v1, p);
            if ((area > 0.0F && e1 >= 0.0F && e2 >= 0.0F && e3 >= 0.0F) ||
                (area < 0.0F && e1 <= 0.0F && e2 <= 0.0F && e3 <= 0.0F))
            {
                frameBuffer.setPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y), color);
            }
        }
    }
}