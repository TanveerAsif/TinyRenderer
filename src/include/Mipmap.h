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
        explicit Mipmap(std::vector<Texture> textures)
        {
            // Step 1: validate the count
            if (textures.empty() || textures.size() > MAX_MIP_LEVELS)
            {
                throw std::invalid_argument("Invalid number of mipmap levels");
            }

            // Step 2: validate the sizes, for i = 1 .. levels.size()-1:
            for (size_t i = 1; i < textures.size(); ++i)
            {
                const uint32_t expectedWidth = std::max(1u, textures[i-1].getWidth() / 2);
                const uint32_t expectedHeight = std::max(1u, textures[i-1].getHeight() / 2);
                if (textures[i].getWidth() != expectedWidth || textures[i].getHeight() != expectedHeight)
                {
                    throw std::invalid_argument("Invalid mipmap level size");
                }
            }

            // Step 3: take ownership, for i = 0 .. levels.size()-1:
            for (size_t i = 0; i < textures.size(); ++i)
            {
                mLevels[i] = std::make_unique<Texture>(std::move(textures[i]));
            }

            // Step 4: mLevelCount = number of levels
            mLevelCount = static_cast<uint32_t>(textures.size());

        }

        Pixel getTexel(uint32_t level, uint32_t x, uint32_t y) const;

        uint32_t getLevelCount() const;

        const Texture& getLevel(uint32_t level) const;


        Texture& getLevel(uint32_t level)
        {
            return *mLevels[level];
        }
};