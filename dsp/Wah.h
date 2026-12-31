// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace dubstep {

// Small, allocation-free building blocks for expressive wah processing.
class WahSweep
{
public:
    // Musical pedal travel is logarithmic in frequency; linear Hz mapping
    // bunches too much of the audible movement at the low end.
    static float frequency(float position, float minHz = 350.0f, float maxHz = 2200.0f)
    {
        const float lo = std::max(20.0f, std::min(18000.0f, minHz));
        const float hi = std::max(lo, std::min(18000.0f, maxHz));
        const float p = clamp01(position);
        return lo * std::pow(hi / lo, p);
    }

    // Resonance is deliberately bounded below self-oscillation.
    static float resonance(float amount, float minQ = 0.55f, float maxQ = 0.92f)
    {
        const float lo = std::max(0.0f, std::min(0.98f, minQ));
        const float hi = std::max(lo, std::min(0.98f, maxQ));
        return lo + (hi - lo) * clamp01(amount);
    }

    // Maps the performance control to a conservative input gain range.
    static float sensitivity(float amount)
    {
        return 0.5f + 3.5f * clamp01(amount);
    }

    static float clamp01(float value)
    {
        if (!std::isfinite(value)) return 0.0f;
        return std::max(0.0f, std::min(1.0f, value));
    }
};

// Per-voice peak follower for Auto-Wah. Attack is configured in prepare();
// release is selected from a precomputed table, so changing it in process()
// requires no allocation or transcendental math.
class WahEnvelopeFollower
{
public:
    static constexpr int kReleaseSteps = 33;
    static constexpr float kMinReleaseMs = 20.0f;
    static constexpr float kMaxReleaseMs = 500.0f;

    void prepare(float sampleRate, float attackMs, float releaseMs)
    {
        const float sr = std::max(1000.0f, std::min(384000.0f, sampleRate));
        attackCoeff_ = coefficient(sr, attackMs);
        for (int i = 0; i < kReleaseSteps; ++i)
        {
            const float ms = kMinReleaseMs +
                (kMaxReleaseMs - kMinReleaseMs) * static_cast<float>(i) /
                static_cast<float>(kReleaseSteps - 1);
            releaseCoefficients_[static_cast<std::size_t>(i)] = coefficient(sr, ms);
        }
        setReleaseMs(releaseMs);
        reset();
    }

    void setReleaseMs(float milliseconds)
    {
        const float ms = std::max(kMinReleaseMs, std::min(kMaxReleaseMs,
            std::isfinite(milliseconds) ? milliseconds : kMinReleaseMs));
        const float position = (ms - kMinReleaseMs) /
            (kMaxReleaseMs - kMinReleaseMs) * static_cast<float>(kReleaseSteps - 1);
        releaseIndex_ = static_cast<std::size_t>(position + 0.5f);
    }

    float process(float input)
    {
        const float level = std::isfinite(input) ? std::fabs(input) : 0.0f;
        const float coeff = level > envelope_
            ? attackCoeff_
            : releaseCoefficients_[releaseIndex_];
        envelope_ = level + coeff * (envelope_ - level);
        if (!std::isfinite(envelope_)) envelope_ = 0.0f;
        return envelope_;
    }

    void reset() { envelope_ = 0.0f; }
    float value() const { return envelope_; }

private:
    static float coefficient(float sampleRate, float milliseconds)
    {
        const float ms = std::max(0.1f, std::min(5000.0f, milliseconds));
        return std::exp(-1.0f / (0.001f * ms * sampleRate));
    }

    std::array<float, kReleaseSteps> releaseCoefficients_{};
    std::size_t releaseIndex_ = 8;
    float attackCoeff_ = 0.0f;
    float envelope_ = 0.0f;
};

} // namespace dubstep
