// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace dubstep {

// First-order antiderivative-averaged tanh shaper. ADAA reduces alias energy
// from the nonlinear transfer without a costly oversampling chain. One
// instance per voice; fixed state, no allocation and no denorm-sensitive tails.
class HarmonicLab
{
public:
    void prepare(float sampleRate)
    {
        const float sr = std::max(1.0f, sampleRate);
        dcPole_ = std::exp(-6.2831853071795864769f * 10.0f / sr);
        reset();
    }

    void reset()
    {
        previousInput_ = 0.0f;
        previousDcInput_ = 0.0f;
        previousDcOutput_ = 0.0f;
        primed_ = false;
    }

    // drive is 0..1. Unity is a transparent bypass; the upper range adds
    // progressively denser harmonics with a matched full-scale output trim.
    float process(float input, float drive) 
    {
        const float amount = std::max(0.0f, std::min(1.0f, drive));
        if (amount <= 1.0e-5f)
        {
            // A disabled insert is a true wire: do not filter the oscillator
            // signal or alter sub fundamentals. Clear nonlinear/DC history so
            // re-enabling the stage cannot reuse stale samples.
            previousInput_ = 0.0f;
            previousDcInput_ = 0.0f;
            previousDcOutput_ = 0.0f;
            primed_ = false;
            return input;
        }

        const float cleanInput = dcBlock(input);
        const float gain = 1.0f + amount * 11.0f;
        const float x = std::max(-8.0f, std::min(8.0f, cleanInput)) * gain;
        float shaped = std::tanh(x);
        if (primed_)
        {
            const float delta = x - previousInput_;
            if (std::fabs(delta) > 1.0e-4f)
                shaped = (logCosh(x) - logCosh(previousInput_)) / delta;
            else
                shaped = std::tanh(0.5f * (x + previousInput_));
        }
        previousInput_ = x;
        primed_ = true;
        shaped /= std::max(1.0e-4f, std::tanh(gain));
        // A small drive-linked trim prevents the saturation compensation from
        // turning the stage into an uncontrolled level boost.
        shaped *= (1.0f - 0.15f * amount);
        return shaped;
    }

private:
    static float logCosh(float x)
    {
        const float a = std::fabs(x);
        return a + std::log1p(std::exp(-2.0f * a)) - 0.6931471805599453f;
    }

    float dcBlock(float input)
    {
        const float output = input - previousDcInput_ + dcPole_ * previousDcOutput_;
        previousDcInput_ = input;
        previousDcOutput_ = output;
        return output;
    }

    float previousInput_ = 0.0f;
    float previousDcInput_ = 0.0f;
    float previousDcOutput_ = 0.0f;
    float dcPole_ = 0.0f;
    bool primed_ = false;
};

} // namespace dubstep
