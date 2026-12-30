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
    double highSideSin = 0.0, highSideCos = 0.0;
    double lowSideSin = 0.0, lowSideCos = 0.0;
    double highInputSin = 0.0, highInputCos = 0.0;
    double lowInputSin = 0.0, lowInputCos = 0.0;
    int measuredSamples = 0;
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
            const double highPhase = 6.28318530718 * 1000.0 * time;
            const double lowPhase = 6.28318530718 * 40.0 * time;
            highSideSin += sideSignal * std::sin(highPhase);
            highSideCos += sideSignal * std::cos(highPhase);
            lowSideSin += sideSignal * std::sin(lowPhase);
            lowSideCos += sideSignal * std::cos(lowPhase);
            highInputSin += high * std::sin(highPhase);
            highInputCos += high * std::cos(highPhase);
            lowInputSin += low * std::sin(lowPhase);
            lowInputCos += low * std::cos(lowPhase);
            ++measuredSamples;
        }
        peak = std::max(peak, std::max(std::fabs(left), std::fabs(right)));
    }
    const double scale = 2.0 / std::max(1, measuredSamples);
    const double highSideAmplitude = scale * std::sqrt(highSideSin * highSideSin + highSideCos * highSideCos);
    const double lowSideAmplitude = scale * std::sqrt(lowSideSin * lowSideSin + lowSideCos * lowSideCos);
    const double highInputAmplitude = scale * std::sqrt(highInputSin * highInputSin + highInputCos * highInputCos);
    const double lowInputAmplitude = scale * std::sqrt(lowInputSin * lowInputSin + lowInputCos * lowInputCos);
    const double highRatio = highSideAmplitude / std::max(1.0e-12, highInputAmplitude);
    const double lowRatio = lowSideAmplitude / std::max(1.0e-12, lowInputAmplitude);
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
