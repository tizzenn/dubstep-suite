// SPDX-License-Identifier: GPL-3.0-only
#include "../dsp/Flanger.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    constexpr float sampleRate = 48000.0f;
    constexpr int samples = 1 << 18;
    constexpr int passes = 12;
    constexpr std::size_t voices = 4;
    std::vector<float> input(samples);
    std::vector<float> lfo(samples);
    for (int i = 0; i < samples; ++i)
    {
        input[static_cast<std::size_t>(i)] =
            0.2f * std::sin(6.2831853071795864769f * 997.0f * static_cast<float>(i) / sampleRate);
        lfo[static_cast<std::size_t>(i)] =
            std::sin(6.2831853071795864769f * 0.7f * static_cast<float>(i) / sampleRate);
    }

    volatile double sink = 0.0;
    std::puts("Flanger native reference benchmark (four voices; not an ARM32/MPC measurement)");
    const auto baselineStart = std::chrono::steady_clock::now();
    for (int pass = 0; pass < passes; ++pass)
    {
        double sum = 0.0;
        for (int i = 0; i < samples; ++i)
            for (std::size_t voice = 0; voice < voices; ++voice)
                sum += input[static_cast<std::size_t>(i)] * (0.25f + 0.1f * static_cast<float>(voice));
        sink += sum;
    }
    const auto baselineStop = std::chrono::steady_clock::now();
    const double baselineNsPerFrame =
        std::chrono::duration<double, std::nano>(baselineStop - baselineStart).count() /
        (static_cast<double>(samples) * passes);

    std::array<dubstep::FlangerVoice, voices> processors{};
    const auto effectStart = std::chrono::steady_clock::now();
    for (int pass = 0; pass < passes; ++pass)
    {
        for (auto& processor : processors)
            processor.reset();
        double sum = 0.0;
        for (int i = 0; i < samples; ++i)
        {
            const std::size_t index = static_cast<std::size_t>(i);
            const float delay = dubstep::FlangerSweep::delaySamples(lfo[index], 1.0f, sampleRate);
            for (std::size_t voice = 0; voice < voices; ++voice)
            {
                const float voiceInput = input[index] * (0.25f + 0.1f * static_cast<float>(voice));
                sum += processors[voice].process(voiceInput, delay, 0.85f, 0.75f);
            }
        }
        sink += sum;
    }
    const auto effectStop = std::chrono::steady_clock::now();
    const double effectNsPerFrame =
        std::chrono::duration<double, std::nano>(effectStop - effectStart).count() /
        (static_cast<double>(samples) * passes);
    const double extraNsPerFrame = effectNsPerFrame - baselineNsPerFrame;
    const double realtimePercent = effectNsPerFrame * sampleRate / 1.0e7;
    std::printf("four_voice_baseline_ns/frame=%.2f four_voice_flanger_ns/frame=%.2f "
                "extra_ns/frame=%.2f four_voice_flanger_realtime_percent=%.4f\n",
                baselineNsPerFrame, effectNsPerFrame, extraNsPerFrame, realtimePercent);
    return sink == 123456789.0 ? 1 : 0;
}
