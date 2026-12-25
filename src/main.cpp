#include <cstdint>
#include <print>
#include "PPMFile.h"
#include "FrameBuffer.h"
#include "Geometry.h"
#include "Rasterization.h"


bool gradientTest(FrameBuffer& frameBuffer)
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
    return true;
}

int main()
{
    std::println("TinyRenderer");
    
    
    uint32_t width = 300;
    uint32_t height = 200;
    FrameBuffer frameBuffer(width, height);
    
    
    PPMFile ppmFile;
    ppmFile.write(OUTPUT_DIR"/output.ppm", frameBuffer);



    const Vec2 v1{0.0F, 0.0F};
    const Vec2 v2{0.0F, 100.0F};
    const Vec2 v3{200.0F, 0.0F};
    const Pixel color{255, 0, 0};
    
    drawTriangle(frameBuffer, v1, v2, v3, color);
    ppmFile.write(OUTPUT_DIR"/triangle.ppm", frameBuffer);


    // Gradient test
    if(gradientTest(frameBuffer))
    {
        ppmFile.write(OUTPUT_DIR"/gradientTest.ppm", frameBuffer);
    }

    return 0;
}