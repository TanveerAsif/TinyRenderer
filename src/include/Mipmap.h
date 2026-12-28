#pragma once


#include "FrameBuffer.h"
#include "Texture.h"
#include <array>
#include <cstdint>
#include <memory>



class Mipmap
{
        static constexpr uint32_t MAX_MIP_LEVELS = 15;

        // can keep as vector to not have level limit but GPU has implement in this way, 
        // that's why prefering array and fixed size implementation
        uint32_t mLevelCount;
        std::array<std::unique_ptr<Texture>, MAX_MIP_LEVELS> mLevels;  
    public:
        Mipmap(const Texture& texture);

        Pixel getTexel(uint32_t level, uint32_t x, uint32_t y) const;

        uint32_t getLevelCount() const;

        const Texture& getLevel(uint32_t level) const;
};