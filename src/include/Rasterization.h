#pragma once

#include "FrameBuffer.h"
#include "Geometry.h"
#include "RenderState.h"


#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>



struct RasterVertex
{
    Vec3f position{};   // screen x, y and depth
    float_t invW{};     // 1 / w
    Vec2f uvOverW{};    // (u/w, v/w) perspective-correct interpolation
};


//--------------------------------------------------------------------------------
// Rule for y up, CCW: top = horizontal going left, left = going down.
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

//--------------------------------------------------------------------------------



// Snap floating-point vertices to a 1/256-pixel grid.
//--------------------------------------------------------------------------------

inline Vec2i snap(const Vec2f& vertex)
{
    return {static_cast<int32_t>(std::round(vertex.x * 256)),
            static_cast<int32_t>(std::round(vertex.y * 256))};
}
//--------------------------------------------------------------------------------



inline void swap(RasterVertex& a, RasterVertex& b)
{
    std::swap(a.position, b.position);
    std::swap(a.invW, b.invW);
    std::swap(a.uvOverW, b.uvOverW);
}


// Tells the distance of point p from the directed line through a and b.
inline int64_t edgeFunction(Vec2i a, Vec2i b, Vec2i p)
{
    return static_cast<int64_t>(b.x - a.x) * (p.y - a.y) - static_cast<int64_t>(b.y - a.y) * (p.x - a.x);
}

inline void rasterizeTriangle(FrameBuffer& frameBuffer, 
                            RasterVertex viewportVertexV1, RasterVertex viewportVertexV2, RasterVertex viewportVertexV3, 
                            const Pixel& color,
                            const RenderState& renderState)
{
    // each pixel is dividied into 256x256 grid, 
    Vec2i v1s = snap({viewportVertexV1.position.x, viewportVertexV1.position.y});
    Vec2i v2s = snap({viewportVertexV2.position.x, viewportVertexV2.position.y});
    Vec2i v3s = snap({viewportVertexV3.position.x, viewportVertexV3.position.y});

    int64_t area = edgeFunction(v1s, v2s, v3s);    
    if (area == 0)
    {
        return;
    }

   
    if(area < 0)
    {
        if(renderState.cullBack)
        {
            return;
        }else{
            // Swap vertices to make the triangle counter-clockwise. so top-left rule of isTopLeft applies consistently.            
            swap(viewportVertexV2, viewportVertexV3);
            std::swap(v2s, v3s);
            area = -area;               // will use in depth testing
        }
    }
   
    // the top-left rule includes samples on top/left edges and excludes right/bottom edges.    
    bool topLeft1 = isTopLeft(v1s, v2s);
    bool topLeft2 = isTopLeft(v2s, v3s);
    bool topLeft3 = isTopLeft(v3s, v1s);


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
            if ((e1 > 0 || (e1 == 0 && topLeft1)) &&
                (e2 > 0 || (e2 == 0 && topLeft2)) &&
                (e3 > 0 || (e3 == 0 && topLeft3)))
            {
                if(!renderState.depthTest)
                {
                    frameBuffer.setPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y), color);                    
                }else {
                    //d3·e1 + d1·e2 + d2·e3. Divide by area to normalize the barycentric weights.
                    const float_t depth = (viewportVertexV3.position.z * static_cast<float_t>(e1) + viewportVertexV1.position.z * static_cast<float_t>(e2) + viewportVertexV2.position.z * static_cast<float_t>(e3)) / static_cast<float_t>(area);
                    if (depth < frameBuffer.getDepth(static_cast<uint32_t>(x), static_cast<uint32_t>(y)))
                    {
                        frameBuffer.setDepth(static_cast<uint32_t>(x), static_cast<uint32_t>(y), depth);
                        frameBuffer.setPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y), color);
                    }
                }
            }
        }
    }
}