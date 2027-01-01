#include "../dsp/BeatRepeat.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <vector>

int main()
{
    using namespace dubstep;
    constexpr double sampleRate = 48000.0;
    constexpr double bpm = 120.0;
    constexpr float division = 0.25f; // 1/16 note = 6000 samples at 120 BPM.
    constexpr std::size_t loopSamples = 6000;
    constexpr int blockSize = 256;

    BeatRepeat repeat;
    repeat.prepare(sampleRate, 1.0f);
    std::array<float, blockSize> left{};
    std::array<float, blockSize> right{};

    // Missing/stopped transport is a safe dry bypass and clears any old loop.
    for (int i = 0; i < blockSize; ++i)
    {
        left[static_cast<std::size_t>(i)] = 0.1f * static_cast<float>(i);
        right[static_cast<std::size_t>(i)] = -left[static_cast<std::size_t>(i)];
    }
    const auto dryL = left;
    const auto dryR = right;
    assert(!repeat.process(left.data(), right.data(), blockSize, sampleRate,
                           true, false, true, true, true, bpm, 0.0, division, 1.0f));
    assert(left == dryL && right == dryR && !repeat.active());
    assert(!repeat.process(left.data(), right.data(), blockSize, sampleRate,
                           true, true, false, true, true, bpm, 0.0, division, 1.0f));

    // Capture one grid-aligned loop, then repeat it in stereo. The first 64
    // playback samples are crossfaded; the remainder must match the captured loop.
    repeat.reset();
    std::vector<float> capturedL(loopSamples);
    std::vector<float> capturedR(loopSamples);
    std::vector<float> secondOutputL(loopSamples);
    std::vector<float> secondOutputR(loopSamples);
    double ppq = 0.0;
    const std::size_t totalSamples = loopSamples * 2;
    for (std::size_t base = 0; base < totalSamples; base += blockSize)
    {
        const int frames = static_cast<int>(std::min<std::size_t>(blockSize, totalSamples - base));
        for (int i = 0; i < frames; ++i)
        {
            const std::size_t absolute = base + static_cast<std::size_t>(i);
            const float valueL = absolute < loopSamples
                ? 0.3f * std::sin(0.013f * static_cast<float>(absolute))
                : 0.2f * std::cos(0.017f * static_cast<float>(absolute));
            const float valueR = absolute < loopSamples
                ? 0.2f * std::cos(0.011f * static_cast<float>(absolute))
                : -0.25f * std::sin(0.019f * static_cast<float>(absolute));
            left[static_cast<std::size_t>(i)] = valueL;
            right[static_cast<std::size_t>(i)] = valueR;
            if (absolute < loopSamples)
            {
                capturedL[absolute] = valueL;
                capturedR[absolute] = valueR;
            }
        }

        assert(repeat.process(left.data(), right.data(), frames, sampleRate,
                              true, true, true, true, true, bpm, ppq, division, 1.0f));
        for (int i = 0; i < frames; ++i)
        {
            const std::size_t absolute = base + static_cast<std::size_t>(i);
            if (absolute >= loopSamples)
            {
                secondOutputL[absolute - loopSamples] = left[static_cast<std::size_t>(i)];
                secondOutputR[absolute - loopSamples] = right[static_cast<std::size_t>(i)];
            }
        }
        ppq += static_cast<double>(frames) * bpm / (60.0 * sampleRate);
    }
    assert(repeat.loopReady() && repeat.loopSamples() == loopSamples);
    for (std::size_t i = BeatRepeat::kCrossfadeSamples; i < loopSamples; ++i)
    {
        assert(std::fabs(secondOutputL[i] - capturedL[i]) < 1.0e-6f);
        assert(std::fabs(secondOutputR[i] - capturedR[i]) < 1.0e-6f);
    }

    // Mix zero is always a dry output, even after the loop is ready.
    BeatRepeat dryRepeat;
    dryRepeat.prepare(sampleRate, 0.0f);
    std::vector<float> dryCaptureL(loopSamples, 0.1f);
    std::vector<float> dryCaptureR(loopSamples, -0.1f);
    assert(dryRepeat.process(dryCaptureL.data(), dryCaptureR.data(),
                             static_cast<int>(loopSamples), sampleRate,
                             true, true, true, true, true, bpm, 0.0, division, 0.0f));
    assert(dryRepeat.loopReady());
    const float probeL[] = {0.25f, -0.5f, 0.75f};
    const float probeR[] = {-0.25f, 0.5f, -0.75f};
    float mixZeroL[] = {0.25f, -0.5f, 0.75f};
    float mixZeroR[] = {-0.25f, 0.5f, -0.75f};
    assert(dryRepeat.process(mixZeroL, mixZeroR, 3, sampleRate, true, true, true,
                             true, true, bpm, 0.25, division, 0.0f));
    for (int i = 0; i < 3; ++i)
    {
        assert(mixZeroL[i] == probeL[i]);
        assert(mixZeroR[i] == probeR[i]);
    }

    // Sample-rate change, tempo change and transport seek invalidate the captured loop.
    assert(repeat.process(left.data(), right.data(), blockSize, 44100.0,
                          true, true, true, true, true, bpm, ppq, division, 1.0f));
    assert(!repeat.loopReady());
    assert(repeat.process(left.data(), right.data(), blockSize, sampleRate,
                          true, true, true, true, true, 90.0, ppq, division, 1.0f));
    assert(!repeat.loopReady());
    assert(repeat.process(left.data(), right.data(), blockSize, sampleRate,
                          true, true, true, true, true, 90.0, ppq + 0.5, division, 1.0f));
    assert(!repeat.loopReady());

    // Invalid timing, unsupported tempo/rate and oversized loop never access the buffer.
    assert(!repeat.process(left.data(), right.data(), blockSize, sampleRate,
                           true, true, true, false, true, bpm, 0.0, division, 1.0f));
    assert(!repeat.process(left.data(), right.data(), blockSize, 96000.0,
                           true, true, true, true, true, 20.0, 0.0, 1.0f, 1.0f));
    assert(!repeat.process(left.data(), right.data(), blockSize, sampleRate,
                           false, true, true, true, true, bpm, 0.0, division, 1.0f));
    return 0;
}
