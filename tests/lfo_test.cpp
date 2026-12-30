#include "../dsp/LFO.h"
#include <cmath>
#include <cstdio>

int main()
{
    dubstep::WavetableBank bank;
    bank.build();

    dubstep::LFO lfo;
    lfo.attach(&bank, 44100.0f);
    lfo.setRate(1.0f);
    lfo.setShape(0);
    lfo.resetPhase();

    float previous = lfo.process();
    int fallingCrossings = 0;
    double sum = previous;
    double sumSq = previous * previous;
    float peak = std::fabs(previous);
    for (int i = 1; i < 44100; ++i)
    {
        const float value = lfo.process();
        if (previous > 0.0f && value <= 0.0f) ++fallingCrossings;
        if (!std::isfinite(value) || value < -1.001f || value > 1.001f) return 1;
        sum += value;
        sumSq += value * value;
        peak = std::max(peak, std::fabs(value));
        previous = value;
    }
    const double mean = sum / 44100.0;
    const double rms = std::sqrt(sumSq / 44100.0);
    if (fallingCrossings != 1 || std::fabs(mean) > 1.0e-3 || rms < 0.65 || peak < 0.98f)
    {
        std::fprintf(stderr, "LFO sine check: crossings=%d mean=%.6f rms=%.6f peak=%.6f\\n",
                     fallingCrossings, mean, rms, peak);
        return 2;
    }

    lfo.setRate(2.0f);
    lfo.resetPhase();
    previous = lfo.process();
    fallingCrossings = 0;
    for (int i = 1; i < 44100; ++i)
    {
        const float value = lfo.process();
        if (previous > 0.0f && value <= 0.0f) ++fallingCrossings;
        previous = value;
    }
    if (fallingCrossings != 2) return 3;

    const float phaseBeforeRateChange = lfo.phase();
    lfo.setRate(7.5f);
    if (std::fabs(lfo.phase() - phaseBeforeRateChange) > 1.0e-7f) return 4;

    for (int shape = 0; shape < 4; ++shape)
    {
        lfo.setShape(shape);
        lfo.resetPhase();
        float shapePeak = 0.0f;
        for (int i = 0; i < 6000; ++i)
        {
            const float value = lfo.process();
            if (!std::isfinite(value) || value < -1.001f || value > 1.001f) return 5;
            shapePeak = std::max(shapePeak, std::fabs(value));
        }
        if (shapePeak < 0.95f) return 6;
    }

    std::puts("LFO tests: 1/2 Hz rate, phase continuity, four shapes and finite bounds PASS");
    return 0;
}
