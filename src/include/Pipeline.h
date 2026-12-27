#pragma once
#include "FrameBuffer.h"
#include "Geometry.h"
#include "Clipping.h"
#include "Rasterization.h"
#include "RenderState.h"    
#include "Texture.h"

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
                 0.5F * (ndcVertex.z + 1.0F)};      //bringing : -1 < z < 1 to 0.0 < z < 1.0
}



inline void drawTriangle(FrameBuffer& frameBuffer, 
                        const VertexShaderOutput& clipVertexV0, const VertexShaderOutput& clipVertexV1, const VertexShaderOutput& clipVertexV2, 
                        const Pixel& color,
                        const RenderState& renderState,
                        const Texture* texture)
{
    ClipResult clipResult = clipNear(clipVertexV0, clipVertexV1, clipVertexV2);
    if(clipResult.count < 3)
    {
        return;
    }   

    // max = 4 vertices after clipping
    std::array<RasterVertex, 4> viewportVertices{};
    for (uint32_t idx{0}; idx < clipResult.count; ++idx) 
    {
        const Vec4f& clipVertex = clipResult.v[idx];
        const Vec3f ndcVertex = convertIntoNDC(clipVertex);
        const Vec3f viewportVertex = convertViewportSpace(ndcVertex, frameBuffer.getWidth(), frameBuffer.getHeight());
        viewportVertices[idx].position = viewportVertex;
        viewportVertices[idx].invW = 1.0f / clipVertex.w;
        viewportVertices[idx].uvOverW = {clipResult.uv[idx].x * viewportVertices[idx].invW,
                                         clipResult.uv[idx].y * viewportVertices[idx].invW};
    }
       
 

    rasterizeTriangle(frameBuffer, viewportVertices[0], viewportVertices[1], viewportVertices[2], color, renderState, texture);    
    
    if(clipResult.count == 4)
    {
        rasterizeTriangle(frameBuffer, viewportVertices[0], viewportVertices[2], viewportVertices[3], color, renderState, texture);
    }
}

