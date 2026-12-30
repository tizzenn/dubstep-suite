// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace dubstep {

// Conservative two-operator phase-modulation helpers.
// indexRad is the phase deviation in radians; phaseCycles() converts it to
// the cycle offset consumed by WavetableOsc::process().
class PhaseMod
{
public:
    static float phaseCycles(float modulatorSample, float indexRad)
    {
        return modulatorSample * indexRad / kTwoPi;
    }

    // Reserve a 2x deviation margin before the 0.45 * sample-rate ceiling.
    // The returned index keeps the estimated instantaneous carrier excursion
    // inside that conservative band for a sinusoidal modulator.
    static float safeIndexRad(float requestedIndexRad, float carrierHz,
                              float modulatorHz, float sampleRate)
    {
        const float requested = std::max(0.0f, std::min(8.0f, requestedIndexRad));
        const float budget = 0.45f * sampleRate - std::max(0.0f, carrierHz);
        if (budget <= 0.0f || modulatorHz <= 0.0f)
            return 0.0f;
        const float safe = budget / (2.0f * modulatorHz);
        return std::min(requested, safe);
    }

    static float maxDeviationHz(float indexRad, float modulatorHz)
    {
        return 2.0f * std::max(0.0f, indexRad) * std::max(0.0f, modulatorHz);
    }

private:
    static constexpr float kTwoPi = 6.2831853071795864769f;
};

} // namespace dubstep
