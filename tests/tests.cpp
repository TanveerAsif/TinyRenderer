#include "FrameBuffer.h"
#include "PPMFile.h"
#include "Rasterization.h"
#include "RenderState.h"
#include "Texture.h"
#include "Sampler.h"
#include "Mipmap.h"
#include "ObjLoader.h"
#include "Renderer.h"

#include <cstdio>
#include <array>
#include <format>
#include <numbers>
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>


const RenderState gNoCull{.cullBack = false, .depthTest = false};

int gFailures = 0;

void check(bool ok, const char* name)
{
    std::println("{} {}", ok ? "PASS" : "FAIL", name);
    if (!ok) ++gFailures;
}

// Number of pixels in the framebuffer that have exactly this colour.
int countPixels(const FrameBuffer& frameBuffer, const Pixel& color)
{
    int count = 0;
    for (const Pixel& p : frameBuffer.getColorBuffer())
    {
        if (p.r == color.r && p.g == color.g && p.b == color.b)
            ++count;
    }
    return count;
}

// Draws one triangle into a fresh framebuffer and returns how many pixels it covered.
int coveredPixels(uint32_t width, uint32_t height, RasterVertex v1,  RasterVertex v2, RasterVertex v3)
{
    const Pixel red{255, 0, 0};
    FrameBuffer frameBuffer(width, height);
    rasterizeTriangle(frameBuffer, v1, v2, v3, red, gNoCull);
    return countPixels(frameBuffer, red);
}

void testEdgeFunction()
{
    check(edgeFunction({0, 0}, {1, 0}, {0,  1}) > 0,  "edge: left of a->b is positive");
    check(edgeFunction({0, 0}, {1, 0}, {0, -1}) < 0,  "edge: right of a->b is negative");
    check(edgeFunction({0, 0}, {1, 0}, {5,  0}) == 0, "edge: point on the line is zero");
    check(edgeFunction({0, 0}, {4, 0}, {0,  3}) == 12, "edge: CCW triangle area term = +12");
}


void testFrameBuffer()
{
    const Pixel red{255, 0, 0};
    const Pixel blue{0, 0, 255};
    const Pixel marker{9, 9, 9};

    FrameBuffer frameBuffer(4, 3);
    frameBuffer.setPixel(0, 0, red);     // bottom-left with y up
    frameBuffer.setPixel(3, 2, blue);    // top-right

    // Memory layout: index = y * width + x
    const auto& image = frameBuffer.getColorBuffer();
    check(image[0].r == 255, "framebuffer: (0,0) is index 0");
    check(image[2 * 4 + 3].b == 255, "framebuffer: (3,2) is index 2*4+3 = 11");

    // Out-of-range writes must be ignored (-1 becomes a huge uint32_t, so it is rejected too)
    frameBuffer.setPixel(4, 0, marker);
    frameBuffer.setPixel(0, 3, marker);
    frameBuffer.setPixel(static_cast<uint32_t>(-1), 0, marker);
    check(countPixels(frameBuffer, marker) == 0, "framebuffer: out-of-range setPixel is ignored");

    // Write the file and read the raw bytes back
    const char* path = OUTPUT_DIR"/tests/framebuffer.ppm";
    check(write(path, 4, 3, frameBuffer.getColorBuffer()), "ppm: write succeeds");

    std::vector<unsigned char> data(1024);
    std::size_t size = 0;
    if (FILE* file = std::fopen(path, "rb"))
    {
        size = std::fread(data.data(), 1, data.size(), file);
        std::fclose(file);
    }

    const std::string header = std::format("P6\n{} {}\n255\n", 4, 3);
    const std::size_t pixelBytes = 4 * 3 * 3;
    check(size == header.size() + pixelBytes, "ppm: file size = header + width*height*3");
    if (size != header.size() + pixelBytes)
        return;   // the byte checks below would read garbage

    // The file stores the TOP row first. With y up, y = 0 is the LAST file row.
    auto filePixel = [&](std::size_t fileRow, std::size_t column) {
        return &data[header.size() + (fileRow * 4 + column) * 3];
    };
    check(filePixel(2, 0)[0] == 255 && filePixel(2, 0)[2] == 0, "ppm: (0,0) is the bottom-left pixel (y up)");
    check(filePixel(0, 3)[2] == 255 && filePixel(0, 3)[0] == 0, "ppm: (3,2) is the top-right pixel");
}

void testRasterizer()
{
    // Figure 6 from the Milestone 1 doc
    check(coveredPixels(12, 9, {{1.5F, 0.8F, 0.0F}}, {{10.8F, 3.4F, 0.0F}}, {{3.6F, 8.4F, 0.0F}}) == 33,
          "raster: Figure 6 covers 33 pixels");
    check(coveredPixels(12, 9, {{1.5F, 0.8F, 0.0F}}, {{3.6F, 8.4F, 0.0F}}, {{10.8F, 3.4F, 0.0F}}) == 33,
          "raster: reversed winding covers the same 33 pixels");

    // Sampling at the pixel centre (x + 0.5, y + 0.5)
    // Part A: the centres of pixels (2,1) and (1,2) lie exactly on the long edge (E == 0),
    // and `E >= 0` includes them -> 3 pixels.
    // Part B: the top-left rule excludes them (right edge) -> 1 pixel.
    check(coveredPixels(4, 4, {{1.4F, 1.4F, 0.0F}}, {{2.6F, 1.4F, 0.0F}}, {{1.4F, 2.6F, 0.0F}}) == 1,
          "raster: tiny triangle around a pixel centre covers 1 pixel");
    check(coveredPixels(300, 200, {{0.0F, 0.0F, 0.0F}}, {{0.0F, 100.0F, 0.0F}}, {{200.0F, 0.0F, 0.0F}}) == 10000,
          "raster: 200x100 right triangle covers exactly its area (10000)");

    // Special cases
    check(coveredPixels(300, 200, {{10.0F, 10.0F, 0.0F}}, {{50.0F, 50.0F, 0.0F}}, {{90.0F, 90.0F, 0.0F}}) == 0,
          "raster: degenerate (collinear) triangle draws nothing");
    check(coveredPixels(300, 200, {{-500.0F, -500.0F, 0.0F}}, {{-400.0F, -500.0F, 0.0F}}, {{-450.0F, -400.0F, 0.0F}}) == 0,
          "raster: fully off-screen triangle draws nothing");
    check(coveredPixels(300, 200, {{-50.0F, 50.0F, 0.0F}}, {{100.0F, -30.0F, 0.0F}}, {{150.0F, 150.0F, 0.0F}}) > 0,
          "raster: partly off-screen triangle draws its visible part");

    // Two triangles sharing the diagonal must fill the screen with no gaps
    const Pixel red{255, 0, 0};
    FrameBuffer frameBuffer(300, 200);
    rasterizeTriangle(frameBuffer, {{0.0F, 0.0F, 0.0F}}, {{300.0F, 0.0F, 0.0F}}, {{0.0F, 200.0F, 0.0F}}, red, gNoCull);
    rasterizeTriangle(frameBuffer, {{300.0F, 0.0F, 0.0F}}, {{300.0F, 200.0F, 0.0F}}, {{0.0F, 200.0F, 0.0F}}, red, gNoCull);
    check(countPixels(frameBuffer, red) == 300 * 200,
          "raster: two triangles sharing an edge leave no gaps");
}


// ---------------------------------------------------------------------------
// Part B: top-left fill rule. Two triangles share an edge; pixel centres that lie
// exactly on it (E == 0) must be drawn by exactly ONE of them.
// ---------------------------------------------------------------------------

// Which pixels one triangle covers (true = covered), drawn into its own framebuffer.
std::vector<bool> coverage(uint32_t width, uint32_t height, const RasterVertex& v1, const RasterVertex& v2, const RasterVertex& v3)
{
    const Pixel red{255, 0, 0};
    FrameBuffer frameBuffer(width, height);
    rasterizeTriangle(frameBuffer, v1, v2, v3, red, gNoCull);

    std::vector<bool> covered;
    for (const Pixel& p : frameBuffer.getColorBuffer())
        covered.push_back(p.r == red.r && p.g == red.g && p.b == red.b);
    return covered;
}

// Checks one pair of triangles that share an edge:
//   - triangle A covers exactly expectedA pixels
//   - triangle B covers exactly expectedB pixels
//   - no pixel is covered by both (no double drawing on the shared edge)
void checkSharedEdge(const char* name, uint32_t width, uint32_t height,
                     const RasterVertex& a1, const RasterVertex& a2, const RasterVertex& a3,
                     const RasterVertex& b1, const RasterVertex& b2, const RasterVertex& b3,
                     int expectedA, int expectedB)
{
    const std::vector<bool> a = coverage(width, height, a1, a2, a3);
    const std::vector<bool> b = coverage(width, height, b1, b2, b3);

    int countA = 0, countB = 0, both = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        countA += a[i];
        countB += b[i];
        both   += a[i] && b[i];
    }

    std::println("     {}: A = {}, B = {}, both = {}", name, countA, countB, both);
    check(countA == expectedA, std::format("{}: A covers {} pixels", name, expectedA).c_str());
    check(countB == expectedB, std::format("{}: B covers {} pixels", name, expectedB).c_str());
    check(both == 0,           std::format("{}: no pixel drawn twice", name).c_str());
}

void testFillRule()
{
    // 1. Square split along its diagonal. The diagonal is a LEFT edge of A (lower-right)
    //    and a right edge of B (upper-left), so A gets the 8 diagonal pixels.
    checkSharedEdge("fill rule, diagonal", 8, 8,
                    {{0.0F, 0.0F, 0.0F}}, {{8.0F, 0.0F, 0.0F}}, {{8.0F, 8.0F, 0.0F}},     // A: lower-right
                    {{0.0F, 0.0F, 0.0F}}, {{8.0F, 8.0F, 0.0F}}, {{0.0F, 8.0F, 0.0F}},     // B: upper-left
                    36, 28);

    // 2. Shared VERTICAL edge at x = 4.5 (through the centres of column 4).
    //    It is a LEFT edge of the right triangle, so the right triangle gets column 4.
    checkSharedEdge("fill rule, vertical edge", 9, 9,
                    {{4.5F, 0.0F, 0.0F}}, {{4.5F, 8.0F, 0.0F}}, {{0.0F, 4.0F, 0.0F}},     // A: left of the edge
                    {{4.5F, 0.0F, 0.0F}}, {{9.0F, 4.0F, 0.0F}}, {{4.5F, 8.0F, 0.0F}},     // B: right of the edge
                    12, 20);

    // 3. Shared HORIZONTAL edge at y = 4.5 (through the centres of row 4).
    //    It is a TOP edge of the lower triangle, so the lower triangle gets row 4.
    checkSharedEdge("fill rule, horizontal edge", 9, 9,
                    {{0.0F, 4.5F, 0.0F}}, {{8.0F, 4.5F, 0.0F}}, {{4.0F, 9.0F, 0.0F}},     // A: above the edge
                    {{0.0F, 4.5F, 0.0F}}, {{4.0F, 0.0F, 0.0F}}, {{8.0F, 4.5F, 0.0F}},     // B: below the edge
                    12, 20);

    // 4. Same diagonal square, but both triangles given CLOCKWISE: the result must not change.
    checkSharedEdge("fill rule, diagonal (clockwise input)", 8, 8,
                    {{0.0F, 0.0F, 0.0F}}, {{8.0F, 8.0F, 0.0F}}, {{8.0F, 0.0F, 0.0F}},
                    {{0.0F, 0.0F, 0.0F}}, {{0.0F, 8.0F, 0.0F}}, {{8.0F, 8.0F, 0.0F}},
                    36, 28);
}


void testSharedEdgeOrder()
{
    FrameBuffer frameBuffer(200, 200);
    

    //dark grey background
    frameBuffer.clear(Pixel{30u, 30u, 30u});
    rasterizeTriangle(frameBuffer, {{0.0F, 0.0F, 0.0F}}, {{200.0F, 0.0F, 0.0F}}, {{200.0F, 200.0F, 0.0F}}, {0, 0u, 255u}, gNoCull);
    rasterizeTriangle(frameBuffer, {{0.0F, 0.0F, 0.0F}}, {{200.0F, 200.0F, 0.0F}}, {{0.0F, 200.0F, 0.0F}}, {0, 255u, 0u}, gNoCull);
    write(OUTPUT_DIR"/tests/shared_edge_AB.ppm", 200, 200, frameBuffer.getColorBuffer());

    // The diagonal belongs to A (blue) by the top-left rule, whatever the draw order
    check(countPixels(frameBuffer, {0u, 0u, 255u}) == 20'100, "shared edge AB: blue triangle pixel count");
    check(countPixels(frameBuffer, {0u, 255u, 0u}) == 19'900, "shared edge AB: green triangle pixel count");
    check(countPixels(frameBuffer, {30u, 30u, 30u}) == 0, "shared edge AB: no background pixels");



    frameBuffer.clear(Pixel{30u, 30u, 30u});
    rasterizeTriangle(frameBuffer, {{0.0F, 0.0F, 0.0F}}, {{200.0F, 200.0F, 0.0F}}, {{0.0F, 200.0F, 0.0F}}, {0, 255u, 0u}, gNoCull);
    rasterizeTriangle(frameBuffer, {{0.0F, 0.0F, 0.0F}}, {{200.0F, 0.0F, 0.0F}}, {{200.0F, 200.0F, 0.0F}}, {0, 0u, 255u}, gNoCull);    
    write(OUTPUT_DIR"/tests/shared_edge_BA.ppm", 200, 200, frameBuffer.getColorBuffer());

    
    check(countPixels(frameBuffer, {0u, 0u, 255u}) == 20'100, "shared edge: blue triangle pixel count");
    check(countPixels(frameBuffer, {0u, 255u, 0u}) == 19'900, "shared edge: green triangle pixel count");
    check(countPixels(frameBuffer, {30u, 30u, 30u}) == 0, "shared edge: no background pixels");

}



void testGradient()
{
    FrameBuffer frameBuffer(300, 200);
    // Fills the framebuffer with the gradient (does not test anything itself)
    auto fillGradient = [](FrameBuffer& frameBuffer)
    {
        Pixel colorWidthEnd{255u, 0u, 0u};
        Pixel colorHeightEnd{0u, 255u, 0u};
        for (uint32_t y{0}; y < frameBuffer.getHeight(); ++y)
        {
            for (uint32_t x{0}; x < frameBuffer.getWidth(); ++x)
            {
                const std::float_t widthWeight = static_cast<std::float_t>(x) / static_cast<std::float_t>(frameBuffer.getWidth() - 1);
                const std::float_t heightWeight = static_cast<std::float_t>(y) / static_cast<std::float_t>(frameBuffer.getHeight() - 1);
                const Pixel colorWidthWeightage{
                    static_cast<std::uint8_t>(colorWidthEnd.r * widthWeight),
                    static_cast<std::uint8_t>(colorWidthEnd.g * widthWeight),
                    static_cast<std::uint8_t>(colorWidthEnd.b * widthWeight)
                };
                const Pixel colorHeightWeightage{
                    static_cast<std::uint8_t>(colorHeightEnd.r * heightWeight),
                    static_cast<std::uint8_t>(colorHeightEnd.g * heightWeight),
                    static_cast<std::uint8_t>(colorHeightEnd.b * heightWeight)
                };
                const Pixel color{
                    static_cast<std::uint8_t>(std::min(static_cast<int>(colorWidthWeightage.r) + colorHeightWeightage.r, 255)),
                    static_cast<std::uint8_t>(std::min(static_cast<int>(colorWidthWeightage.g) + colorHeightWeightage.g, 255)),
                    static_cast<std::uint8_t>(std::min(static_cast<int>(colorWidthWeightage.b) + colorHeightWeightage.b, 255))
                };
                frameBuffer.setPixel(x, y, color);
            }
        }
    };

    fillGradient(frameBuffer);
    check(write(OUTPUT_DIR"/tests/gradientTest.ppm", 300, 200, frameBuffer.getColorBuffer()), "gradient: image written");

    // The real tests: each corner must have the expected colour
    const auto& image = frameBuffer.getColorBuffer();
    check(image[0] == Pixel{0u, 0u, 0u}, "gradient: (0,0) is black");
    check(image[299] == Pixel{255u, 0u, 0u}, "gradient: (299,0) is red");
    check(image[199 * 300] == Pixel{0u, 255u, 0u}, "gradient: (0,199) is green");
    check(image[199 * 300 + 299] == Pixel{255u, 255u, 0u},
          "gradient: (299,199) is yellow");
}

// Winding must not change WHICH pixels a triangle covers, only whether it is culled.
// The triangles have pixel centres exactly on their edges, so the top-left rule decides
// those pixels: a clockwise triangle must get the same fill-rule result as its CCW twin.
void testWinding()
{
    const Pixel red{255, 0, 0};
    const RenderState cullBack{.cullBack = true, .depthTest = false};
    const RenderState noCull{.cullBack = false, .depthTest = false};

    auto draw = [&](const RasterVertex& a, const RasterVertex& b, const RasterVertex& c, const RenderState& state)
    {
        FrameBuffer frameBuffer(16, 16);
        rasterizeTriangle(frameBuffer, a, b, c, red, state);
        return frameBuffer;
    };
    auto sameImage = [](const FrameBuffer& x, const FrameBuffer& y)
    {
        const auto& p = x.getColorBuffer();
        const auto& q = y.getColorBuffer();
        for (std::size_t i = 0; i < p.size(); ++i)
        {
            if (p[i].r != q[i].r || p[i].g != q[i].g || p[i].b != q[i].b)
                return false;
        }
        return true;
    };

    // Counter-clockwise triangles (y up); swapping the last two corners makes them clockwise.
    const RasterVertex triangles[][3] = {
        {{{1.5F, 1.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}, {{9.5F, 1.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}, {{1.5F, 9.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}},     // right angle, pixel centres on all 3 edges
        {{{2.5F, 2.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}, {{10.5F, 6.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}, {{4.5F, 12.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}},   // no horizontal or vertical edge
        {{{0.5F, 8.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}, {{8.5F, 0.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}, {{12.5F, 12.5F, 0.0F}, 1.0F, {0.0F, 0.0F}}},   // long diagonal edge
    };

    for (std::size_t i = 0; i < std::size(triangles); ++i)
    {
        const RasterVertex& a = triangles[i][0];
        const RasterVertex& b = triangles[i][1];
        const RasterVertex& c = triangles[i][2];

        const FrameBuffer ccw = draw(a, b, c, noCull);
        const FrameBuffer cw  = draw(a, c, b, noCull);
        check(countPixels(ccw, red) > 0,
              std::format("winding {}: CCW triangle draws pixels", i).c_str());
        check(sameImage(ccw, cw),
              std::format("winding {}: CW and CCW cover the same pixels (culling off)", i).c_str());

        check(sameImage(draw(a, b, c, cullBack), ccw),
              std::format("winding {}: culling on, CCW (front) still drawn", i).c_str());
        check(countPixels(draw(a, c, b, cullBack), red) == 0,
              std::format("winding {}: culling on, CW (back) draws nothing", i).c_str());
    }
}

// Depth: interpolation (which weight belongs to which vertex), the depth test, and clearing.
void testDepth()
{
    const Pixel red{255, 0, 0};
    const Pixel blue{0, 0, 255};
    const Pixel grey{40, 40, 40};
    const RenderState depthOn{.cullBack = false, .depthTest = true};
    const RenderState depthOff{.cullBack = false, .depthTest = false};
    auto near = [](float a, float b) { return std::fabs(a - b) < 0.02F; };

    // 1. Interpolation: each corner has its own depth, the pixel next to a corner must be close to it.
    //    Catches weights paired with the wrong vertex (e1 = edge(v1, v2) belongs to v3).
    {
        FrameBuffer frameBuffer(100, 100);
        rasterizeTriangle(frameBuffer, {0.0F, 0.0F, 0.1F}, {100.0F, 0.0F, 0.5F}, {0.0F, 100.0F, 0.9F}, red, depthOn);
        check(near(frameBuffer.getDepth(0, 0), 0.1F),  "depth: pixel at v1 has v1's depth (0.1)");
        check(near(frameBuffer.getDepth(98, 0), 0.5F), "depth: pixel at v2 has v2's depth (0.5)");
        check(near(frameBuffer.getDepth(0, 98), 0.9F), "depth: pixel at v3 has v3's depth (0.9)");
        // Centroid of the triangle: average of the three depths
        check(near(frameBuffer.getDepth(33, 33), 0.5F), "depth: centroid has the average depth (0.5)");

        // Same triangle given clockwise (culling off): the vertex swap must carry the depths along.
        FrameBuffer clockwise(100, 100);
        rasterizeTriangle(clockwise, {0.0F, 0.0F, 0.1F}, {0.0F, 100.0F, 0.9F}, {100.0F, 0.0F, 0.5F}, red, depthOn);
        check(clockwise.getDepthBuffer() == frameBuffer.getDepthBuffer(),
              "depth: clockwise input gives the same depth buffer (depths swapped with vertices)");
    }

    // Two overlapping triangles: a big near one (depth 0.2) and a big far one (depth 0.8).
    const RasterVertex n1{{0.0F, 0.0F, 0.2F}, 1.0F, {0.0F, 0.0F}}, n2{{20.0F, 0.0F, 0.2F}, 1.0F, {0.0F, 0.0F}}, n3{{0.0F, 20.0F, 0.2F}, 1.0F, {0.0F, 0.0F}};
    const RasterVertex f1{{0.0F, 0.0F, 0.8F}, 1.0F, {0.0F, 0.0F}}, f2{{20.0F, 0.0F, 0.8F}, 1.0F, {0.0F, 0.0F}}, f3{{0.0F, 20.0F, 0.8F}, 1.0F, {0.0F, 0.0F}};
    auto drawPair = [&](bool nearFirst, const RenderState& state)
    {
        FrameBuffer frameBuffer(20, 20);
        frameBuffer.clear(grey);
        if (nearFirst)
        {
            rasterizeTriangle(frameBuffer, n1, n2, n3, red, state);
            rasterizeTriangle(frameBuffer, f1, f2, f3, blue, state);
        }
        else
        {
            rasterizeTriangle(frameBuffer, f1, f2, f3, blue, state);
            rasterizeTriangle(frameBuffer, n1, n2, n3, red, state);
        }
        return frameBuffer;
    };

    // 2. Depth test on: the near triangle wins in both draw orders.
    const FrameBuffer nearFirst = drawPair(true, depthOn);
    const FrameBuffer farFirst = drawPair(false, depthOn);
    check(countPixels(nearFirst, red) > 0 && countPixels(nearFirst, blue) == 0,
          "depth on: near triangle hides the far one (near drawn first)");
    check(nearFirst.getColorBuffer() == farFirst.getColorBuffer(),
          "depth on: same image in both draw orders");

    // 3. Depth test off: the last triangle drawn wins (the Milestone 3 behaviour).
    const FrameBuffer offNearFirst = drawPair(true, depthOff);
    check(countPixels(offNearFirst, blue) > 0 && countPixels(offNearFirst, red) == 0,
          "depth off: last drawn wins (far drawn last covers near)");

    // 4. Equal depth with GL_LESS: the first triangle keeps the pixel.
    {
        FrameBuffer frameBuffer(20, 20);
        rasterizeTriangle(frameBuffer, n1, n2, n3, red, depthOn);
        rasterizeTriangle(frameBuffer, n1, n2, n3, blue, depthOn);
        check(countPixels(frameBuffer, red) > 0 && countPixels(frameBuffer, blue) == 0,
              "depth: equal depth keeps the first triangle (less, not less-or-equal)");
    }

    // 5. clear() resets depth to 1.0, so a new frame is not tested against the old one.
    {
        FrameBuffer frameBuffer(20, 20);
        rasterizeTriangle(frameBuffer, n1, n2, n3, red, depthOn);
        frameBuffer.clear(grey);
        rasterizeTriangle(frameBuffer, f1, f2, f3, blue, depthOn);
        check(countPixels(frameBuffer, blue) > 0 && countPixels(frameBuffer, red) == 0,
              "depth: clear() resets depth, far triangle draws in the new frame");
    }
}

void testTexture()
{
    const Pixel white{255, 255, 255};
    const Pixel blue{0, 0, 255};
    const uint32_t width = 64;
    const uint32_t height = 64;
    const Texture texture = makeCheckerboard(width, height, 8, white, blue);
    check(texture.getTexel(0, 0) == white && texture.getTexel(8, 0) == blue &&
          texture.getTexel(0, 8) == blue && texture.getTexel(8, 8) == white,
          "texture: checkerboard alternates colors by cell");

     const char* path = OUTPUT_DIR"/tests/checkboard.ppm";
    check(write(path, width, height, texture.getImage()), "ppm: write succeeds");
}

// Texture unit: nearest / bilinear filtering and repeat / clamp wrapping on a 2x2 texture.
// Texels (row 0 = bottom): (0,0) black, (1,0) white, (0,1) white, (1,1) black.
// Texel centres are at u, v = 0.25 and 0.75.
void testSampler()
{
    const Pixel black{0, 0, 0};
    const Pixel white{255, 255, 255};
    const Pixel grey{128, 128, 128};   // 127.5 rounded to nearest
    const Texture texture = makeCheckerboard(2, 2, 1, black, white);

    const SamplerState nearestRepeat{.wrapU = WrapMode::Repeat, .wrapV = WrapMode::Repeat, .filter = FilterMode::Nearest};
    const SamplerState nearestClamp{.wrapU = WrapMode::Clamp, .wrapV = WrapMode::Clamp, .filter = FilterMode::Nearest};
    const SamplerState bilinearRepeat{.wrapU = WrapMode::Repeat, .wrapV = WrapMode::Repeat, .filter = FilterMode::Bilinear};
    const SamplerState bilinearClamp{.wrapU = WrapMode::Clamp, .wrapV = WrapMode::Clamp, .filter = FilterMode::Bilinear};

    // Nearest: the texel that contains the point
    check(sampleNearest(texture, nearestRepeat, 0.25F, 0.25F) == black, "sampler: nearest (0.25,0.25) = texel (0,0) black");
    check(sampleNearest(texture, nearestRepeat, 0.75F, 0.25F) == white, "sampler: nearest (0.75,0.25) = texel (1,0) white");

    // Wrap modes with nearest
    check(sampleNearest(texture, nearestRepeat, 1.25F, 0.25F) == black, "sampler: nearest repeat (1.25,0.25) = same as 0.25, black");
    check(sampleNearest(texture, nearestRepeat, -0.25F, 0.25F) == white, "sampler: nearest repeat (-0.25,0.25) = same as 0.75, white");
    check(sampleNearest(texture, nearestClamp, 1.25F, 0.25F) == white, "sampler: nearest clamp (1.25,0.25) = edge texel (1,0) white");
    check(sampleNearest(texture, nearestClamp, -0.25F, 0.25F) == black, "sampler: nearest clamp (-0.25,0.25) = edge texel (0,0) black");

    // Bilinear: exactly on a texel centre, halfway between two, and the middle of all four
    check(sampleBilinear(texture, bilinearRepeat, 0.25F, 0.25F) == black, "sampler: bilinear on texel centre (0.25,0.25) = black, weight 1");
    check(sampleBilinear(texture, bilinearRepeat, 0.5F, 0.25F) == grey, "sampler: bilinear (0.5,0.25) = halfway black/white = 128");
    check(sampleBilinear(texture, bilinearRepeat, 0.5F, 0.5F) == grey, "sampler: bilinear (0.5,0.5) = average of all 4 = 128");

    // Bilinear at the edge: repeat blends with the opposite column, clamp does not
    check(sampleBilinear(texture, bilinearRepeat, 0.0F, 0.25F) == grey, "sampler: bilinear repeat (0.0,0.25) blends with opposite edge = 128");
    check(sampleBilinear(texture, bilinearClamp, 0.0F, 0.25F) == black, "sampler: bilinear clamp (0.0,0.25) has no outside neighbour = black");

    // wrapCoordinate on its own, size 64. (A 2x2 texture cannot catch a wrong repeat formula:
    // for size 2, even abs(i % 2) happens to give the right answer.)
    struct WrapCase { int32_t i; uint32_t clamp, repeat, mirrored; };
    const WrapCase wrapCases[] = {
        {5, 5, 5, 5}, {63, 63, 63, 63}, {64, 63, 0, 63}, {150, 63, 22, 22},
        {-1, 0, 63, 0}, {-64, 0, 0, 63}, {-65, 0, 63, 63}, {127, 63, 63, 0},
    };
    for (const WrapCase& c : wrapCases)
    {
        check(wrapCoordinate(c.i, 64, WrapMode::Clamp) == c.clamp,
              std::format("wrap: clamp({}) = {}", c.i, c.clamp).c_str());
        check(wrapCoordinate(c.i, 64, WrapMode::Repeat) == c.repeat,
              std::format("wrap: repeat({}) = {}", c.i, c.repeat).c_str());
        check(wrapCoordinate(c.i, 64, WrapMode::MirroredRepeat) == c.mirrored,
              std::format("wrap: mirrored({}) = {}", c.i, c.mirrored).c_str());
    }
}

// Milestone 6 Part A: mip chain (box filter, truncating average)
void testMipmap()
{
    const Mipmap checker(makeCheckerboard(64, 64, 8, Pixel{255u, 255u, 255u}, Pixel{0u, 0u, 255u}));
    check(checker.getLevelCount() == 7, "mipmap: 64x64 has 7 levels");
    check(checker.getLevel(6).getWidth() == 1 && checker.getLevel(6).getHeight() == 1, "mipmap: last level is 1x1");
    check(checker.getLevel(3).getTexel(0, 0) == Pixel{255u, 255u, 255u} &&
          checker.getLevel(3).getTexel(1, 0) == Pixel{0u, 0u, 255u}, "mipmap: level 3 still has 1-texel cells");
    check(checker.getLevel(4).getTexel(0, 0) == Pixel{127u, 127u, 255u} &&
          checker.getLevel(4).getTexel(3, 3) == Pixel{127u, 127u, 255u}, "mipmap: level 4 is flat (127,127,255)");
    check(checker.getLevel(6).getTexel(0, 0) == Pixel{127u, 127u, 255u}, "mipmap: level 6 is (127,127,255)");

    // Hand-made 4x4 (rows from y = 0): every 2x2 block averages to one texel of level 1
    const uint8_t values[4][4] = {{0, 0, 255, 255}, {0, 255, 255, 255}, {255, 255, 0, 0}, {255, 255, 0, 0}};
    Texture small(4, 4);
    for (uint32_t y = 0; y < 4; ++y)
        for (uint32_t x = 0; x < 4; ++x)
            small.setTexel(x, y, Pixel{values[y][x], values[y][x], values[y][x]});
    const Mipmap chain(small);
    check(chain.getLevel(1).getTexel(0, 0).r == 63, "mipmap: 4x4 block (0,0) = (0+0+0+255)/4 = 63");
    check(chain.getLevel(1).getTexel(1, 0).r == 255, "mipmap: 4x4 block (1,0) = 255");
    check(chain.getLevel(1).getTexel(0, 1).r == 255, "mipmap: 4x4 block (0,1) = 255");
    check(chain.getLevel(1).getTexel(1, 1).r == 0, "mipmap: 4x4 block (1,1) = 0");
    check(chain.getLevel(2).getTexel(0, 0).r == 143, "mipmap: 4x4 level 2 = (63+255+255+0)/4 = 143");

    bool threw = false;
    try { (void)checker.getLevel(7); } catch (const std::out_of_range&) { threw = true; }
    check(threw, "mipmap: getLevel(7) of 7 levels throws");
    threw = false;
    try { const Mipmap tooBig(Texture(32768, 1)); } catch (const std::length_error&) { threw = true; }
    check(threw, "mipmap: 32768 wide (16 levels) is rejected");
}

// Milestone 6 Part B: level of detail from UV derivatives (64 x 64 texture)
void testLod()
{
    const Mipmap mipmap(Texture(64, 64));
    // Screen-aligned square of S pixels showing UV 0..1: du/dx = dv/dy = 1/S
    for (const auto& [size, expected] : {std::pair{16.0F, 2.0F}, {32.0F, 1.0F}, {64.0F, 0.0F}, {128.0F, -1.0F}})
    {
        const float_t step = 1.0F / size;
        check(computeLod(mipmap, Derivatives{step, 0.0F, 0.0F, step}) == expected,
              std::format("lod: {}x{} square = {}", size, size, expected).c_str());
    }
    // rho uses the LONGER footprint side: 2 texels across, 8 texels up -> log2(8) = 3
    check(computeLod(mipmap, Derivatives{2.0F / 64.0F, 0.0F, 0.0F, 8.0F / 64.0F}) == 3.0F, "lod: anisotropic uses longer side");
    // Rotated 45 degrees: step of (2.828, 2.828) texels has length 4 -> 2
    const float_t diagonal = 4.0F / std::sqrt(2.0F) / 64.0F;
    check(std::abs(computeLod(mipmap, Derivatives{diagonal, diagonal, -diagonal, diagonal}) - 2.0F) < 1e-5F, "lod: rotated footprint");
    // Non-square texture: du is scaled by the width, dv by the height
    const Mipmap wide(Texture(64, 16));
    check(computeLod(wide, Derivatives{4.0F / 64.0F, 0.0F, 0.0F, 4.0F / 16.0F}) == 2.0F, "lod: 64x16 texture scales u by W and v by H");
}

// Milestone 6 Part C: level-colour debug view.
// Every mip level is one solid colour, so the colour on screen shows which level each pixel
// read (= a picture of lambda). Long floor: 100 x 100 floor, camera 3 above it, fovY 60, 400 x 300.
// Images: out/tests/levels-MipNearest.ppm, out/tests/levels-Trilinear.ppm
// Compare with explanation/images/milestone6/06_ref_levels_mipnearest.png and 07_ref_levels_trilinear.png
void testMipLevels()
{
    constexpr std::array<Pixel, 7> levelColours{{
        {230,  60,  60},   // level 0 (64x64) red
        { 60, 180,  60},   // level 1 (32x32) green
        { 60,  90, 230},   // level 2 (16x16) blue
        {240, 220,  40},   // level 3 (8x8)   yellow
        {200,  60, 200},   // level 4 (4x4)   magenta
        { 40, 200, 200},   // level 5 (2x2)   cyan
        {255, 255, 255},   // level 6 (1x1)   white
    }};
    constexpr Pixel sky{100u, 140u, 200u};

    // Debug texture: 7 hand-made levels (64, 32, ..., 1), each filled with its colour
    std::vector<Texture> levels;
    for (uint32_t level = 0; level < levelColours.size(); ++level)
    {
        const uint32_t size = 64u >> level;
        Texture solid(size, size);
        for (uint32_t y = 0; y < size; ++y)
            for (uint32_t x = 0; x < size; ++x)
                solid.setTexel(x, y, levelColours[level]);
        levels.push_back(std::move(solid));
    }
    const Mipmap debugMipmap(std::move(levels));

    const std::optional<Mesh> quad = loadObj(ASSETS_DIR"/quad.obj");
    check(quad.has_value(), "mip levels: quad.obj loaded");
    if (!quad.has_value())
        return;

    constexpr uint32_t width = 400;
    constexpr uint32_t height = 300;
    const float_t pi = std::numbers::pi_v<float_t>;
    const Mat4f mvp = Mat4f::perspective(60.0F * pi / 180.0F, static_cast<float_t>(width) / static_cast<float_t>(height), 0.1F, 200.0F)
                    * Mat4f::translate(Vec3f{0.0F, -3.0F, -50.0F}) * Mat4f::scale(Vec3f{50.0F, 1.0F, 50.0F});
    const std::array<Pixel, 1> palette{{{0u, 0u, 0u}}};

    auto render = [&](FilterMode filter, const char* path)
    {
        FrameBuffer frameBuffer(width, height);
        frameBuffer.clear(sky);
        const RenderState state{.cullBack = true, .depthTest = true,
            .sampler = SamplerState{.wrapU = WrapMode::Repeat, .wrapV = WrapMode::Repeat, .filter = filter}};
        drawMesh(frameBuffer, *quad, mvp, palette, state, &debugMipmap);
        write(path, width, height, frameBuffer.getColorBuffer());
        return frameBuffer.getColorBuffer();
    };
    auto levelOf = [&](const Pixel& p) -> int32_t
    {
        for (uint32_t i = 0; i < levelColours.size(); ++i)
            if (levelColours[i] == p)
                return static_cast<int32_t>(i);
        return -1;
    };

    const std::vector<Pixel> mipNearest = render(FilterMode::BilinearMipNearest, OUTPUT_DIR"/tests/levels-MipNearest.ppm");
    const std::vector<Pixel> trilinear = render(FilterMode::Trilinear, OUTPUT_DIR"/tests/levels-Trilinear.ppm");
    auto at = [](const std::vector<Pixel>& image, uint32_t x, uint32_t y) { return image[y * width + x]; };

    // Near the camera (bottom row) a pixel is smaller than a texel: magnification -> level 0
    check(at(mipNearest, 200, 0) == levelColours[0], "mip levels: mip-nearest bottom row is level 0 (magnification)");
    check(at(trilinear, 200, 0) == levelColours[0], "mip levels: trilinear bottom row is level 0 (magnification)");

    // Mip-nearest reads exactly one level per pixel: every floor pixel is one of the 7 colours
    bool onlyLevelColours = true;
    bool trilinearBlends = false;
    for (uint32_t i = 0; i < width * height; ++i)
    {
        if (!(mipNearest[i] == sky) && levelOf(mipNearest[i]) < 0)
            onlyLevelColours = false;
        if (!(trilinear[i] == sky) && levelOf(trilinear[i]) < 0)
            trilinearBlends = true;
    }
    check(onlyLevelColours, "mip levels: mip-nearest shows only pure level colours (hard bands)");
    check(trilinearBlends, "mip levels: trilinear shows blended colours between levels (smooth bands)");

    // Walking up the centre column towards the horizon, the level never goes down and reaches at least 4
    int32_t previous = 0;
    bool increasing = true;
    for (uint32_t y = 0; y < height; ++y)
    {
        const Pixel p = at(mipNearest, 200, y);
        if (p == sky)
            break;
        const int32_t level = levelOf(p);
        if (level < previous)
            increasing = false;
        previous = level;
    }
    check(increasing, "mip levels: level increases towards the horizon (centre column)");
    check(previous >= 4, "mip levels: far floor reaches level 4 or higher");
}

// Milestone 6 Part D: alpha blending (output merger)
void testBlend()
{
    const Pixel red{255u, 0u, 0u};
    const Pixel grey{100u, 100u, 100u};
    check(blend(red, grey, 0.5F) == Pixel{178u, 50u, 50u}, "blend: red over grey at 0.5 = (178,50,50), 177.5 rounds up");
    check(blend(red, grey, 1.0F) == red, "blend: alpha 1 = new colour");
    check(blend(red, grey, 0.0F) == grey, "blend: alpha 0 = old colour unchanged");
    bool sameStaysSame = true;
    for (uint32_t a = 1; a < 100; ++a)
        for (uint32_t c = 0; c < 256; ++c)
        {
            const Pixel p{static_cast<uint8_t>(c), static_cast<uint8_t>(c), static_cast<uint8_t>(c)};
            if (!(blend(p, p, static_cast<float_t>(a) / 100.0F) == p))
                sameStaysSame = false;
        }
    check(sameStaysSame, "blend: a colour over itself never changes (all colours, alpha 0.01..0.99)");

    // Through the rasterizer: a full-screen opaque grey, then a half-transparent red triangle on top
    const RenderState opaque{.cullBack = false, .depthTest = true};
    RenderState glass = opaque;
    glass.blendEnable = true;
    glass.blendFactor = 0.5F;
    glass.depthWrite = false;

    FrameBuffer frameBuffer(10, 10);
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F, 0.5F}, {20.0F, 0.0F, 0.5F}, {0.0F, 20.0F, 0.5F}, grey, opaque);
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F, 0.2F}, {20.0F, 0.0F, 0.2F}, {0.0F, 20.0F, 0.2F}, red, glass);
    check(frameBuffer.getPixel(2, 2) == Pixel{178u, 50u, 50u}, "blend: rasterizer blends glass over the framebuffer");
    check(std::abs(frameBuffer.getDepth(2, 2) - 0.5F) < 1e-6F, "blend: depthWrite off keeps the opaque depth (0.5)");

    // Glass behind the opaque surface fails the depth test: no blend
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F, 0.8F}, {20.0F, 0.0F, 0.8F}, {0.0F, 20.0F, 0.8F}, Pixel{0u, 0u, 255u}, glass);
    check(frameBuffer.getPixel(2, 2) == Pixel{178u, 50u, 50u}, "blend: glass behind opaque is hidden by the depth test");

    // blendEnable off: plain overwrite, as before
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F, 0.1F}, {20.0F, 0.0F, 0.1F}, {0.0F, 20.0F, 0.1F}, red, opaque);
    check(frameBuffer.getPixel(2, 2) == red, "blend: blendEnable off overwrites");
}

// Milestone 6 Part D: front-face culling (pass 1 of transparent convex objects draws only the back faces)
void testCullFront()
{
    const Pixel red{255u, 0u, 0u};
    auto covered = [](const FrameBuffer& frameBuffer)
    {
        uint32_t count = 0;
        for (const Pixel& p : frameBuffer.getColorBuffer())
            if (p == Pixel{255u, 0u, 0u})
                ++count;
        return count;
    };
    const RenderState frontOnly{.cullBack = true, .cullFront = false};
    const RenderState backOnly{.cullBack = false, .cullFront = true};
    const RenderState both{.cullBack = true, .cullFront = true};

    // counter-clockwise = front face, clockwise = back face (same 3 points)
    FrameBuffer a(10, 10);
    rasterizeTriangle(a, {0.0F, 0.0F, 0.0F}, {10.0F, 0.0F, 0.0F}, {0.0F, 10.0F, 0.0F}, red, backOnly);
    check(covered(a) == 0, "cullFront: counter-clockwise (front) triangle is culled");
    FrameBuffer b(10, 10);
    rasterizeTriangle(b, {0.0F, 0.0F, 0.0F}, {0.0F, 10.0F, 0.0F}, {10.0F, 0.0F, 0.0F}, red, backOnly);
    FrameBuffer c(10, 10);
    rasterizeTriangle(c, {0.0F, 0.0F, 0.0F}, {10.0F, 0.0F, 0.0F}, {0.0F, 10.0F, 0.0F}, red, frontOnly);
    check(covered(b) > 0 && covered(b) == covered(c), "cullFront: clockwise (back) triangle drawn, same pixels as the front one with cullBack");
    FrameBuffer d(10, 10);
    rasterizeTriangle(d, {0.0F, 0.0F, 0.0F}, {10.0F, 0.0F, 0.0F}, {0.0F, 10.0F, 0.0F}, red, both);
    rasterizeTriangle(d, {0.0F, 0.0F, 0.0F}, {0.0F, 10.0F, 0.0F}, {10.0F, 0.0F, 0.0F}, red, both);
    check(covered(d) == 0, "cullFront + cullBack: nothing is drawn");
}

int main()
{
    testEdgeFunction();
    testFrameBuffer();
    testRasterizer();
    testFillRule();
    testGradient();
    testSharedEdgeOrder();
    testWinding();
    testDepth();
    testTexture();
    testSampler();
    testMipmap();
    testLod();
    testMipLevels();
    testBlend();
    testCullFront();

    std::println("{} failures", gFailures);
    return gFailures == 0 ? 0 : 1;
}