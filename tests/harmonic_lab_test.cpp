#include "../dsp/HarmonicLab.h"
#include <cmath>
#include <cstdio>

int main()
{
    constexpr float sr = 48000.0f;
    dubstep::HarmonicLab shaper;
    shaper.prepare(sr);

    // Transparent path should preserve a steady sine after the DC blocker settles.
    double bypassRms = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float x = 0.5f * std::sin(6.2831853071795864769f * 110.0f * i / sr);
        const float y = shaper.process(x, 0.0f);
        if (!std::isfinite(y)) return 1;
        if (i > 2400) bypassRms += y * y;
    }
    bypassRms = std::sqrt(bypassRms / 45600.0);
    if (std::fabs(bypassRms - 0.35355) > 0.015) return 2;

    shaper.reset();
    double cleanRms = 0.0, drivenRms = 0.0;
    double cleanPeak = 0.0, drivenPeak = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float x = 0.8f * std::sin(6.2831853071795864769f * 110.0f * i / sr);
        const float clean = x;
        const float driven = shaper.process(x, 1.0f);
        if (!std::isfinite(driven) || std::fabs(driven) > 1.1f) return 3;
        if (i > 2400)
        {
            cleanRms += clean * clean;
            drivenRms += driven * driven;
            cleanPeak = std::fmax(cleanPeak, std::fabs(clean));
            drivenPeak = std::fmax(drivenPeak, std::fabs(driven));
        }
    }
    cleanRms = std::sqrt(cleanRms / 45600.0);
    drivenRms = std::sqrt(drivenRms / 45600.0);
    if (std::fabs(drivenRms - cleanRms) < 0.02) return 4;
    if (drivenPeak > cleanPeak + 0.08) return 5;

    // A long constant input must not create an unstable DC tail.
    shaper.reset();
    float last = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        last = shaper.process(0.25f, 1.0f);
        if (!std::isfinite(last)) return 6;
    }
    if (std::fabs(last) > 0.02f) return 7;

    std::puts("Harmonic Lab tests: bypass, nonlinear drive, bounded peaks and DC blocking PASS");
    return 0;
}
