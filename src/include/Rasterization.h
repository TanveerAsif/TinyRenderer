#pragma once

#include "FrameBuffer.h"
#include "Geometry.h"
#include "RenderState.h"
#include "Texture.h"
#include "Sampler.h"
#include "Mipmap.h"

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

inline Pixel blend(const Pixel& src, const Pixel& dst, const float_t blendFactor)
{      
    Pixel result;
    result.r = static_cast<std::uint8_t>(std::lround(src.r * blendFactor + dst.r * (1.0f - blendFactor)));
    result.g = static_cast<std::uint8_t>(std::lround(src.g * blendFactor + dst.g * (1.0f - blendFactor)));
    result.b = static_cast<std::uint8_t>(std::lround(src.b * blendFactor + dst.b * (1.0f - blendFactor)));
 
    return result;
}

inline void rasterizeTriangle(FrameBuffer& frameBuffer, 
                            RasterVertex viewportVertexV1, RasterVertex viewportVertexV2, RasterVertex viewportVertexV3, 
                            const Pixel& color,
                            const RenderState& renderState,
                            const Mipmap* mipmap = nullptr)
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

    if(area > 0 && renderState.cullFront)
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
    const float_t invArea = 1.0f / static_cast<float_t>(area);
   
    // the top-left rule includes samples on top/left edges and excludes right/bottom edges.    
    bool topLeft1 = isTopLeft(v1s, v2s);
    bool topLeft2 = isTopLeft(v2s, v3s);
    bool topLeft3 = isTopLeft(v3s, v1s);

    // Edge function increments for moving one pixel (256 subpixels) in x or y.
    const int64_t e1Dx = edgeFunction(v1s, v2s, {256, 0}) - edgeFunction(v1s, v2s, {0, 0});
    const int64_t e2Dx = edgeFunction(v2s, v3s, {256, 0}) - edgeFunction(v2s, v3s, {0, 0});
    const int64_t e3Dx = edgeFunction(v3s, v1s, {256, 0}) - edgeFunction(v3s, v1s, {0, 0});
    const int64_t e1Dy = edgeFunction(v1s, v2s, {0, 256}) - edgeFunction(v1s, v2s, {0, 0});
    const int64_t e2Dy = edgeFunction(v2s, v3s, {0, 256}) - edgeFunction(v2s, v3s, {0, 0});
    const int64_t e3Dy = edgeFunction(v3s, v1s, {0, 256}) - edgeFunction(v3s, v1s, {0, 0});


    const std::int32_t minX = std::min({v1s.x>>8, v2s.x>>8, v3s.x>>8});
    const std::int32_t maxX = std::max({v1s.x>>8, v2s.x>>8, v3s.x>>8});
    const std::int32_t minY = std::min({v1s.y>>8, v2s.y>>8, v3s.y>>8});
    const std::int32_t maxY = std::max({v1s.y>>8, v2s.y>>8, v3s.y>>8});
    const int32_t xMin = std::max(0, minX);
    const int32_t xMax = std::min(static_cast<int32_t>(frameBuffer.getWidth()) - 1, maxX);
    const int32_t yMin = std::max(0, minY);
    const int32_t yMax = std::min(static_cast<int32_t>(frameBuffer.getHeight()) - 1, maxY);


    auto interpolate = [invArea](const float_t w1, const float_t w2, const float_t w3, const int64_t e1, const int64_t e2, const int64_t e3)
    {
        return (w1 * static_cast<float_t>(e1) + w2 * static_cast<float_t>(e2) + w3 * static_cast<float_t>(e3)) * invArea;
    };


    // Estimate the UV footprint from neighbouring pixel centres for mip level selection.
    // u = (u/w) / (1/w)
    // du/dx = (d(u/w)/dx - u * d(1/w)/dx) / (1/w)
    // du/dy = (d(u/w)/dy - u * d(1/w)/dy) / (1/w)
    // dv/dx and dv/dy follow the same formula.
    const float_t dInvWDx = interpolate(viewportVertexV3.invW, viewportVertexV1.invW, viewportVertexV2.invW, e1Dx, e2Dx, e3Dx);
    const float_t dUuvOverWDx = interpolate(viewportVertexV3.uvOverW.x, viewportVertexV1.uvOverW.x, viewportVertexV2.uvOverW.x, e1Dx, e2Dx, e3Dx);
    const float_t dVuvOverWDx = interpolate(viewportVertexV3.uvOverW.y, viewportVertexV1.uvOverW.y, viewportVertexV2.uvOverW.y, e1Dx, e2Dx, e3Dx);
    const float_t dInvWDy = interpolate(viewportVertexV3.invW, viewportVertexV1.invW, viewportVertexV2.invW, e1Dy, e2Dy, e3Dy);
    const float_t dUuvOverWDy = interpolate(viewportVertexV3.uvOverW.x, viewportVertexV1.uvOverW.x, viewportVertexV2.uvOverW.x, e1Dy, e2Dy, e3Dy);
    const float_t dVuvOverWDy = interpolate(viewportVertexV3.uvOverW.y, viewportVertexV1.uvOverW.y, viewportVertexV2.uvOverW.y, e1Dy, e2Dy, e3Dy);

    for (int32_t y = yMin; y <= yMax; ++y)
    {
        for (int32_t x = xMin; x <= xMax; ++x)
        {
            // pixel centre = (x + 0.5, y + 0.5) = x·256 + 128 in fixed point.
            const int32_t px = x * 256 + 128;
            const int32_t py = y * 256 + 128;
            const int64_t e1 = edgeFunction(v1s, v2s, {px, py});
            const int64_t e2 = edgeFunction(v2s, v3s, {px, py});
            const int64_t e3 = edgeFunction(v3s, v1s, {px, py});
            if ((e1 > 0 || (e1 == 0 && topLeft1)) &&
                (e2 > 0 || (e2 == 0 && topLeft2)) &&
                (e3 > 0 || (e3 == 0 && topLeft3)))
            {
  
                float_t depth{0};
                if (renderState.depthTest)
                {
                    depth = interpolate(viewportVertexV3.position.z, viewportVertexV1.position.z, viewportVertexV2.position.z, e1, e2, e3);
                    if(!(depth < frameBuffer.getDepth(static_cast<uint32_t>(x), static_cast<uint32_t>(y))))
                    {
                        continue;
                    }
                }

                Pixel pixelColor = color;
                if (mipmap != nullptr)
                {
                    // Perspective-correct UV interpolation at the pixel centre.
                    const float_t weightInvW = interpolate(viewportVertexV3.invW, viewportVertexV1.invW, viewportVertexV2.invW, e1, e2, e3);
                    const float_t weightUuvOverW = interpolate(viewportVertexV3.uvOverW.x, viewportVertexV1.uvOverW.x, viewportVertexV2.uvOverW.x, e1, e2, e3);
                    const float_t weightVuvOverW = interpolate(viewportVertexV3.uvOverW.y, viewportVertexV1.uvOverW.y, viewportVertexV2.uvOverW.y, e1, e2, e3);
                    
                    const float_t u = weightUuvOverW / weightInvW;
                    const float_t v = weightVuvOverW / weightInvW;

                    
                    // compute UV derivatives(Quotient rule)
                    const float_t duDx = (dUuvOverWDx - u * dInvWDx) / weightInvW;
                    const float_t dvDx = (dVuvOverWDx - v * dInvWDx) / weightInvW;
                    const float_t duDy = (dUuvOverWDy - u * dInvWDy) / weightInvW;
                    const float_t dvDy = (dVuvOverWDy - v * dInvWDy) / weightInvW;

                    const Derivatives derivatives{duDx, dvDx, duDy, dvDy};
                    
                    pixelColor = sampleMipmap(*mipmap, renderState.sampler, u, v, derivatives);
                }

                if(renderState.depthTest && renderState.depthWrite)
                {
                    frameBuffer.setDepth(static_cast<uint32_t>(x), static_cast<uint32_t>(y), depth);
                }
                
                if(renderState.blendEnable)
                {
                    Pixel dst = frameBuffer.getPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y));
                    pixelColor = blend(pixelColor, dst, renderState.blendFactor);
                }

                frameBuffer.setPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y), pixelColor);
            }
        }
    }
}