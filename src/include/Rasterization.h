#pragma once
#include "FrameBuffer.h"
#include "Geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdint>



inline bool isTopLeft(int32_t ax, int32_t ay, int32_t bx, int32_t by)
{
    /* Triangle with a flat bottom

    Vertices (0,0) → (4,0) → (2,3), counter-clockwise:
        (2,3)
          /  \
         /    \
        /      \
   (0,0) ──→──→ (4,0)       bottom edge: walk from x=0 to x=4
                             dx = 4 − 0 = +4  → dx > 0 → BOTTOM


    Triangle with a flat top

    Vertices (0,3) → (2,0) → (4,3), counter-clockwise:

   (0,3) ←──←── (4,3)       top edge: walk from x=4 to x=0
        \      /             dx = 0 − 4 = −4  → dx < 0 → TOP
         \    /
          \  /
          (2,0)
    */


    const int32_t dx = bx - ax;
    const int32_t dy = by - ay;

    const bool isTop = (dy == 0 && dx < 0);
    const bool isLeft = (dy < 0);
    return isTop || isLeft;
}

inline bool isTopLeft(int32_t ax, int32_t ay, int32_t bx, int32_t by, bool ccw)
{
    return ccw ? isTopLeft(ax, ay, bx, by) : isTopLeft(bx, by, ax, ay);
}

int32_t snap(std::float_t value)
{
    return static_cast<int32_t>(std::round(value * 256));
}

inline void drawTriangle(FrameBuffer& frameBuffer, const Vec2& v1, const Vec2& v2, const Vec2& v3, const Pixel& color)
{
    // each pixel is dividied into 256x256 grid, 
    const int32_t v1x = snap(v1.x);
    const int32_t v1y = snap(v1.y);
    const int32_t v2x = snap(v2.x);
    const int32_t v2y = snap(v2.y);
    const int32_t v3x = snap(v3.x);
    const int32_t v3y = snap(v3.y);

    const auto edgeFunctionFixed = [](int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t px, int32_t py) -> int64_t
    {
        return static_cast<int64_t>(bx - ax) * (py - ay) - static_cast<int64_t>(by - ay) * (px - ax);
    };

    const int64_t area = edgeFunctionFixed(v1x, v1y, v2x, v2y, v3x, v3y);


    // const std::float_t distance = edgeFunction(v1, v2, v3);
    // const std::float_t length = std::sqrt((v2.x - v1.x) * (v2.x - v1.x) + (v2.y - v1.y) * (v2.y - v1.y));
    // const std::float_t area = 0.5F * distance * length;
    //const std::float_t area = edgeFunction(v1, v2, v3);
    
    if (area == 0)
    {
        return;
    }

    // Part B: the top-left rule includes samples on top/left edges and excludes right/bottom edges.
    const bool ccw = area > 0;
    const bool topLeft1 = isTopLeft(v1x, v1y, v2x, v2y, ccw);
    const bool topLeft2 = isTopLeft(v2x, v2y, v3x, v3y, ccw);
    const bool topLeft3 = isTopLeft(v3x, v3y, v1x, v1y, ccw);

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
            // sample each pixel at its center128, 128)
            const int32_t px = x * 256 + 128;
            const int32_t py = y * 256 + 128;
            const int64_t e1 = edgeFunctionFixed(v1x, v1y, v2x, v2y, px, py);
            const int64_t e2 = edgeFunctionFixed(v2x, v2y, v3x, v3y, px, py);
            const int64_t e3 = edgeFunctionFixed(v3x, v3y, v1x, v1y, px, py);
            if ((ccw ? (e1 > 0 || (e1 == 0 && topLeft1)) : (e1 < 0 || (e1 == 0 && topLeft1))) &&
                (ccw ? (e2 > 0 || (e2 == 0 && topLeft2)) : (e2 < 0 || (e2 == 0 && topLeft2))) &&
                (ccw ? (e3 > 0 || (e3 == 0 && topLeft3)) : (e3 < 0 || (e3 == 0 && topLeft3))))
            {
                frameBuffer.setPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y), color);
            }
        }
    }
}