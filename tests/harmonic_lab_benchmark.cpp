// SPDX-License-Identifier: GPL-3.0-only
#include "../dsp/HarmonicLab.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    constexpr float sampleRate = 48000.0f;
    constexpr int samples = 1 << 20;
    constexpr int passes = 12;
    std::vector<float> input(samples);
    for (int i = 0; i < samples; ++i)
        input[i] = 0.8f * std::sin(6.2831853071795864769f * 997.0f * i / sampleRate);

    volatile double sink = 0.0;
    std::puts("Harmonic Lab native reference benchmark (not an ARM32/MPC measurement)");
    for (int mode = 0; mode < 4; ++mode)
    {
        dubstep::HarmonicLab shaper;
        shaper.prepare(sampleRate);
        double warmup = 0.0;
        for (int i = 0; i < samples; ++i)
            warmup += shaper.process(input[i], 1.0f, mode);
        sink += warmup;

        const auto start = std::chrono::steady_clock::now();
        for (int pass = 0; pass < passes; ++pass)
        {
            shaper.reset();
            double passSum = 0.0;
            for (int i = 0; i < samples; ++i)
                passSum += shaper.process(input[i], 1.0f, mode);
            sink += passSum;
        }
        const auto stop = std::chrono::steady_clock::now();
        const double elapsedNs = std::chrono::duration<double, std::nano>(stop - start).count();
        const double nsPerSample = elapsedNs / (static_cast<double>(samples) * passes);
        std::printf("mode=%d ns/sample=%.2f samples/second=%.0f\n",
                    mode, nsPerSample, 1.0e9 / nsPerSample);
    }
    return sink == 123456789.0 ? 1 : 0;
}
