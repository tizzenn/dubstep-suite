#include "../dsp/PhaseMod.h"
#include "../dsp/WavetableOsc.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    const float twoPi = 6.2831853071795864769f;
    if (std::fabs(dubstep::PhaseMod::phaseCycles(1.0f, twoPi) - 1.0f) > 1.0e-6f) return 1;
    if (std::fabs(dubstep::PhaseMod::phaseCycles(-1.0f, 3.14159265358979323846f) + 0.5f) > 1.0e-6f) return 2;

    const float sampleRate = 44100.0f;
    const float carrier = 15000.0f;
    const float modulator = 3000.0f;
    const float index = dubstep::PhaseMod::safeIndexRad(8.0f, carrier, modulator, sampleRate);
    const float deviation = dubstep::PhaseMod::maxDeviationHz(index, modulator);
    if (index <= 0.0f || index > 8.0f || carrier + deviation > 0.45f * sampleRate + 1.0e-3f) return 3;

    if (dubstep::PhaseMod::safeIndexRad(8.0f, 20000.0f, 1000.0f, sampleRate) != 0.0f) return 4;
    if (dubstep::PhaseMod::safeIndexRad(8.0f, 1000.0f, 0.0f, sampleRate) != 0.0f) return 5;

    const float lowIndex = dubstep::PhaseMod::safeIndexRad(2.0f, 1000.0f, 100.0f, sampleRate);
    if (std::fabs(lowIndex - 2.0f) > 1.0e-6f) return 6;

    // Exercise a high-frequency sine-carrier PM render and measure the
    // bins where upper sidebands would fold back below Nyquist.
    dubstep::WavetableBank bank;
    bank.build();
    dubstep::WavetableOsc carrierOsc;
    dubstep::WavetableOsc modOsc;
    carrierOsc.attach(&bank, sampleRate);
    modOsc.attach(&bank, sampleRate);
    carrierOsc.snapTablePosition(static_cast<float>(dubstep::WavetableBank::Sine));
    modOsc.snapTablePosition(static_cast<float>(dubstep::WavetableBank::Sine));
    const float highCarrier = 15000.0f;
    const float highModulator = 3000.0f;
    const float safeIndex = dubstep::PhaseMod::safeIndexRad(
        8.0f, highCarrier, highModulator, sampleRate);
    const float safeDeviation = dubstep::PhaseMod::maxDeviationHz(safeIndex, highModulator);
    carrierOsc.setFrequency(highCarrier, safeDeviation);
    modOsc.setFrequency(highModulator);

    std::vector<float> signal(44100);
    double signalRms = 0.0;
    for (int i = 0; i < 44100; ++i)
    {
        const float modSample = modOsc.process();
        const float pm = dubstep::PhaseMod::phaseCycles(modSample, safeIndex);
        signal[static_cast<std::size_t>(i)] = carrierOsc.process(pm);
        if (!std::isfinite(signal[static_cast<std::size_t>(i)])) return 7;
        signalRms += signal[static_cast<std::size_t>(i)] * signal[static_cast<std::size_t>(i)];
    }
    signalRms = std::sqrt(signalRms / 44100.0);
    if (signalRms < 0.5) return 8;

    const int aliasBins[] = {20100, 17100, 14100, 11100, 8100, 5100};
    float maximumAlias = 0.0f;
    for (int frequency : aliasBins)
    {
        double real = 0.0;
        double imag = 0.0;
        for (int i = 0; i < 44100; ++i)
        {
            const double angle = 6.2831853071795864769 * frequency * i / 44100.0;
            real += signal[static_cast<std::size_t>(i)] * std::cos(angle);
            imag -= signal[static_cast<std::size_t>(i)] * std::sin(angle);
        }
        const float amplitude = static_cast<float>(
            2.0 * std::sqrt(real * real + imag * imag) / 44100.0);
        maximumAlias = std::max(maximumAlias, amplitude);
    }
    if (maximumAlias > 0.02f) return 9;

    std::puts("Phase modulation tests: safe index, deviation budget, high-note PM render and alias bins PASS");
    return 0;
}
