// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace dubstep {

// Fixed-memory stereo side generator. The dry centre remains untouched;
// the high-passed, delayed side is injected with opposite polarity so an
// L/R mono fold-down cancels it exactly. No allocation or locks in process().
class SpaceSide
{
public:
    void prepare(float sampleRate)
    {
        const float safeRate = std::max(8000.0f, sampleRate);
        highpassAlpha_ = std::exp(-6.28318530718f * 160.0f / safeRate);
        delaySamples_ = std::max(1, std::min(255, static_cast<int>(safeRate * 0.004f + 0.5f)));
        reset();
    }

    void reset()
    {
        delay_.fill(0.0f);
        writeIndex_ = 0;
        previousInput_ = firstStage_ = secondStageInput_ = secondStageOutput_ = 0.0f;
    }

    void process(float centre, float width, float& left, float& right)
    {
        const float first = highpassAlpha_ * (firstStage_ + centre - previousInput_);
        previousInput_ = centre;
        firstStage_ = first;
        const float second = highpassAlpha_ * (secondStageOutput_ + first - secondStageInput_);
        secondStageInput_ = first;
        secondStageOutput_ = second;

        delay_[writeIndex_] = second;
        const unsigned int readIndex =
            (writeIndex_ + 256u - static_cast<unsigned int>(delaySamples_)) & 255u;
        const float side = delay_[readIndex] * std::max(0.0f, std::min(0.15f, width));
        writeIndex_ = (writeIndex_ + 1u) & 255u;
        left = centre + side;
        right = centre - side;
    }

private:
    std::array<float, 256> delay_{};
    unsigned int writeIndex_ = 0;
    int delaySamples_ = 176;
    float highpassAlpha_ = 0.98f;
    float previousInput_ = 0.0f;
    float firstStage_ = 0.0f;
    float secondStageInput_ = 0.0f;
    float secondStageOutput_ = 0.0f;
};

} // namespace dubstep
