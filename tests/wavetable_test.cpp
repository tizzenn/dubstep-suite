// SPDX-License-Identifier: GPL-3.0-only
#include "../dsp/WavetableOsc.h"

#include <cmath>
#include <cstdio>

int main()
{
    dubstep::WavetableBank bank;
    bank.build();
    if (!bank.ready()) return 1;

    for (int table = 0; table < dubstep::WavetableBank::kTableCount; ++table)
        for (int mip = 0; mip < dubstep::WavetableBank::kMipLevels; ++mip)
            for (int i = 0; i <= dubstep::WavetableBank::kTableSize; i += 17)
            {
                const float x = bank.sample(table, mip, static_cast<float>(i) / dubstep::WavetableBank::kTableSize);
                if (!std::isfinite(x) || std::fabs(x) > 1.001f) return 2;
            }

    int previousMip = -1;
    for (float hz : {40.0f, 55.0f, 110.0f, 220.0f, 440.0f, 880.0f, 1760.0f, 7040.0f})
    {
        int mip = 0;
        float blend = 0.0f;
        dubstep::WavetableBank::mipSelection(44100.0f, hz, mip, blend);
        if (mip < previousMip || mip < 0 || mip >= dubstep::WavetableBank::kMipLevels ||
            !std::isfinite(blend) || blend < 0.0f || blend > 1.0f) return 3;
        previousMip = mip;
    }

    dubstep::WavetableOsc osc;
    osc.attach(&bank, 44100.0f);
    osc.setTablePosition(dubstep::WavetableBank::Sine);
    osc.setFrequency(440.0f);
    double sum = 0.0;
    int crossings = 0;
    float previous = osc.process();
    for (int i = 1; i < 44100; ++i)
    {
        const float value = osc.process();
        if (previous <= 0.0f && value > 0.0f) ++crossings;
        if (!std::isfinite(value) || std::fabs(value) > 1.01f) return 4;
        sum += static_cast<double>(value) * value;
        previous = value;
    }
    if (crossings < 439 || crossings > 441) return 5;
    if (sum / 44100.0 < 0.45 || sum / 44100.0 > 0.55) return 6;

    osc.setTablePosition(2.5f); // morph between Square and Triangle
    osc.setFrequency(110.0f);
    for (int i = 0; i < 10000; ++i)
        if (!std::isfinite(osc.process(0.02f * std::sin(i * 0.01f)))) return 7;

    std::puts("Wavetable tests: bank, finite bounds, mip selection, 440 Hz pitch, RMS and phase modulation PASS");
    return 0;
}
