#pragma once
#include "SamplerState.h"

struct RenderState
{
    bool cullBack{false};
    bool depthTest{false};
    SamplerState sampler{};
};