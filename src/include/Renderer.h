#pragma once
#include "FrameBuffer.h"
#include "Mesh.h"
#include "Pipeline.h"
#include <span>
    
inline void drawMesh(FrameBuffer& frameBuffer, const Mesh& mesh, const Mat4f& mvp, std::span<const Pixel> facePalette, const RenderState& renderState)
{
    for (uint32_t t{0}; t < mesh.indices.size(); t += 3u) 
    {
        Vec4f v0 = mvp * Vec4f{mesh.vertices[mesh.indices[t]].position, 1.0f};
        Vec4f v1 = mvp * Vec4f{mesh.vertices[mesh.indices[t + 1]].position, 1.0f};
        Vec4f v2 = mvp * Vec4f{mesh.vertices[mesh.indices[t + 2]].position, 1.0f};

        const Pixel& color = facePalette[(t / 6u) % facePalette.size()];

        drawTriangle(frameBuffer, v0, v1, v2, color, renderState);        
    }
}