// TinyRenderer demo: renders the frame sequences for the showcase video.
// Each clip is written to <frames>/<clip>/f_0000.ppm ... and assembled by tools/make_video.py.
// Uses only the public renderer API (drawMesh / rasterizeTriangle); no pipeline code lives here.

#include "FrameBuffer.h"
#include "Geometry.h"
#include "Mesh.h"
#include "Mipmap.h"
#include "ObjLoader.h"
#include "PPMFile.h"
#include "Rasterization.h"
#include "Renderer.h"
#include "RenderState.h"
#include "Texture.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <numbers>
#include <optional>
#include <print>
#include <string>
#include <vector>

namespace
{
constexpr uint32_t kWidth = 640;
constexpr uint32_t kHeight = 360;
constexpr uint32_t kHalf = kWidth / 2;
constexpr float_t kPi = std::numbers::pi_v<float_t>;
constexpr Pixel kSky{100u, 100u, 100u};

constexpr std::array<Pixel, 6> kFacePalette{{
    {255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 0}, {0, 255, 255}, {255, 0, 255},
}};

std::string gFrameDir;
std::string gOnly;   // optional: render only this clip

float_t smooth(float_t t) { return t * t * (3.0F - 2.0F * t); }   // ease in/out, t in 0..1

Mat4f perspective(uint32_t width, uint32_t height, float_t fovDegrees, float_t nearPlane, float_t farPlane)
{
    return Mat4f::perspective(fovDegrees * kPi / 180.0F, static_cast<float_t>(width) / static_cast<float_t>(height), nearPlane, farPlane);
}

// Camera at (x, y, z), looking along -z, tilted down by 'pitch'.
Mat4f camera(Vec3f position, float_t pitch)
{
    return Mat4f::rotate(Vec3f{1.0F, 0.0F, 0.0F}, pitch) * Mat4f::translate(Vec3f{-position.x, -position.y, -position.z});
}

void writeFrame(const std::string& clip, uint32_t index, uint32_t width, uint32_t height, const std::vector<Pixel>& pixels)
{
    char name[32];
    std::snprintf(name, sizeof(name), "/f_%04u.ppm", index);
    write((gFrameDir + "/" + clip + name).c_str(), width, height, pixels);
}

// Left and right half (each kHalf x kHeight) side by side, with a 2-pixel divider.
std::vector<Pixel> sideBySide(const std::vector<Pixel>& left, const std::vector<Pixel>& right)
{
    std::vector<Pixel> out(kWidth * kHeight);
    for (uint32_t y = 0; y < kHeight; ++y)
        for (uint32_t x = 0; x < kHalf; ++x)
        {
            out[y * kWidth + x] = left[y * kHalf + x];
            out[y * kWidth + kHalf + x] = right[y * kHalf + x];
        }
    for (uint32_t y = 0; y < kHeight; ++y)
        out[y * kWidth + kHalf - 1] = out[y * kWidth + kHalf] = Pixel{20u, 20u, 20u};
    return out;
}

void clip(const std::string& name, uint32_t frames, const std::function<std::vector<Pixel>(float_t)>& render)
{
    if (!gOnly.empty() && gOnly != name)
        return;
    std::filesystem::create_directories(gFrameDir + "/" + name);
    for (uint32_t i = 0; i < frames; ++i)
        writeFrame(name, i, kWidth, kHeight, render(static_cast<float_t>(i) / static_cast<float_t>(frames - 1)));
    std::println(stderr, "clip {}: {} frames", name, frames);
}

struct Assets
{
    Mesh cube;
    Mesh quad;
    Mipmap floorChecker;   // white/blue, small cells, for the big floor
    Mipmap cubeChecker;    // white/blue 8-texel cells (Milestone 5 reference texture)
    Mipmap moire;          // black/white 2-texel cells (Milestone 5 moire test)
    Mipmap levelColours;   // one solid colour per mip level (debug view)
};

Mipmap makeLevelColourMipmap()
{
    constexpr std::array<Pixel, 7> colours{{
        {230, 60, 60}, {60, 180, 60}, {60, 90, 230}, {240, 220, 40}, {200, 60, 200}, {40, 200, 200}, {255, 255, 255},
    }};
    std::vector<Texture> levels;
    for (uint32_t level = 0; level < colours.size(); ++level)
    {
        const uint32_t size = 64u >> level;
        Texture solid(size, size);
        for (uint32_t y = 0; y < size; ++y)
            for (uint32_t x = 0; x < size; ++x)
                solid.setTexel(x, y, colours[level]);
        levels.push_back(std::move(solid));
    }
    return Mipmap(std::move(levels));
}

RenderState opaque(FilterMode filter = FilterMode::Trilinear)
{
    return RenderState{.cullBack = true, .depthTest = true,
                       .sampler = SamplerState{.wrapU = WrapMode::Repeat, .wrapV = WrapMode::Repeat, .filter = filter}};
}

// Glass cube: blended, depth tested, no depth write. correctOrder = back faces first, then front faces.
void drawGlassCube(FrameBuffer& frameBuffer, const Mesh& cube, const Mat4f& mvp, bool correctOrder)
{
    RenderState glass = opaque();
    glass.blendEnable = true;
    glass.blendFactor = 0.5F;
    glass.depthWrite = false;
    if (!correctOrder)
    {
        glass.cullBack = false;   // all faces in file order: back faces can land on top of front faces
        drawMesh(frameBuffer, cube, mvp, kFacePalette, glass, nullptr);
        return;
    }
    RenderState backFaces = glass;
    backFaces.cullBack = false;
    backFaces.cullFront = true;
    drawMesh(frameBuffer, cube, mvp, kFacePalette, backFaces, nullptr);
    drawMesh(frameBuffer, cube, mvp, kFacePalette, glass, nullptr);
}

// The glass-cube scene seen from a camera orbiting the cube. 'angle' turns the whole scene around the cube.
std::vector<Pixel> glassScene(const Assets& a, uint32_t width, uint32_t height, float_t angle, bool correctOrder)
{
    FrameBuffer frameBuffer(width, height);
    frameBuffer.clear(kSky);
    const Vec3f centre{0.0F, -0.3F, -4.5F};
    const Mat4f orbit = Mat4f::translate(centre) * Mat4f::rotate(Vec3f{0.0F, 1.0F, 0.0F}, angle) * Mat4f::translate(centre * -1.0F);
    const Mat4f viewProjection = perspective(width, height, 70.0F, 0.1F, 40.0F) * camera(Vec3f{0.0F, 1.7F, -1.0F}, 0.45F) * orbit;

    const Mat4f floorModel = Mat4f::translate(Vec3f{0.0F, -1.0F, -4.5F}) * Mat4f::scale(Vec3f{16.0F, 1.0F, 16.0F});
    drawMesh(frameBuffer, a.quad, viewProjection * floorModel, kFacePalette, opaque(), &a.floorChecker);

    const Mat4f cubeModel = Mat4f::translate(centre) * Mat4f::rotate(Vec3f{0.0F, 1.0F, 0.0F}, kPi / 5.0F);
    drawGlassCube(frameBuffer, a.cube, viewProjection * cubeModel, correctOrder);
    return frameBuffer.getColorBuffer();
}

// Long floor (Milestone 5/6 moire scene); the camera glides forward and drifts sideways.
std::vector<Pixel> longFloor(const Assets& a, const Mipmap& texture, FilterMode filter, float_t t)
{
    FrameBuffer frameBuffer(kHalf, kHeight);
    frameBuffer.clear(Pixel{100u, 140u, 200u});
    const Vec3f position{1.5F * std::sin(t * 2.0F * kPi), 4.0F, -t * 6.0F};
    const Mat4f mvp = perspective(kHalf, kHeight, 60.0F, 0.1F, 200.0F) * camera(position, 0.22F)
                    * Mat4f::translate(Vec3f{0.0F, 0.0F, -50.0F}) * Mat4f::scale(Vec3f{50.0F, 1.0F, 50.0F});
    drawMesh(frameBuffer, a.quad, mvp, kFacePalette, opaque(filter), &texture);
    return frameBuffer.getColorBuffer();
}

// High camera looking down at the floor: a large part of the picture has more texels than pixels (moire).
std::vector<Pixel> moireCloseUp(const Assets& a, FilterMode filter, float_t t)
{
    FrameBuffer frameBuffer(kHalf, kHeight);
    frameBuffer.clear(Pixel{100u, 140u, 200u});
    const Vec3f position{0.8F * std::sin(t * 2.0F * kPi), 10.0F, -t * 4.0F};
    const Mat4f mvp = perspective(kHalf, kHeight, 60.0F, 0.1F, 300.0F) * camera(position, 0.42F)
                    * Mat4f::translate(Vec3f{0.0F, 0.0F, -50.0F}) * Mat4f::scale(Vec3f{50.0F, 1.0F, 50.0F});
    drawMesh(frameBuffer, a.quad, mvp, kFacePalette, opaque(filter), &a.moire);
    return frameBuffer.getColorBuffer();
}

// Opaque spinning cube above a floor, for the depth / culling chapter.
std::vector<Pixel> depthScene(const Assets& a, float_t t, bool depthOn)
{
    FrameBuffer frameBuffer(kHalf, kHeight);
    frameBuffer.clear(kSky);
    RenderState state = opaque();
    state.cullBack = depthOn;
    state.depthTest = depthOn;
    const Mat4f viewProjection = perspective(kHalf, kHeight, 70.0F, 0.1F, 40.0F) * camera(Vec3f{0.0F, 1.5F, 0.0F}, kPi / 10.0F);
    const Mat4f cubeModel = Mat4f::translate(Vec3f{0.0F, 0.6F, -3.6F}) * Mat4f::rotate(Vec3f{1.0F, 0.0F, 0.0F}, 0.5F)
                          * Mat4f::rotate(Vec3f{0.0F, 1.0F, 0.0F}, t * 2.0F * kPi);
    drawMesh(frameBuffer, a.cube, viewProjection * cubeModel, kFacePalette, state, nullptr);
    return frameBuffer.getColorBuffer();
}

// Textured cube close to the camera: one texel covers many pixels (magnification).
std::vector<Pixel> textureScene(const Assets& a, float_t t, FilterMode filter)
{
    FrameBuffer frameBuffer(kHalf, kHeight);
    frameBuffer.clear(kSky);
    const Mat4f model = Mat4f::translate(Vec3f{0.0F, 0.0F, -3.9F}) * Mat4f::rotate(Vec3f{1.0F, 0.0F, 0.0F}, 0.45F)
                      * Mat4f::rotate(Vec3f{0.0F, 1.0F, 0.0F}, 0.6F + t * kPi);
    drawMesh(frameBuffer, a.cube, perspective(kHalf, kHeight, 60.0F, 0.1F, 40.0F) * model, kFacePalette, opaque(filter), &a.cubeChecker);
    return frameBuffer.getColorBuffer();
}

// Camera flies forward into a textured cube: the near plane cuts it open (near clipping).
std::vector<Pixel> clippingScene(const Assets& a, float_t t)
{
    FrameBuffer frameBuffer(kWidth, kHeight);
    frameBuffer.clear(kSky);
    RenderState state = opaque();
    state.cullBack = false;   // inside the cube we look at the inner walls
    const float_t z = 1.0F - smooth(t) * 5.0F;   // from z = 1 to z = -4 (inside the cube at -4.5)
    const Mat4f viewProjection = perspective(kWidth, kHeight, 70.0F, 0.1F, 40.0F) * camera(Vec3f{0.3F, 0.4F, z}, 0.1F);
    const Mat4f floorModel = Mat4f::translate(Vec3f{0.0F, -1.0F, -6.0F}) * Mat4f::scale(Vec3f{16.0F, 1.0F, 16.0F});
    drawMesh(frameBuffer, a.quad, viewProjection * floorModel, kFacePalette, opaque(), &a.floorChecker);
    const Mat4f cubeModel = Mat4f::translate(Vec3f{0.0F, 0.0F, -4.5F}) * Mat4f::rotate(Vec3f{0.0F, 1.0F, 0.0F}, 0.5F + t * 0.8F);
    drawMesh(frameBuffer, a.cube, viewProjection * cubeModel, kFacePalette, state, &a.cubeChecker);
    return frameBuffer.getColorBuffer();
}

// Two triangles sharing an edge on a tiny 64 x 36 framebuffer, revealed in scan order (bottom row first).
void rasterClip()
{
    if (!gOnly.empty() && gOnly != "raster")
        return;
    constexpr uint32_t w = 64;
    constexpr uint32_t h = 36;
    FrameBuffer frameBuffer(w, h);
    frameBuffer.clear(Pixel{235u, 235u, 235u});
    const RenderState plain{};
    const RasterVertex a{{4.3F, 3.6F, 0.0F}};
    const RasterVertex b{{41.7F, 6.2F, 0.0F}};
    const RasterVertex c{{19.4F, 32.8F, 0.0F}};
    const RasterVertex d{{59.2F, 29.5F, 0.0F}};
    rasterizeTriangle(frameBuffer, a, b, c, Pixel{230u, 80u, 60u}, plain);
    rasterizeTriangle(frameBuffer, b, d, c, Pixel{50u, 110u, 220u}, plain);
    const std::vector<Pixel>& full = frameBuffer.getColorBuffer();

    const std::string name = "raster";
    std::filesystem::create_directories(gFrameDir + "/" + name);
    constexpr uint32_t frames = 150;
    constexpr uint32_t revealFrames = 110;
    for (uint32_t i = 0; i < frames; ++i)
    {
        const uint32_t shown = std::min(w * h, (w * h * i) / revealFrames);
        std::vector<Pixel> image(w * h, Pixel{235u, 235u, 235u});
        for (uint32_t p = 0; p < shown; ++p)
            image[p] = full[p];
        if (shown < w * h)
            image[shown] = Pixel{20u, 20u, 20u};   // the "current pixel"
        writeFrame(name, i, w, h, image);
    }
    std::println(stderr, "clip {}: {} frames", name, frames);
}
}   // namespace

int main(int argc, char** argv)
{
    gFrameDir = argc > 1 ? argv[1] : std::string(OUTPUT_DIR) + "/video_frames";
    gOnly = argc > 2 ? argv[2] : "";
    const std::optional<Mesh> cube = loadObj(ASSETS_DIR "/cube.obj");
    const std::optional<Mesh> quad = loadObj(ASSETS_DIR "/quad.obj");
    if (!cube || !quad)
    {
        std::println(stderr, "failed to load assets");
        return 1;
    }
    const Assets a{
        *cube, *quad,
        Mipmap(makeCheckerboard(64, 64, 4, Pixel{255u, 255u, 255u}, Pixel{0u, 0u, 255u})),
        Mipmap(makeCheckerboard(64, 64, 8, Pixel{255u, 255u, 255u}, Pixel{0u, 0u, 255u})),
        Mipmap(makeCheckerboard(64, 64, 2, Pixel{255u, 255u, 255u}, Pixel{0u, 0u, 0u})),
        makeLevelColourMipmap(),
    };

    clip("hook", 210, [&](float_t t) { return glassScene(a, kWidth, kHeight, t * 2.0F * kPi, true); });
    rasterClip();
    clip("clipping", 150, [&](float_t t) { return clippingScene(a, t); });
    clip("depth", 150, [&](float_t t) { return sideBySide(depthScene(a, t, false), depthScene(a, t, true)); });
    clip("texture", 150, [&](float_t t) {
        return sideBySide(textureScene(a, t, FilterMode::Nearest), textureScene(a, t, FilterMode::Bilinear));
    });
    clip("moire", 210, [&](float_t t) {
        return sideBySide(moireCloseUp(a, FilterMode::Nearest, t), moireCloseUp(a, FilterMode::Trilinear, t));
    });
    clip("mipmap", 240, [&](float_t t) {
        return sideBySide(longFloor(a, a.moire, FilterMode::Bilinear, t), longFloor(a, a.moire, FilterMode::Trilinear, t));
    });
    clip("levels", 150, [&](float_t t) {
        return sideBySide(longFloor(a, a.levelColours, FilterMode::BilinearMipNearest, t), longFloor(a, a.levelColours, FilterMode::Trilinear, t));
    });
    clip("blend", 180, [&](float_t t) {
        const float_t angle = -1.0F + 1.2F * smooth(t);   // range where the wrong order is clearly visible
        return sideBySide(glassScene(a, kHalf, kHeight, angle, false), glassScene(a, kHalf, kHeight, angle, true));
    });
    clip("outro", 150, [&](float_t t) { return glassScene(a, kWidth, kHeight, t * kPi, true); });
    return 0;
}
