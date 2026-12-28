#include "Mesh.h"
#include "Mipmap.h"
#include "PPMFile.h"
#include "FrameBuffer.h"
#include "Geometry.h"
#include "ObjLoader.h"
#include "Renderer.h"
#include "RenderState.h"
#include "Texture.h"

#include <cstdint>
#include <numbers>
#include <optional>
#include <print>


int main()
{
    std::println("TinyRenderer");
    
    
    uint32_t width = 200;
    uint32_t height = 200;
    FrameBuffer frameBuffer(width, height);
    frameBuffer.clear(Pixel{100u, 100u, 100u});
    
    
    std::optional<Mesh> cubeMesh = loadObj(ASSETS_DIR"/cube.obj");    
    if (!cubeMesh.has_value())
    {
        std::println("Failed to load cubeMesh");
        return 1;
    }

    const auto pi = std::numbers::pi_v<std::float_t>;
    Mat4f rotation = Mat4f::rotate(Vec3f{0.0f, 1.0f, 0.0f}, pi/6.0F) * Mat4f::rotate(Vec3f{1.0f, 0.0f, 0.0f}, pi/9.0F) ;
    Mat4f model = Mat4f::translate(Vec3f{0.0f, 0.0f, -4.0f}) * rotation * Mat4f::rotate(Vec3f{0.0f, 0.0f, 1.0f}, pi/4.0f) * Mat4f::scale(Vec3f{1.0f, 1.0f, 1.0f});
    Mat4f view = Mat4f::identity();
    Mat4f projection = Mat4f::perspective(90.0f * pi / 180.0f,
                                         static_cast<std::float_t>(width) / static_cast<std::float_t>(height),
                                         1.0F, 10.0F);
    
    Mat4f mvp = projection * view * model;

    // One colour per cube face, in cube.obj order: front, back, right, left, top, bottom
    constexpr std::array<Pixel, 6> facePalette{{
        {255,   0,   0},   // front  red
        {  0, 255,   0},   // back   green
        {  0,   0, 255},   // right  blue
        {255, 255,   0},   // left   yellow
        {  0, 255, 255},   // top    cyan
        {255,   0, 255},   // bottom magenta
    }};

    const RenderState renderState{.cullBack = true, .depthTest = true, 
        .sampler = SamplerState{.wrapU = WrapMode::Repeat, .wrapV = WrapMode::Repeat, .filter = FilterMode::BilinearMipNearest}
    };

    const Texture texture = makeCheckerboard(64, 64, 8, Pixel{255u, 255u, 255u}, Pixel{0u, 0u, 255u});
    Mipmap mipmap(texture);
    // for(uint32_t level = 0; level < mipmap.getLevelCount(); ++level)
    // {
    //     const Texture& mipLevel = mipmap.getLevel(level);
    //     const std::string filename = std::string(OUTPUT_DIR"/mipmap_") + std::to_string(level) + ".ppm";

    //     write(filename.c_str(), mipLevel.getWidth(), mipLevel.getHeight(), mipLevel.getImage());
    // }
    
    
    
    // writing to PPM files
    //write(OUTPUT_DIR"/cube.ppm", width, height, frameBuffer.getColorBuffer());
    //writeDepthBuffer(OUTPUT_DIR"/cube_depth.ppm", frameBuffer);


    // load quad
    std::optional<Mesh> quadMesh = loadObj(ASSETS_DIR"/quad.obj");
    if (!quadMesh.has_value())
    {
        std::println("Failed to load quadMesh");
        return 1;
    }
    //frameBuffer.clear(Pixel{100u, 100u, 100u});
    Mat4f quadModel = Mat4f::translate(Vec3f{0.0f, -1.0f, -5.25f}) * Mat4f::scale(Vec3f{4.0f, 1.0f, 4.0f});
    Mat4f quadMvp = projection * view * quadModel;

    drawMesh(frameBuffer, *quadMesh, quadMvp, facePalette, renderState, &mipmap);

    RenderState glass = renderState;
    glass.blendEnable = true;
    glass.blendFactor = 0.5f;
    glass.depthWrite = false;

    drawMesh(frameBuffer, *cubeMesh, mvp, facePalette, glass, &mipmap);    


    //write(OUTPUT_DIR"/quad.ppm", width, height, frameBuffer.getColorBuffer());
    write(OUTPUT_DIR"/scene.ppm", width, height, frameBuffer.getColorBuffer());


    return 0;
}