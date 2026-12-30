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
        previousCharacter_ = -1;
    }

    // drive is 0..1. character: 0=Smooth (tanh), 1=Tube (biased tanh),
    // 2=Round (atan), 3=Hard (hard clip). Every curve uses its own
    // antiderivative for first-order ADAA; no allocation or oversampling.
    float process(float input, float drive, int character = 0) 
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
            previousCharacter_ = -1;
            return input;
        }

        const float cleanInput = dcBlock(input);
        const float gain = 1.0f + amount * 11.0f;
        const float x = std::max(-8.0f, std::min(8.0f, cleanInput)) * gain;
        const int mode = std::max(0, std::min(3, character));
        // ADAA history belongs to a transfer curve. Do not average across
        // two different antiderivatives when the user changes character.
        if (mode != previousCharacter_)
        {
            primed_ = false;
            previousCharacter_ = mode;
        }
        float shaped = transfer(x, mode);
        if (primed_)
        {
            const float delta = x - previousInput_;
            if (std::fabs(delta) > 1.0e-4f)
                shaped = (antiderivative(x, mode) - antiderivative(previousInput_, mode)) / delta;
            else
                shaped = transfer(0.5f * (x + previousInput_), mode);
        }
        previousInput_ = x;
        primed_ = true;
        const float normaliser = std::max(std::fabs(transfer(gain, mode)),
                                               std::fabs(transfer(-gain, mode)));
        shaped /= std::max(1.0e-4f, normaliser);
        // A small drive-linked trim prevents the saturation compensation from
        // turning the stage into an uncontrolled level boost.
        shaped *= (1.0f - 0.15f * amount);
        return shaped;
    }

private:
    static float transfer(float x, int mode)
    {
        switch (mode)
        {
            case 1: // Tube: asymmetric even-harmonic bias, DC removed after the curve.
            {
                constexpr float bias = 0.35f;
                return std::tanh(x + bias) - std::tanh(bias);
            }
            case 2: // Round: smoother, less aggressive atan saturation.
                return (2.0f / 3.14159265358979323846f) * std::atan(2.0f * x);
            case 3: // Hard: bounded clipping with a sharper knee.
                return std::max(-1.0f, std::min(1.0f, x));
            default:
                return std::tanh(x);
        }
    }

    static float antiderivative(float x, int mode)
    {
        switch (mode)
        {
            case 1:
            {
                constexpr float bias = 0.35f;
                return logCosh(x + bias) - logCosh(bias) - x * std::tanh(bias);
            }
            case 2:
            {
                constexpr float scale = 2.0f;
                constexpr float norm = 2.0f / 3.14159265358979323846f;
                const float z = scale * x;
                return norm * (x * std::atan(z) - 0.5f * std::log1p(z * z));
            }
            case 3:
            {
                const float a = std::fabs(x);
                return a <= 1.0f ? 0.5f * x * x : a - 0.5f;
            }
            default:
                return logCosh(x);
        }
    }

    static float logCosh(float x)
    {
        const float a = std::fabs(x);
        // For |x| >= 5 the omitted correction log(1 + exp(-2|x|)) is
        // below 4.6e-5. Avoid exp/log1p in the saturated region, which is
        // common at high drive and especially costly on the MPC ARM32 CPU.
        constexpr float logTwo = 0.6931471805599453f;
        if (a >= 5.0f)
            return a - logTwo;
        return a + std::log1p(std::exp(-2.0f * a)) - logTwo;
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
    int previousCharacter_ = -1;
};

} // namespace dubstep
