// SPDX-License-Identifier: GPL-3.0-only
#include "../dsp/Phaser.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>

int main()
{
    constexpr float sampleRate = 48000.0f;
    constexpr int samples = 1 << 18;
    constexpr int passes = 12;
    constexpr std::size_t voices = 4;
    std::array<std::array<float, samples>, voices> input{};
    for (std::size_t voice = 0; voice < voices; ++voice)
        for (int i = 0; i < samples; ++i)
            input[voice][i] = 0.2f * std::sin(
                6.2831853071795864769f * (110.0f + 37.0f * static_cast<float>(voice)) *
                static_cast<float>(i) / sampleRate);

    volatile double sink = 0.0;
    std::puts("Phaser native reference benchmark (four voices; not an ARM32/MPC measurement)");
    double baselineNsPerFrame = 0.0;
    {
        const auto start = std::chrono::steady_clock::now();
        for (int pass = 0; pass < passes; ++pass)
        {
            double sum = 0.0;
            for (int i = 0; i < samples; ++i)
                for (std::size_t voice = 0; voice < voices; ++voice)
                    sum += input[voice][i];
            sink += sum;
        }
        const auto stop = std::chrono::steady_clock::now();
        baselineNsPerFrame = std::chrono::duration<double, std::nano>(stop - start).count() /
                             (static_cast<double>(samples) * passes);
    }

    std::array<dubstep::PhaserVoice, voices> processors{};
    const auto start = std::chrono::steady_clock::now();
    for (int pass = 0; pass < passes; ++pass)
    {
        for (auto& processor : processors)
            processor.reset();
        double sum = 0.0;
        float coefficient = 0.0f;
        for (int i = 0; i < samples; ++i)
        {
            if ((i & 15) == 0)
            {
                const float lfo = std::sin(6.2831853071795864769f * 0.7f *
                                           static_cast<float>(i) / sampleRate);
                coefficient = dubstep::PhaserSweep::coefficientFromPosition(
                    0.5f + 0.5f * lfo, sampleRate);
            }
            for (std::size_t voice = 0; voice < voices; ++voice)
                sum += processors[voice].process(input[voice][i], coefficient, 0.95f, 0.75f);
        }
        sink += sum;
    }
    const auto stop = std::chrono::steady_clock::now();
    const double effectNsPerFrame = std::chrono::duration<double, std::nano>(stop - start).count() /
                                    (static_cast<double>(samples) * passes);
    const double extraNsPerFrame = effectNsPerFrame - baselineNsPerFrame;
    const double realtimePercent = effectNsPerFrame * sampleRate / 1.0e7;
    std::printf("four_voice_baseline_ns/frame=%.2f four_voice_phaser_ns/frame=%.2f "
                "extra_ns/frame=%.2f four_voice_phaser_realtime_percent=%.4f\n",
                baselineNsPerFrame, effectNsPerFrame, extraNsPerFrame, realtimePercent);
    return sink == 123456789.0 ? 1 : 0;
}
