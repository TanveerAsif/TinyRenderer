#pragma once
#include "FrameBuffer.h"
#include "Geometry.h"
#include "Clipping.h"
#include "Rasterization.h"


// convert into NDC
inline Vec3f convertIntoNDC(const Vec4f& clipVertex)
{
    return Vec3f{clipVertex.x/clipVertex.w, clipVertex.y/clipVertex.w, clipVertex.z/clipVertex.w};
}

// convert into viewport space
inline Vec3f convertViewportSpace(const Vec3f& ndcVertex, uint32_t width, uint32_t height)
{
    return Vec3f{(ndcVertex.x + 1.0f) * 0.5f * static_cast<std::float_t>(width),
                 (ndcVertex.y + 1.0f) * 0.5f * static_cast<std::float_t>(height),
                 ndcVertex.z};
}



inline void drawTriangle(FrameBuffer& frameBuffer, const Vec4f& clipVertexV0, const Vec4f& clipVertexV1, const Vec4f& clipVertexV2, const Pixel& color)
{
    ClipResult clipResult = clipNear(clipVertexV0, clipVertexV1, clipVertexV2);
    if(clipResult.count < 3)
    {
        return;
    }   

    // max = 4 vertices after clipping
    std::array<Vec3f, 4> viewportVertices{};
    for (uint32_t idx{0}; idx < clipResult.count; ++idx) 
    {
        const Vec4f& clipVertex = clipResult.v[idx];
        const Vec3f ndcVertex = convertIntoNDC(clipVertex);
        const Vec3f viewportVertex = convertViewportSpace(ndcVertex, frameBuffer.getWidth(), frameBuffer.getHeight());
        viewportVertices[idx] = viewportVertex;
    }
    
    
    
    const Vec2f p0{viewportVertices[0].x, viewportVertices[0].y};
    const Vec2f p1{viewportVertices[1].x, viewportVertices[1].y};
    const Vec2f p2{viewportVertices[2].x, viewportVertices[2].y};

    rasterizeTriangle(frameBuffer, p0, p1, p2, color);    
    
    if(clipResult.count == 4)
    {
        const Vec2f p3{viewportVertices[3].x, viewportVertices[3].y};
        rasterizeTriangle(frameBuffer, p0, p2, p3, color);
    }
}

