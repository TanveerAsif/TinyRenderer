#include "Mesh.h"
#include "PPMFile.h"
#include "FrameBuffer.h"
#include "Geometry.h"
#include "ObjLoader.h"
#include "Renderer.h"
#include "RenderState.h"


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
    
    
    std::optional<Mesh> mesh = loadObj(ASSETS_DIR"/cube.obj");    
    if (!mesh.has_value())
    {
        std::println("Failed to load mesh");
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

    const RenderState renderState{.cullBack = true, .depthTest = true};
    drawMesh(frameBuffer, *mesh, mvp, facePalette, renderState);    
    
    
    
    write(OUTPUT_DIR"/cube.ppm", frameBuffer);
    writeDepthBuffer(OUTPUT_DIR"/cube_depth.ppm", frameBuffer);

    return 0;
}