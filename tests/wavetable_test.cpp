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

    // The saw table must have the same rising polarity as the SDK oscillator:
    // negative in the first quarter, positive in the third quarter.
    const float sawQuarter = bank.sample(dubstep::WavetableBank::Saw, 0, 0.25f);
    const float sawThreeQuarter = bank.sample(dubstep::WavetableBank::Saw, 0, 0.75f);
    if (sawQuarter > -0.35f || sawThreeQuarter < 0.35f) return 12;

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

    // Every generated table/mip must be DC-balanced.
    for (int table = 0; table < dubstep::WavetableBank::kTableCount; ++table)
        for (int mip = 0; mip < dubstep::WavetableBank::kMipLevels; ++mip)
        {
            double mean = 0.0;
            for (int i = 0; i < dubstep::WavetableBank::kTableSize; ++i)
                mean += bank.sample(table, mip,
                    static_cast<float>(i) / dubstep::WavetableBank::kTableSize);
            if (std::fabs(mean / dubstep::WavetableBank::kTableSize) > 1.0e-5) return 13;
        }

    // A conservative phase-modulation excursion must select a more
    // band-limited mip than the unmodulated carrier.
    dubstep::WavetableOsc deviationOsc;
    deviationOsc.attach(&bank, 44100.0f);
    deviationOsc.setFrequency(1000.0f);
    const int unmodulatedMip = deviationOsc.mipLevel();
    deviationOsc.setFrequency(1000.0f, 10000.0f);
    if (deviationOsc.mipLevel() < unmodulatedMip) return 15;
    deviationOsc.setFrequency(1000.0f);
    if (deviationOsc.mipLevel() != unmodulatedMip) return 16;

    // Changing pitch must preserve the phase accumulator.
    dubstep::WavetableOsc phaseOsc;
    phaseOsc.attach(&bank, 44100.0f);
    phaseOsc.setFrequency(220.0f);
    for (int i = 0; i < 137; ++i) phaseOsc.process();
    const float phaseBeforePitchChange = phaseOsc.phase();
    phaseOsc.setFrequency(880.0f);
    if (std::fabs(phaseOsc.phase() - phaseBeforePitchChange) > 1.0e-7f) return 14;

    // Mip crossfades must remain continuous around every octave boundary.
    // Probe the same phase just below and above each harmonic-budget threshold.
    dubstep::WavetableOsc transitionOsc;
    transitionOsc.attach(&bank, 44100.0f);
    transitionOsc.snapTablePosition(dubstep::WavetableBank::Saw);
    for (int level = 0; level < dubstep::WavetableBank::kMipLevels - 1; ++level)
    {
        const float boundary = static_cast<float>(512 >> level);
        const float fBelow = 0.45f * 44100.0f / (boundary * (1.0f - 0.0001f));
        const float fAbove = 0.45f * 44100.0f / (boundary * (1.0f + 0.0001f));
        transitionOsc.setFrequency(fBelow);
        transitionOsc.resetPhase(0.137f);
        const float below = transitionOsc.process();
        transitionOsc.setFrequency(fAbove);
        transitionOsc.resetPhase(0.137f);
        const float above = transitionOsc.process();
        if (!std::isfinite(below) || !std::isfinite(above) ||
            std::fabs(below - above) > 0.02f) return 11;
    }

    dubstep::WavetableOsc osc;
    osc.attach(&bank, 44100.0f);
    osc.snapTablePosition(dubstep::WavetableBank::Sine);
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

    osc.snapTablePosition(2.5f); // morph between Square and Triangle
    osc.setFrequency(110.0f);
    for (int i = 0; i < 10000; ++i)
        if (!std::isfinite(osc.process(0.02f * std::sin(i * 0.01f)))) return 7;


    // A coherent 200-bin square-wave test at 44.1 kHz. The fifth harmonic
    // would land at bin 1000; the selected mip must suppress it because the
    // conservative Nyquist budget is below five harmonics at this pitch.
    osc.snapTablePosition(dubstep::WavetableBank::Square);
    osc.setFrequency(44100.0f * 200.0f / 2048.0f);
    double aliasReal = 0.0, aliasImag = 0.0;
    for (int i = 0; i < 2048; ++i)
    {
        const double sample = osc.process();
        const double angle = 2.0 * 3.14159265358979323846 * 1000.0 * i / 2048.0;
        aliasReal += sample * std::cos(angle);
        aliasImag -= sample * std::sin(angle);
    }
    const double fifthHarmonic = 2.0 * std::sqrt(aliasReal * aliasReal + aliasImag * aliasImag) / 2048.0;
    if (fifthHarmonic > 0.015) return 8;


    // Automated table-position changes must not jump in one sample.
    osc.setFrequency(0.0f);
    osc.resetPhase(0.125f);
    osc.snapTablePosition(dubstep::WavetableBank::Sine);
    const float beforeScan = osc.process();
    osc.setTablePosition(2.0f);
    const float firstScanSample = osc.process();
    if (std::fabs(firstScanSample - beforeScan) > 0.03f) return 9;
    float afterScan = firstScanSample;
    for (int i = 0; i < 4000; ++i) afterScan = osc.process();
    if (std::fabs(afterScan - beforeScan) < 0.1f) return 10;

    std::puts("Wavetable tests: bounds, DC, mip selection/continuity, pitch, phase continuity, RMS, phase modulation, alias suppression and smooth scans PASS");
    return 0;
}
