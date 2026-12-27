#pragma once
#include "Texture.h"
#include "SamplerState.h"

#include <algorithm>
#include <cmath>
#include <cstdint>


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