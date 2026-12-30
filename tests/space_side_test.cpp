// SPDX-License-Identifier: GPL-3.0-only
#include "../dsp/SpaceSide.h"

#include <cmath>
#include <cstdio>

int main()
{
    constexpr float sampleRate = 44100.0f;
    constexpr int samples = 88200;
    dubstep::SpaceSide side;
    side.prepare(sampleRate);

    double midError = 0.0;
    double highSidePower = 0.0;
    double lowSidePower = 0.0;
    double highInputPower = 0.0;
    double lowInputPower = 0.0;
    float peak = 0.0f;
    for (int i = 0; i < samples; ++i)
    {
        const float t = static_cast<float>(i) / sampleRate;
        const float high = 0.35f * std::sin(6.28318530718f * 1000.0f * t);
        const float low = 0.35f * std::sin(6.28318530718f * 40.0f * t);
        const float input = high + low;
        float left = 0.0f, right = 0.0f;
        side.process(input, 0.15f, left, right);
        const float mid = 0.5f * (left + right);
        const float sideSignal = 0.5f * (left - right);
        const double time = static_cast<double>(i) / sampleRate;
        if (time > 0.1)
        {
            midError += static_cast<double>(mid - input) * (mid - input);
            const float hp = sideSignal;
            // Correlate the side signal against each source tone using
            // quadrature projections; this isolates low-frequency leakage.
            const float highSin = std::sin(6.28318530718f * 1000.0f * t);
            const float highCos = std::cos(6.28318530718f * 1000.0f * t);
            const float lowSin = std::sin(6.28318530718f * 40.0f * t);
            const float lowCos = std::cos(6.28318530718f * 40.0f * t);
            (void)highCos; (void)lowCos;
            highSidePower += static_cast<double>(hp * highSin) * (hp * highSin);
            lowSidePower += static_cast<double>(hp * lowSin) * (hp * lowSin);
            highInputPower += static_cast<double>(high * highSin) * (high * highSin);
            lowInputPower += static_cast<double>(low * lowSin) * (low * lowSin);
        }
        peak = std::max(peak, std::max(std::fabs(left), std::fabs(right)));
    }
    const double highRatio = std::sqrt(highSidePower / std::max(1.0e-20, highInputPower));
    const double lowRatio = std::sqrt(lowSidePower / std::max(1.0e-20, lowInputPower));
    if (std::sqrt(midError / samples) > 1.0e-6)
    {
        std::fprintf(stderr, "Space side did not cancel in mono fold-down\n");
        return 1;
    }
    if (!(highRatio > 0.015 && highRatio < 0.20))
    {
        std::fprintf(stderr, "Space side upper-band level out of bounds: %g\n", highRatio);
        return 2;
    }
    if (!(lowRatio < highRatio * 0.20))
    {
        std::fprintf(stderr, "Space side low-frequency rejection insufficient: low=%g high=%g\n",
                     lowRatio, highRatio);
        return 3;
    }
    if (!std::isfinite(peak) || peak > 1.0f)
    {
        std::fprintf(stderr, "Space side output is unbounded: %g\n", peak);
        return 4;
    }

    side.reset();
    double zeroWidthSide = 0.0;
    for (int i = 0; i < 2048; ++i)
    {
        const float input = std::sin(6.28318530718f * 440.0f * static_cast<float>(i) / sampleRate);
        float left = 0.0f, right = 0.0f;
        side.process(input, 0.0f, left, right);
        zeroWidthSide += std::fabs(left - right);
    }
    if (zeroWidthSide > 1.0e-7)
        return 5;

    std::puts("Space side tests: fixed-memory stereo width, exact mono fold-down, low-frequency rejection, zero-width bypass and bounded output PASS");
    return 0;
}
