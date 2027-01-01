// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

#include "WavetableOsc.h"

namespace dubstep
{

// Per-voice sine ring modulator with DC bias control.
// Bias 0 is classic bipolar ring modulation; Bias 100 is unipolar AM/tremolo.
class RingModVoice
{
public:
    float process(float input, const WavetableBank& bank, float frequencyHz,
                  float sampleRate, float bias, float mix) noexcept
    {
        if (!std::isfinite(input)) input = 0.0f;
        if (!std::isfinite(frequencyHz)) frequencyHz = 20.0f;
        if (!std::isfinite(sampleRate) || sampleRate <= 0.0f)
            return input;
        if (!std::isfinite(bias)) bias = 0.0f;
        if (!std::isfinite(mix)) mix = 0.0f;

        const float maxFrequency = std::max(1.0f, 0.45f * sampleRate);
        frequencyHz = std::max(1.0f, std::min(frequencyHz, maxFrequency));
        bias = std::max(0.0f, std::min(bias, 1.0f));
        mix = std::max(0.0f, std::min(mix, 1.0f));

        phase_ += frequencyHz / sampleRate;
        if (phase_ >= 1.0f)
            phase_ -= 1.0f;

        const float carrier = bank.sampleWrapped(WavetableBank::Sine, 0, phase_);
        const float modulator = carrier + bias;
        const float wet = input * modulator;
        const float output = input + (wet - input) * mix;
        return std::isfinite(output) ? output : 0.0f;
    }

    void reset() noexcept { phase_ = 0.0f; }

private:
    float phase_ = 0.0f;
};

} // namespace dubstep
