// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace dubstep
{

// Per-voice sample-and-hold and signed PCM quantizer.
// Aliasing and quantization distortion are intentional parts of the sound.
class BitcrushVoice
{
public:
    float process(float input, float rateHz, float sampleRate, int bits, float mix) noexcept
    {
        if (!std::isfinite(input)) input = 0.0f;
        if (!std::isfinite(rateHz)) rateHz = 1.0f;
        if (!std::isfinite(sampleRate) || sampleRate <= 0.0f)
            return input;
        if (!std::isfinite(mix)) mix = 0.0f;

        rateHz = std::max(1.0f, std::min(rateHz, sampleRate));
        bits = std::max(4, std::min(bits, 16));
        mix = std::max(0.0f, std::min(mix, 1.0f));

        const float increment = rateHz / sampleRate;
        if (phase_ <= 0.0f)
        {
            heldSample_ = quantize(input, bits);
            phase_ += 1.0f;
        }
        phase_ -= increment;
        if (phase_ < 0.0f)
            phase_ = 0.0f;

        const float output = input + (heldSample_ - input) * mix;
        return std::isfinite(output) ? output : 0.0f;
    }

    void reset() noexcept
    {
        phase_ = 0.0f;
        heldSample_ = 0.0f;
    }

private:
    static float quantize(float input, int bits) noexcept
    {
        const float safeInput = std::max(-1.0f, std::min(input, 1.0f));
        const int scaleInt = 1 << (bits - 1);
        const float scale = static_cast<float>(scaleInt);
        const float code = std::max(-scale, std::min(std::round(safeInput * scale), scale - 1.0f));
        return code / scale;
    }

    float phase_ = 0.0f;
    float heldSample_ = 0.0f;
};

} // namespace dubstep
