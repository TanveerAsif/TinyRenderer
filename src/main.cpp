#include <array>
#include <cstdint>
#include <numbers>
#include <optional>
#include <print>
#include "Mesh.h"
#include "PPMFile.h"
#include "FrameBuffer.h"
#include "Geometry.h"
#include "Rasterization.h"
#include "ObjLoader.h"
#include "Clipping.h"



int main()
{
    std::println("TinyRenderer");
    
    
    uint32_t width = 200;
    uint32_t height = 200;
    FrameBuffer frameBuffer(width, height);
    frameBuffer.clear(Pixel{100u, 100u, 100u});
    
    
    std::optional<Mesh> mesh = loadObj(ASSETS_DIR"/cube.obj");    
    if (!mesh.has_value())
    {
        std::println("Failed to load mesh");
        return 1;
    }

    //Mat4f rotation = Mat4f::rotate(Vec3f{0.0f, 1.0f, 0.0f}, 3.14F/6.0F) * Mat4f::rotate(Vec3f{1.0f, 0.0f, 0.0f}, 3.14F/9.0F) ;
    Mat4f model = Mat4f::translate(Vec3f{0.0f, 0.0f, -0.5f});// * rotation * Mat4f::rotate(Vec3f{0.0f, 0.0f, 1.0f}, 3.14F/4.0f) * Mat4f::scale(Vec3f{1.0f, 1.0f, 1.0f});
    Mat4f view = Mat4f::identity();
    Mat4f projection = Mat4f::perspective(90.0f * std::numbers::pi_v<std::float_t> / 180.0f,
                                         static_cast<std::float_t>(width) / static_cast<std::float_t>(height),
                                         1.0F, 100.0F);
    
    Mat4f mvp = projection * view * model;

    // for each triangle
    auto getTriangleColor = [](uint32_t t)
    {
        return Pixel{static_cast<uint8_t>((t * 97u) % 256u),
                     static_cast<uint8_t>((t * 57u) % 256u),
                     static_cast<uint8_t>((t * 23u) % 256u)};
    };
    
    // convert into NDC
    auto convertIntoNDC = [](const Vec4f& clipVertex)
    {
        return Vec3f{clipVertex.x/clipVertex.w, clipVertex.y/clipVertex.w, clipVertex.z/clipVertex.w};
    };

    // convert into viewport space
    auto convertViewportSpace = [width, height](const Vec3f& ndcVertex)
    {
        return Vec3f{(ndcVertex.x + 1.0f) * 0.5f * static_cast<std::float_t>(width),
                     (ndcVertex.y + 1.0f) * 0.5f * static_cast<std::float_t>(height),
                     ndcVertex.z};
    };

   

    for (uint32_t t{0}; t < mesh->indices.size(); t += 3u) 
    {
        Vec4f v0 = mvp * Vec4f{mesh->vertices[mesh->indices[t]].position, 1.0f};
        Vec4f v1 = mvp * Vec4f{mesh->vertices[mesh->indices[t + 1]].position, 1.0f};
        Vec4f v2 = mvp * Vec4f{mesh->vertices[mesh->indices[t + 2]].position, 1.0f};

        ClipResult clipResult = clipNear(v0, v1, v2);
        if(clipResult.count < 3)
        {
            continue;
        }
       
        // max = 4 vertices after clipping
        std::array<Vec3f, 4> viewportVertices{};
        for (uint32_t idx{0}; idx < clipResult.count; ++idx) 
        {
            const Vec4f& clipVertex = clipResult.v[idx];
            const Vec3f ndcVertex = convertIntoNDC(clipVertex);
            const Vec3f viewportVertex = convertViewportSpace(ndcVertex);
            viewportVertices[idx] = viewportVertex;
        }
        
        
        
        const Vec2f p0{viewportVertices[0].x, viewportVertices[0].y};
        const Vec2f p1{viewportVertices[1].x, viewportVertices[1].y};
        const Vec2f p2{viewportVertices[2].x, viewportVertices[2].y};

        drawTriangle(frameBuffer, p0, p1, p2, getTriangleColor(t / 6u));    
        
        if(clipResult.count == 4)
        {
            const Vec2f p3{viewportVertices[3].x, viewportVertices[3].y};
            drawTriangle(frameBuffer, p0, p2, p3, getTriangleColor(t / 6u));
        }
    }
    
    PPMFile ppmFile;
    ppmFile.write(OUTPUT_DIR"/cube.ppm", frameBuffer);

    return 0;
}