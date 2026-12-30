// SPDX-License-Identifier: GPL-3.0-only
#include "../dsp/WavetableOsc.h"
#include "../dsp/PhaseMod.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <vector>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr int kSize = 16384;

void fft(std::vector<std::complex<float>>& data)
{
    const int n = static_cast<int>(data.size());
    for (int i = 1, j = 0; i < n; ++i)
    {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(data[i], data[j]);
    }
    for (int len = 2; len <= n; len <<= 1)
    {
        const float angle = -2.0f * kPi / static_cast<float>(len);
        const std::complex<float> root(std::cos(angle), std::sin(angle));
        for (int i = 0; i < n; i += len)
        {
            std::complex<float> w(1.0f, 0.0f);
            for (int j = 0; j < len / 2; ++j)
            {
                const auto u = data[i + j];
                const auto v = data[i + j + len / 2] * w;
                data[i + j] = u + v;
                data[i + j + len / 2] = u - v;
                w *= root;
            }
        }
    }
}
}

int main()
{
    constexpr float sampleRate = 44100.0f;
    constexpr float carrierHz = 11000.0f;
    constexpr float modulatorHz = 5000.0f;
    dubstep::WavetableBank bank;
    bank.build();

    const float index = dubstep::PhaseMod::safeIndexRad(
        8.0f, carrierHz, modulatorHz, sampleRate);
    const float deviation = dubstep::PhaseMod::maxDeviationHz(index, modulatorHz);
    if (index <= 0.0f || carrierHz + deviation > 0.45f * sampleRate + 1.0e-3f)
        return 1;

    dubstep::WavetableOsc carrier;
    carrier.attach(&bank, sampleRate);
    carrier.snapTablePosition(static_cast<float>(dubstep::WavetableBank::Saw));
    carrier.setFrequency(carrierHz, deviation);
    carrier.resetPhase();

    std::vector<std::complex<float>> spectrum(kSize);
    double mean = 0.0;
    for (int i = 0; i < kSize; ++i)
    {
        const float t = static_cast<float>(i) / sampleRate;
        const float modulator = std::sin(2.0f * kPi * modulatorHz * t);
        const float phaseOffset = dubstep::PhaseMod::phaseCycles(modulator, index);
        const float sample = carrier.process(phaseOffset);
        if (!std::isfinite(sample)) return 2;
        mean += sample;
        spectrum[i] = std::complex<float>(sample, 0.0f);
    }
    mean /= kSize;
    if (std::fabs(mean) > 0.02) return 3;

    fft(spectrum);
    double totalEnergy = 0.0;
    double aboveBandEnergy = 0.0;
    const int safeBin = static_cast<int>(std::floor(0.45 * kSize));
    for (int bin = 1; bin < kSize / 2; ++bin)
    {
        const double energy = std::norm(spectrum[bin]);
        totalEnergy += energy;
        if (static_cast<int>(static_cast<double>(bin) * sampleRate / kSize) > 0.45 * sampleRate)
            aboveBandEnergy += energy;
    }
    const double ratio = totalEnergy > 0.0 ? aboveBandEnergy / totalEnergy : 1.0;
    if (ratio > 0.015)
    {
        std::fprintf(stderr, "FAIL: FM alias-band energy %.6f (index %.3f, deviation %.1f Hz)\\n",
                     ratio, index, deviation);
        return 4;
    }

    std::printf("PASS: bounded high-note PM spectral render (index %.3f, deviation %.1f Hz, out-of-band ratio %.6f)\\n",
                index, deviation, ratio);
    return 0;
}
