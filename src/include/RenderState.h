#pragma once
#include "SamplerState.h"

struct RenderState
{
    bool cullBack{false};
    bool cullFront{false};

    bool depthTest{false};
    SamplerState sampler{};

    bool depthWrite{true};
    bool blendEnable{false};
    float blendFactor{1.0f};        // 1 : opaque, 0 : transparent
};