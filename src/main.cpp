#include <cstdint>
#include <print>
#include "PPMFile.h"
#include "FrameBuffer.h"
#include "Geometry.h"
#include "Rasterization.h"



int main()
{
    std::println("TinyRenderer");
    
    
    uint32_t width = 300;
    uint32_t height = 200;
    FrameBuffer frameBuffer(width, height);
    frameBuffer.clear(Pixel{0u, 255u, 0u});
    
    
    PPMFile ppmFile;  
    // ToD0 : will remove later
    drawTriangle(frameBuffer, {0.0F, 0.0F}, {0.0F, 100.0F}, {200.0F, 0.0F}, Pixel{255, 0, 0});
    ppmFile.write(OUTPUT_DIR"/triangle.ppm", frameBuffer);    

    return 0;
}