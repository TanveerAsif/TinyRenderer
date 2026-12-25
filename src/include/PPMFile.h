#pragma once
#include "FrameBuffer.h"

class PPMFile
{    
    public:
        PPMFile();

        bool write(const char* filePath, const FrameBuffer& frameBuffer);

        
};