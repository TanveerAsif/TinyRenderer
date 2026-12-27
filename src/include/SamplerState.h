#pragma once

enum class WrapMode
{
    Repeat,
    Clamp,
    MirroredRepeat
};

enum class FilterMode
{
    Nearest,
    Bilinear,
    Trilinear
};

struct SamplerState
{
    WrapMode wrapU{WrapMode::Repeat};
    WrapMode wrapV{WrapMode::Clamp};
    FilterMode filter{FilterMode::Nearest};
};