#include "../dsp/PhaseMod.h"
#include <cmath>
#include <cstdio>

int main()
{
    const float twoPi = 6.2831853071795864769f;
    if (std::fabs(dubstep::PhaseMod::phaseCycles(1.0f, twoPi) - 1.0f) > 1.0e-6f) return 1;
    if (std::fabs(dubstep::PhaseMod::phaseCycles(-1.0f, 3.14159265358979323846f) + 0.5f) > 1.0e-6f) return 2;

    const float sampleRate = 44100.0f;
    const float carrier = 15000.0f;
    const float modulator = 3000.0f;
    const float index = dubstep::PhaseMod::safeIndexRad(8.0f, carrier, modulator, sampleRate);
    const float deviation = dubstep::PhaseMod::maxDeviationHz(index, modulator);
    if (index <= 0.0f || index > 8.0f || carrier + deviation > 0.45f * sampleRate + 1.0e-3f) return 3;

    if (dubstep::PhaseMod::safeIndexRad(8.0f, 20000.0f, 1000.0f, sampleRate) != 0.0f) return 4;
    if (dubstep::PhaseMod::safeIndexRad(8.0f, 1000.0f, 0.0f, sampleRate) != 0.0f) return 5;

    const float lowIndex = dubstep::PhaseMod::safeIndexRad(2.0f, 1000.0f, 100.0f, sampleRate);
    if (std::fabs(lowIndex - 2.0f) > 1.0e-6f) return 6;

    std::puts("Phase modulation tests: radians/cycles, safe index, deviation budget and edge cases PASS");
    return 0;
}
