#pragma once
#include "FrameBuffer.h"
#include "Geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

//--------------------------------------------------------------------------------
// Determine whether an edge is a top or left edge for the top-left fill rule.
inline bool isTopLeft(Vec2i a, Vec2i b)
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


    const int32_t dx = b.x - a.x;
    const int32_t dy = b.y - a.y;

    const bool isTop = (dy == 0 && dx < 0);
    const bool isLeft = (dy < 0);
    return isTop || isLeft;
}

// Rule for y up, CCW: top = horizontal going left, left = going down.
inline bool isTopLeft(Vec2i a, Vec2i b, bool ccw)
{
    return ccw ? isTopLeft(a, b) : isTopLeft(b, a);
}
//--------------------------------------------------------------------------------



// Snap floating-point vertices to a 1/256-pixel grid.
//--------------------------------------------------------------------------------

inline Vec2i snap(Vec2f vertex)
{
    return {static_cast<int32_t>(std::round(vertex.x * 256)),
            static_cast<int32_t>(std::round(vertex.y * 256))};
}
//--------------------------------------------------------------------------------



// Tells the distance of point p from the directed line through a and b.
inline int64_t edgeFunction(Vec2i a, Vec2i b, Vec2i p)
{
    return static_cast<int64_t>(b.x - a.x) * (p.y - a.y) - static_cast<int64_t>(b.y - a.y) * (p.x - a.x);
}

inline void rasterizeTriangle(FrameBuffer& frameBuffer, const Vec2f& viewportVertexV1, const Vec2f& viewportVertexV2, const Vec2f& viewportVertexV3, const Pixel& color)
{
    // each pixel is dividied into 256x256 grid, 
    const Vec2i v1s = snap(viewportVertexV1);
    const Vec2i v2s = snap(viewportVertexV2);
    const Vec2i v3s = snap(viewportVertexV3);

   

    const int64_t area = edgeFunction(v1s, v2s, v3s);    
    if (area == 0)
    {
        return;
    }

    // Part B: the top-left rule includes samples on top/left edges and excludes right/bottom edges.
    const bool ccw = area > 0;
    const bool topLeft1 = isTopLeft(v1s, v2s, ccw);
    const bool topLeft2 = isTopLeft(v2s, v3s, ccw);
    const bool topLeft3 = isTopLeft(v3s, v1s, ccw);

    const std::int32_t minX = std::min({v1s.x>>8, v2s.x>>8, v3s.x>>8});
    const std::int32_t maxX = std::max({v1s.x>>8, v2s.x>>8, v3s.x>>8});
    const std::int32_t minY = std::min({v1s.y>>8, v2s.y>>8, v3s.y>>8});
    const std::int32_t maxY = std::max({v1s.y>>8, v2s.y>>8, v3s.y>>8});
    const int32_t xMin = std::max(0, minX);
    const int32_t xMax = std::min(static_cast<int32_t>(frameBuffer.getWidth()) - 1, maxX);
    const int32_t yMin = std::max(0, minY);
    const int32_t yMax = std::min(static_cast<int32_t>(frameBuffer.getHeight()) - 1, maxY);

    for (int32_t y = yMin; y <= yMax; ++y)
    {
        for (int32_t x = xMin; x <= xMax; ++x)
        {
            // sample each pixel at its center128, 128)
            const int32_t px = x * 256 + 128;
            const int32_t py = y * 256 + 128;
            const int64_t e1 = edgeFunction(v1s, v2s, {px, py});
            const int64_t e2 = edgeFunction(v2s, v3s, {px, py});
            const int64_t e3 = edgeFunction(v3s, v1s, {px, py});
            if ((ccw ? (e1 > 0 || (e1 == 0 && topLeft1)) : (e1 < 0 || (e1 == 0 && topLeft1))) &&
                (ccw ? (e2 > 0 || (e2 == 0 && topLeft2)) : (e2 < 0 || (e2 == 0 && topLeft2))) &&
                (ccw ? (e3 > 0 || (e3 == 0 && topLeft3)) : (e3 < 0 || (e3 == 0 && topLeft3))))
            {
                frameBuffer.setPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y), color);
            }
        }
    }
}