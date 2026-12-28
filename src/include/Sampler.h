#pragma once
#include "Mipmap.h"
#include "Texture.h"
#include "SamplerState.h"

#include <algorithm>
#include <cmath>
#include <cstdint>


struct Derivatives
{
    float_t duDx;
    float_t dvDx;
    float_t duDy;
    float_t dvDy;
};


inline uint32_t wrapCoordinate(int32_t coordinate, uint32_t size, WrapMode mode)
{
    const int32_t extent = static_cast<int32_t>(size);
    switch (mode)
    {
        case WrapMode::Repeat:
            return static_cast<uint32_t>((coordinate % extent + extent) % extent);
        case WrapMode::MirroredRepeat:
        {
            const int32_t period = extent * 2;
            const int32_t wrapped = (coordinate % period + period) % period;
            return static_cast<uint32_t>(wrapped < extent ? wrapped : period - 1 - wrapped);
        }
        case WrapMode::Clamp:
        default:
            return static_cast<uint32_t>(std::clamp(coordinate, 0, extent - 1));
    }
}


inline Pixel sampleNearest(const Texture& texture,  const SamplerState& sampler, float_t u, float_t v)
{
    const int32_t x = static_cast<int32_t>(std::floor(u * static_cast<float_t>(texture.getWidth())));
    const int32_t y = static_cast<int32_t>(std::floor(v * static_cast<float_t>(texture.getHeight())));
    
    const uint32_t wrappedX = wrapCoordinate(x, texture.getWidth(), sampler.wrapU);
    const uint32_t wrappedY = wrapCoordinate(y, texture.getHeight(), sampler.wrapV);
    return texture.getTexel(wrappedX, wrappedY);
}


inline Pixel sampleBilinear(const Texture& texture, const SamplerState& sampler, float_t u, float_t v)
{
    const float_t x = u * static_cast<float_t>(texture.getWidth()) - 0.5f;
    const float_t y = v * static_cast<float_t>(texture.getHeight()) - 0.5f;
    const int32_t x0 = static_cast<int32_t>(std::floor(x));
    const int32_t y0 = static_cast<int32_t>(std::floor(y));
    const float_t tx = x - static_cast<float_t>(x0);
    const float_t ty = y - static_cast<float_t>(y0);

    const Pixel c00 = texture.getTexel(wrapCoordinate(x0, texture.getWidth(), sampler.wrapU),
                                      wrapCoordinate(y0, texture.getHeight(), sampler.wrapV));
    const Pixel c10 = texture.getTexel(wrapCoordinate(x0 + 1, texture.getWidth(), sampler.wrapU),
                                      wrapCoordinate(y0, texture.getHeight(), sampler.wrapV));
    const Pixel c01 = texture.getTexel(wrapCoordinate(x0, texture.getWidth(), sampler.wrapU),
                                      wrapCoordinate(y0 + 1, texture.getHeight(), sampler.wrapV));
    const Pixel c11 = texture.getTexel(wrapCoordinate(x0 + 1, texture.getWidth(), sampler.wrapU),
                                      wrapCoordinate(y0 + 1, texture.getHeight(), sampler.wrapV));

    const auto lerp = [](uint8_t a, uint8_t b, float_t t) -> uint8_t
    {
        return static_cast<uint8_t>(std::clamp(std::lround(static_cast<float_t>(a) +
                                                           (static_cast<float_t>(b) - static_cast<float_t>(a)) * t),
                                               0L, 255L));
    };
    return Pixel{
        lerp(lerp(c00.r, c10.r, tx), lerp(c01.r, c11.r, tx), ty),
        lerp(lerp(c00.g, c10.g, tx), lerp(c01.g, c11.g, tx), ty),
        lerp(lerp(c00.b, c10.b, tx), lerp(c01.b, c11.b, tx), ty)
    };
}


inline float_t computeLod(const Mipmap& mipmap, const Derivatives& derivatives)
{
    const float_t mipWidth = static_cast<float_t>(mipmap.getLevel(0).getWidth());
    const float_t mipHeight = static_cast<float_t>(mipmap.getLevel(0).getHeight());
    const float_t rho = std::max(
        std::hypot(derivatives.duDx * mipWidth, derivatives.dvDx * mipHeight),
        std::hypot(derivatives.duDy * mipWidth, derivatives.dvDy * mipHeight));
    return std::log2(rho);
}


inline Pixel sampleMipmap(const Mipmap& mipmap, const SamplerState& sampler, float_t u, float_t v, const Derivatives& derivatives)
{
    if(sampler.filter == FilterMode::Nearest)
    {
        return sampleNearest(mipmap.getLevel(0), sampler, u, v);
    }
    else if (sampler.filter == FilterMode::Bilinear)
    {
        return sampleBilinear(mipmap.getLevel(0), sampler, u, v);
    }
    else if (sampler.filter == FilterMode::BilinearMipNearest)
    {
        const float_t lod = std::clamp(computeLod(mipmap, derivatives), 0.0f,
                                       static_cast<float_t>(mipmap.getLevelCount() - 1));
        const uint32_t nearestMipLevel = static_cast<uint32_t>(std::round(lod));
        return sampleBilinear(mipmap.getLevel(nearestMipLevel), sampler, u, v);
    }
    else if (sampler.filter == FilterMode::Trilinear)
    {
        const float_t lod = std::clamp(computeLod(mipmap, derivatives), 0.0f,
                                       static_cast<float_t>(mipmap.getLevelCount() - 1));
        const uint32_t mipLevel = static_cast<uint32_t>(std::floor(lod));
        const uint32_t nextMipLevel = std::min(mipLevel + 1, mipmap.getLevelCount() - 1);
        const float_t mipBlend = lod - static_cast<float_t>(mipLevel);
        const Pixel c0 = sampleBilinear(mipmap.getLevel(mipLevel), sampler, u, v);
        const Pixel c1 = sampleBilinear(mipmap.getLevel(nextMipLevel), sampler, u, v);
        const auto lerp = [](uint8_t a, uint8_t b, float_t t) -> uint8_t
        {
            return static_cast<uint8_t>(std::clamp(std::lround(static_cast<float_t>(a) +
                                                               (static_cast<float_t>(b) - static_cast<float_t>(a)) * t),
                                                   0L, 255L));
        };
        return Pixel{
            lerp(c0.r, c1.r, mipBlend),
            lerp(c0.g, c1.g, mipBlend),
            lerp(c0.b, c1.b, mipBlend)
        };
    }
    return sampleNearest(mipmap.getLevel(0), sampler, u, v);
    
}

    
   
