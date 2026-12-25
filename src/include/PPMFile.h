#pragma once
#include <vector>
#include <cstdint>
#include "FrameBuffer.h"

class PPMFile
{    
    public:
        PPMFile();

        bool write(const char* filePath, const std::vector<Pixel>& frameBuffer, uint32_t width, uint32_t height);

        
};