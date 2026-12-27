#pragma once
#include "Clipping.h"
#include "FrameBuffer.h"
#include "Mesh.h"
#include "Pipeline.h"
#include "Texture.h"
#include <span>
    
inline void drawMesh(FrameBuffer& frameBuffer, 
                    const Mesh& mesh, 
                    const Mat4f& mvp, 
                    std::span<const Pixel> facePalette, 
                    const RenderState& renderState,
                    const Texture* texture)
{
    for (uint32_t t{0}; t < mesh.indices.size(); t += 3u) 
    {
        const VertexShaderOutput v0{mvp * Vec4f{mesh.vertices[mesh.indices[t]].position, 1.0f}, mesh.vertices[mesh.indices[t]].uv};
        const VertexShaderOutput v1{mvp * Vec4f{mesh.vertices[mesh.indices[t + 1]].position, 1.0f}, mesh.vertices[mesh.indices[t + 1]].uv};
        const VertexShaderOutput v2{mvp * Vec4f{mesh.vertices[mesh.indices[t + 2]].position, 1.0f}, mesh.vertices[mesh.indices[t + 2]].uv};

        const Pixel& color = facePalette[(t / 6u) % facePalette.size()];

        drawTriangle(frameBuffer, v0, v1, v2, color, renderState, texture);        
    }
}