#include "PPMFile.h"
#include "FrameBuffer.h"
#include <cmath>
#include <print>
#include <cstdio>

PPMFile::PPMFile()
{

}



bool PPMFile::write(const char* filePath, const FrameBuffer& frameBuffer)
{
    FILE* file = std::fopen(filePath, "wb");
    if (!file)
    {
        std::println(stderr, "Failed to open {} for writing.", filePath);
        return false;
    }
    //-----------------------   PPM format (P6)   -------------------------
    // P6
    // Width Height
    // Max color value
    // Binary RGB pixel
    const uint32_t width = frameBuffer.getWidth();
    const uint32_t height = frameBuffer.getHeight();
    std::fprintf(file, "P6\n%u %u\n255\n", width, height);
    
    for (uint32_t r{height}; r > 0; r--) {          // file rows top → bottom, i.e. y from height−1 to 0
        for (uint32_t c{0}; c < width; ++c) {               
            
            const auto& pixel = frameBuffer.getImage()[(r - 1) * width + c];
            
            std::fputc(pixel.r, file);
            std::fputc(pixel.g, file);
            std::fputc(pixel.b, file);
        }
    }

    std::fclose(file);

    std::println("Wrote {}", filePath);

    return true;
}