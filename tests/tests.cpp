#include "FrameBuffer.h"
#include "PPMFile.h"
#include "Rasterization.h"
#include <cstdio>
#include <format>
#include <print>
#include <string>
#include <vector>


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
    for (const Pixel& p : frameBuffer.getImage())
    {
        if (p.r == color.r && p.g == color.g && p.b == color.b)
            ++count;
    }
    return count;
}

// Draws one triangle into a fresh framebuffer and returns how many pixels it covered.
int coveredPixels(uint32_t width, uint32_t height, const Vec2f& v1, const Vec2f& v2, const Vec2f& v3)
{
    const Pixel red{255, 0, 0};
    FrameBuffer frameBuffer(width, height);
    rasterizeTriangle(frameBuffer, v1, v2, v3, red);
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
    const auto& image = frameBuffer.getImage();
    check(image[0].r == 255, "framebuffer: (0,0) is index 0");
    check(image[2 * 4 + 3].b == 255, "framebuffer: (3,2) is index 2*4+3 = 11");

    // Out-of-range writes must be ignored (-1 becomes a huge uint32_t, so it is rejected too)
    frameBuffer.setPixel(4, 0, marker);
    frameBuffer.setPixel(0, 3, marker);
    frameBuffer.setPixel(static_cast<uint32_t>(-1), 0, marker);
    check(countPixels(frameBuffer, marker) == 0, "framebuffer: out-of-range setPixel is ignored");

    // Write the file and read the raw bytes back
    PPMFile ppmFile;
    const char* path = OUTPUT_DIR"/tests/framebuffer.ppm";
    check(ppmFile.write(path, frameBuffer), "ppm: write succeeds");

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
    check(coveredPixels(12, 9, {1.5F, 0.8F}, {10.8F, 3.4F}, {3.6F, 8.4F}) == 33,
          "raster: Figure 6 covers 33 pixels");
    check(coveredPixels(12, 9, {1.5F, 0.8F}, {3.6F, 8.4F}, {10.8F, 3.4F}) == 33,
          "raster: reversed winding covers the same 33 pixels");

    // Sampling at the pixel centre (x + 0.5, y + 0.5)
    // Part A: the centres of pixels (2,1) and (1,2) lie exactly on the long edge (E == 0),
    // and `E >= 0` includes them -> 3 pixels.
    // Part B: the top-left rule excludes them (right edge) -> 1 pixel.
    check(coveredPixels(4, 4, {1.4F, 1.4F}, {2.6F, 1.4F}, {1.4F, 2.6F}) == 1,
          "raster: tiny triangle around a pixel centre covers 1 pixel");
    check(coveredPixels(300, 200, {0.0F, 0.0F}, {0.0F, 100.0F}, {200.0F, 0.0F}) == 10000,
          "raster: 200x100 right triangle covers exactly its area (10000)");

    // Special cases
    check(coveredPixels(300, 200, {10.0F, 10.0F}, {50.0F, 50.0F}, {90.0F, 90.0F}) == 0,
          "raster: degenerate (collinear) triangle draws nothing");
    check(coveredPixels(300, 200, {-500.0F, -500.0F}, {-400.0F, -500.0F}, {-450.0F, -400.0F}) == 0,
          "raster: fully off-screen triangle draws nothing");
    check(coveredPixels(300, 200, {-50.0F, 50.0F}, {100.0F, -30.0F}, {150.0F, 150.0F}) > 0,
          "raster: partly off-screen triangle draws its visible part");

    // Two triangles sharing the diagonal must fill the screen with no gaps
    const Pixel red{255, 0, 0};
    FrameBuffer frameBuffer(300, 200);
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F}, {300.0F, 0.0F}, {0.0F, 200.0F}, red);
    rasterizeTriangle(frameBuffer, {300.0F, 0.0F}, {300.0F, 200.0F}, {0.0F, 200.0F}, red);
    check(countPixels(frameBuffer, red) == 300 * 200,
          "raster: two triangles sharing an edge leave no gaps");
}


// ---------------------------------------------------------------------------
// Part B: top-left fill rule. Two triangles share an edge; pixel centres that lie
// exactly on it (E == 0) must be drawn by exactly ONE of them.
// ---------------------------------------------------------------------------

// Which pixels one triangle covers (true = covered), drawn into its own framebuffer.
std::vector<bool> coverage(uint32_t width, uint32_t height, const Vec2f& v1, const Vec2f& v2, const Vec2f& v3)
{
    const Pixel red{255, 0, 0};
    FrameBuffer frameBuffer(width, height);
    rasterizeTriangle(frameBuffer, v1, v2, v3, red);

    std::vector<bool> covered;
    for (const Pixel& p : frameBuffer.getImage())
        covered.push_back(p.r == red.r && p.g == red.g && p.b == red.b);
    return covered;
}

// Checks one pair of triangles that share an edge:
//   - triangle A covers exactly expectedA pixels
//   - triangle B covers exactly expectedB pixels
//   - no pixel is covered by both (no double drawing on the shared edge)
void checkSharedEdge(const char* name, uint32_t width, uint32_t height,
                     const Vec2f& a1, const Vec2f& a2, const Vec2f& a3,
                     const Vec2f& b1, const Vec2f& b2, const Vec2f& b3,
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
                    {0.0F, 0.0F}, {8.0F, 0.0F}, {8.0F, 8.0F},     // A: lower-right
                    {0.0F, 0.0F}, {8.0F, 8.0F}, {0.0F, 8.0F},     // B: upper-left
                    36, 28);

    // 2. Shared VERTICAL edge at x = 4.5 (through the centres of column 4).
    //    It is a LEFT edge of the right triangle, so the right triangle gets column 4.
    checkSharedEdge("fill rule, vertical edge", 9, 9,
                    {4.5F, 0.0F}, {4.5F, 8.0F}, {0.0F, 4.0F},     // A: left of the edge
                    {4.5F, 0.0F}, {9.0F, 4.0F}, {4.5F, 8.0F},     // B: right of the edge
                    12, 20);

    // 3. Shared HORIZONTAL edge at y = 4.5 (through the centres of row 4).
    //    It is a TOP edge of the lower triangle, so the lower triangle gets row 4.
    checkSharedEdge("fill rule, horizontal edge", 9, 9,
                    {0.0F, 4.5F}, {8.0F, 4.5F}, {4.0F, 9.0F},     // A: above the edge
                    {0.0F, 4.5F}, {4.0F, 0.0F}, {8.0F, 4.5F},     // B: below the edge
                    12, 20);

    // 4. Same diagonal square, but both triangles given CLOCKWISE: the result must not change.
    checkSharedEdge("fill rule, diagonal (clockwise input)", 8, 8,
                    {0.0F, 0.0F}, {8.0F, 8.0F}, {8.0F, 0.0F},
                    {0.0F, 0.0F}, {0.0F, 8.0F}, {8.0F, 8.0F},
                    36, 28);
}


void testSharedEdgeOrder()
{
    FrameBuffer frameBuffer(200, 200);
    PPMFile ppmFile;

    //dark grey background
    frameBuffer.clear(Pixel{30u, 30u, 30u});
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F}, {200.0F, 0.0F}, {200.0F, 200.0F}, {0, 0u, 255u});
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F}, {200.0F, 200.0F}, {0.0F, 200.0F}, {0, 255u, 0u});
    ppmFile.write(OUTPUT_DIR"/tests/shared_edge_AB.ppm", frameBuffer);

    // The diagonal belongs to A (blue) by the top-left rule, whatever the draw order
    check(countPixels(frameBuffer, {0u, 0u, 255u}) == 20'100, "shared edge AB: blue triangle pixel count");
    check(countPixels(frameBuffer, {0u, 255u, 0u}) == 19'900, "shared edge AB: green triangle pixel count");
    check(countPixels(frameBuffer, {30u, 30u, 30u}) == 0, "shared edge AB: no background pixels");



    frameBuffer.clear(Pixel{30u, 30u, 30u});
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F}, {200.0F, 200.0F}, {0.0F, 200.0F}, {0, 255u, 0u});
    rasterizeTriangle(frameBuffer, {0.0F, 0.0F}, {200.0F, 0.0F}, {200.0F, 200.0F}, {0, 0u, 255u});    
    ppmFile.write(OUTPUT_DIR"/tests/shared_edge_BA.ppm", frameBuffer);

    
    check(countPixels(frameBuffer, {0u, 0u, 255u}) == 20'100, "shared edge: blue triangle pixel count");
    check(countPixels(frameBuffer, {0u, 255u, 0u}) == 19'900, "shared edge: green triangle pixel count");
    check(countPixels(frameBuffer, {30u, 30u, 30u}) == 0, "shared edge: no background pixels");

}



void testGradient()
{
    FrameBuffer frameBuffer(300, 200);
    PPMFile ppmFile;
    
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
    check(ppmFile.write(OUTPUT_DIR"/tests/gradientTest.ppm", frameBuffer), "gradient: image written");

    // The real tests: each corner must have the expected colour
    const auto& image = frameBuffer.getImage();
    check(image[0] == Pixel{0u, 0u, 0u}, "gradient: (0,0) is black");
    check(image[299] == Pixel{255u, 0u, 0u}, "gradient: (299,0) is red");
    check(image[199 * 300] == Pixel{0u, 255u, 0u}, "gradient: (0,199) is green");
    check(image[199 * 300 + 299] == Pixel{255u, 255u, 0u},
          "gradient: (299,199) is yellow");
}

int main()
{
    testEdgeFunction();
    testFrameBuffer();
    testRasterizer();
    testFillRule();
    testGradient();
    testSharedEdgeOrder();

    std::println("{} failures", gFailures);
    return gFailures == 0 ? 0 : 1;
}