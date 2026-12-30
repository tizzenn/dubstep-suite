// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>

namespace dubstep {
namespace macros {

struct Input
{
    float weight = 0.0f;
    float bite = 0.0f;
    float motion = 0.0f;
    float growl = 0.0f;
    float space = 0.0f;
    float grit = 0.0f;
    float sub = 0.0f;
    float shape = 50.0f;
};

struct Mapping
{
    float oscillatorGain = 1.0f;
    float filterCutoffOctaves = 0.0f;
    float fmAmountAdd = 0.0f;
    float lfoDepthAdd = 0.0f;
    float filterResonanceAdd = 0.0f;
    float spaceWidth = 0.0f;
    float driveAdd = 0.0f;
    float subLevelAdd = 0.0f;
    float oscillatorBalance = 0.0f;
};

inline float unit(float value)
{
    return std::max(0.0f, std::min(1.0f, value * 0.01f));
}

inline Mapping map(const Input& input)
{
    const float weight = unit(input.weight);
    const float bite = unit(input.bite);
    const float motion = unit(input.motion);
    const float growl = unit(input.growl);
    const float space = unit(input.space);
    const float grit = unit(input.grit);
    const float sub = unit(input.sub);
    const float shape = std::max(-1.0f, std::min(1.0f, (input.shape - 50.0f) * 0.02f));

    Mapping result;
    result.oscillatorGain = 1.0f + 0.20f * weight;
    result.filterCutoffOctaves = -0.50f * weight + 0.75f * bite;
    result.fmAmountAdd = 0.30f * bite;
    result.lfoDepthAdd = 0.35f * motion;
    result.filterResonanceAdd = 0.20f * growl;
    result.spaceWidth = 0.15f * space;
    result.driveAdd = 0.35f * grit;
    result.subLevelAdd = 0.35f * sub;
    result.oscillatorBalance = 0.25f * shape;
    return result;
}

} // namespace macros
} // namespace dubstep
