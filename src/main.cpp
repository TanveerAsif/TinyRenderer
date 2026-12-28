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
    // Cube on the floor, turned 36 degrees around y: three faces visible (front, left, top)
    Mat4f model = Mat4f::translate(Vec3f{0.0f, -0.3f, -4.5f}) * Mat4f::rotate(Vec3f{0.0f, 1.0f, 0.0f}, pi/5.0f);
    // Camera 2 units up, tilted 30 degrees down: it looks down at the cube, so the floor is behind all of it
    Mat4f view = Mat4f::rotate(Vec3f{1.0f, 0.0f, 0.0f}, pi/6.0f) * Mat4f::translate(Vec3f{0.0f, -2.0f, 0.0f});
    Mat4f projection = Mat4f::perspective(90.0f * pi / 180.0f,
                                         static_cast<std::float_t>(width) / static_cast<std::float_t>(height),
                                         0.1F, 20.0F);   // near 0.1: the floor under the camera is not clipped away
    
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

    const RenderState renderState{.cullBack = false,  .cullFront = false, .depthTest = true, 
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
    Mat4f quadModel = Mat4f::translate(Vec3f{0.0f, -1.0f, -6.0f}) * Mat4f::scale(Vec3f{8.0f, 1.0f, 8.0f});   // bigger floor: fills the view
    Mat4f quadMvp = projection * view * quadModel;

    drawMesh(frameBuffer, *quadMesh, quadMvp, facePalette, renderState, &mipmap);

    RenderState glass = renderState;
    glass.blendEnable = true;
    glass.blendFactor = 0.5f;
    glass.depthWrite = false;      // transparent: test depth, but don't write it

    // Glass must be blended far -> near. For a convex cube: back faces first, then front faces.
    // No texture: one flat colour per face (facePalette) = coloured glass.
    RenderState backFaces = glass;  // pass 1: only the far walls
    backFaces.cullBack = false;
    backFaces.cullFront = true;
    drawMesh(frameBuffer, *cubeMesh, mvp, facePalette, backFaces, nullptr);

    RenderState frontFaces = glass; // pass 2: only the near walls, on top
    frontFaces.cullBack = true;
    frontFaces.cullFront = false;
    drawMesh(frameBuffer, *cubeMesh, mvp, facePalette, frontFaces, nullptr);

    //write(OUTPUT_DIR"/quad.ppm", width, height, frameBuffer.getColorBuffer());
    write(OUTPUT_DIR"/scene.ppm", width, height, frameBuffer.getColorBuffer());


    return 0;
}