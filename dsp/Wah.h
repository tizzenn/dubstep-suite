// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace dubstep {

// Small, allocation-free building blocks for an expressive wah prototype.
// This helper does not alter the plugin signal path or expose host parameters yet.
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

    static float clamp01(float value)
    {
        if (!std::isfinite(value)) return 0.0f;
        return std::max(0.0f, std::min(1.0f, value));
    }
};

// Peak envelope follower for a future Auto-Wah. Configure outside process();
// process() is bounded and performs no allocation or transcendental math.
class WahEnvelopeFollower
{
public:
    void prepare(float sampleRate, float attackMs, float releaseMs)
    {
        const float sr = std::max(1000.0f, std::min(384000.0f, sampleRate));
        attackCoeff_ = coefficient(sr, attackMs);
        releaseCoeff_ = coefficient(sr, releaseMs);
        reset();
    }

    float process(float input)
    {
        const float level = std::isfinite(input) ? std::fabs(input) : 0.0f;
        const float coeff = level > envelope_ ? attackCoeff_ : releaseCoeff_;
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

    float attackCoeff_ = 0.0f;
    float releaseCoeff_ = 0.0f;
    float envelope_ = 0.0f;
};

} // namespace dubstep
