#include "Mipmap.h"
#include "Texture.h"


#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <stdexcept>


Mipmap::Mipmap(const Texture& texture)
{
    const auto width = texture.getWidth();   
    const auto height = texture.getHeight();   

    //const uint32_t maxLevelCount = static_cast<uint32_t>(std::floor(std::log2(std::max(width, height)))) + 1;
    const uint32_t maxLevelCount = static_cast<uint32_t>(std::bit_width(std::max(width, height)));
    if (maxLevelCount > MAX_MIP_LEVELS)
    {
        throw std::length_error("Texture exceeds maximum mipmap levels");
    }

    mLevels[0] = std::make_unique<Texture>(texture);
    mLevelCount = 1;

    auto levelWidth = width;
    auto levelHeight = height;
    while ((levelWidth > 1 || levelHeight > 1))
    {
        levelWidth = std::max(1u, levelWidth / 2);
        levelHeight = std::max(1u, levelHeight / 2);

        Texture levelTexture(levelWidth, levelHeight);
        for (uint32_t row = 0; row < levelHeight; ++row) {
            for (uint32_t col = 0; col < levelWidth; ++col) {
                uint32_t red{0}, green{0}, blue{0};
                uint32_t count = 0;
                for (uint32_t dy = 0; dy < 2; ++dy) {
                    for (uint32_t dx = 0; dx < 2; ++dx) {
                        const uint32_t srcX = col * 2 + dx;
                        const uint32_t srcY = row * 2 + dy;
                        if (srcX < mLevels[mLevelCount - 1]->getWidth() &&
                            srcY < mLevels[mLevelCount - 1]->getHeight()) {
                            const Pixel texel = mLevels[mLevelCount - 1]->getTexel(srcX, srcY);
                            red += texel.r;
                            green += texel.g;
                            blue += texel.b;
                            ++count;
                        }
                    }
                }
                const Pixel average{static_cast<uint8_t>(red / count),
                                    static_cast<uint8_t>(green / count),
                                    static_cast<uint8_t>(blue / count)};
                levelTexture.setTexel(col, row, average);
            }
        
        }


        mLevels[mLevelCount] = std::make_unique<Texture>(std::move(levelTexture));
        ++mLevelCount;
    }
}


Pixel Mipmap::getTexel(uint32_t level, uint32_t x, uint32_t y) const
{
    if (level >= mLevelCount)
    {
        throw std::out_of_range("Mipmap level out of range");
    }
    return mLevels[level]->getTexel(x, y);
}

uint32_t Mipmap::getLevelCount() const
{
    return mLevelCount;
}

const Texture& Mipmap::getLevel(uint32_t level) const
{
    if (level >= mLevelCount)
    {
        throw std::out_of_range("Mipmap level out of range");
    }
    return *mLevels[level];
}