#include "../dsp/LFO.h"
#include <cmath>
#include <cstdio>

int main()
{
    dubstep::WavetableBank bank;
    bank.build();

    // Musical division table and tempo-to-rate conversion.
    const float expectedCycles[] = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 3.0f, 6.0f, 2.0f / 3.0f, 4.0f / 3.0f};
    for (int division = 0; division < 9; ++division)
        if (std::fabs(dubstep::LFO::cyclesPerQuarterForDivision(division) - expectedCycles[division]) > 1.0e-6f)
            return 11;
    if (std::fabs(dubstep::LFO::cyclesPerQuarterForDivision(-1) - 0.25f) > 1.0e-6f ||
        std::fabs(dubstep::LFO::cyclesPerQuarterForDivision(99) - 4.0f / 3.0f) > 1.0e-6f)
        return 12;
    if (std::fabs(dubstep::LFO::tempoSyncedRate(120.0f, 2) - 2.0f) > 1.0e-6f ||
        std::fabs(dubstep::LFO::tempoSyncedRate(120.0f, 4) - 8.0f) > 1.0e-6f ||
        std::fabs(dubstep::LFO::tempoSyncedRate(120.0f, 5) - 6.0f) > 1.0e-6f ||
        std::fabs(dubstep::LFO::tempoSyncedRate(120.0f, 7) - 4.0f / 3.0f) > 1.0e-6f)
        return 13;
    if (std::fabs(dubstep::LFO::tempoSyncedRate(300.0f, 4) - 20.0f) > 1.0e-6f ||
        std::fabs(dubstep::LFO::tempoSyncedRate(600.0f, 4) - 20.0f) > 1.0e-6f)
        return 14;

    dubstep::LFO lfo;
    lfo.attach(&bank, 44100.0f);
    lfo.setRate(1.0f);
    lfo.setShape(0);
    lfo.resetPhase();

    double sum = 0.0;
    double sumSq = 0.0;
    float peak = 0.0f;
    for (int i = 0; i < 44100; ++i)
    {
        const float value = lfo.process();
        if (!std::isfinite(value) || value < -1.001f || value > 1.001f) return 1;
        sum += value;
        sumSq += value * value;
        peak = std::max(peak, std::fabs(value));
    }
    const double mean = sum / 44100.0;
    const double rms = std::sqrt(sumSq / 44100.0);
    if (std::fabs(mean) > 1.0e-3 || rms < 0.65 || peak < 0.98f ||
        std::min(lfo.phase(), 1.0f - lfo.phase()) > 1.0e-3f)
    {
        std::fprintf(stderr, "LFO sine check: mean=%.6f rms=%.6f peak=%.6f phase=%.6f\\n",
                     mean, rms, peak, lfo.phase());
        return 2;
    }

    lfo.resetPhase();
    for (int i = 0; i < 22050; ++i) lfo.process();
    if (std::fabs(lfo.phase() - 0.5f) > 1.0e-3f) return 3;

    lfo.setRate(2.0f);
    lfo.resetPhase();
    for (int i = 0; i < 22050; ++i) lfo.process();
    if (std::min(lfo.phase(), 1.0f - lfo.phase()) > 1.0e-3f) return 4;

    const float phaseBeforeRateChange = lfo.phase();
    lfo.setRate(7.5f);
    if (std::fabs(lfo.phase() - phaseBeforeRateChange) > 1.0e-7f) return 5;

    lfo.syncPhase(3.25, 1.0); // one cycle per quarter note
    if (std::fabs(lfo.phase() - 0.25f) > 1.0e-6f) return 8;
    lfo.syncPhase(4.5, 0.5); // one cycle per two quarter notes
    if (std::fabs(lfo.phase() - 0.25f) > 1.0e-6f) return 9;
    lfo.syncPhase(-0.25, 1.0);
    if (std::fabs(lfo.phase() - 0.75f) > 1.0e-6f) return 10;

    // A stopped tempo-synced transport must hold phase, not free-run.
    lfo.syncPhase(2.375, 1.0);
    const float stoppedPhase = lfo.phase();
    for (int i = 0; i < 44100; ++i)
    {
        const float heldValue = lfo.process(false);
        if (!std::isfinite(heldValue)) return 15;
    }
    if (std::fabs(lfo.phase() - stoppedPhase) > 1.0e-7f) return 16;
    lfo.process(true);
    if (!(lfo.phase() > stoppedPhase)) return 17;

    // Host transport policy: synced LFOs stop with the transport, while
    // free-running LFOs and hosts without valid transport keep advancing.
    if (dubstep::LFO::shouldAdvanceWithTransport(true, true, false)) return 20;
    if (!dubstep::LFO::shouldAdvanceWithTransport(false, true, false)) return 21;
    if (!dubstep::LFO::shouldAdvanceWithTransport(true, false, false)) return 22;
    if (!dubstep::LFO::shouldAdvanceWithTransport(true, true, true)) return 23;

    // Seek and loop-wrap positions re-align to PPQ; invalid/stopped transport
    // must not overwrite the held phase. Restart realigns to the new song point.
    lfo.resetPhase(0.37f);
    if (lfo.syncToTransport(true, true, true, false, true, 8.5, 2)) return 24;
    if (std::fabs(lfo.phase() - 0.37f) > 1.0e-6f) return 25;
    if (lfo.syncToTransport(true, false, true, true, true, 8.5, 2)) return 26;
    if (lfo.syncToTransport(true, true, false, true, true, 8.5, 2)) return 27;
    if (lfo.syncToTransport(true, true, true, true, false, 8.5, 2)) return 28;
    if (!lfo.syncToTransport(true, true, true, true, true, 8.5, 2)) return 29;
    if (std::fabs(lfo.phase() - 0.5f) > 1.0e-6f) return 30;
    // Simulate a seek backwards and a loop wrap: PPQ is authoritative.
    if (!lfo.syncToTransport(true, true, true, true, true, 3.25, 2)) return 31;
    if (std::fabs(lfo.phase() - 0.25f) > 1.0e-6f) return 32;
    if (!lfo.syncToTransport(true, true, true, true, true, 12.125, 2)) return 33;
    if (std::fabs(lfo.phase() - 0.125f) > 1.0e-6f) return 34;
    // A tempo change updates rate without introducing a phase discontinuity.
    const float phaseAtTempoChange = lfo.phase();
    lfo.setRate(dubstep::LFO::tempoSyncedRate(90.0f, 2));
    if (std::fabs(lfo.phase() - phaseAtTempoChange) > 1.0e-7f) return 35;
    if (std::fabs(lfo.rate() - 1.5f) > 1.0e-6f) return 36;

    lfo.setRate(7.5f); // Restore a full-cycle test window for each waveform shape.
    for (int shape = 0; shape < 4; ++shape)
    {
        lfo.setShape(shape);
        lfo.resetPhase();
        float shapePeak = 0.0f;
        for (int i = 0; i < 6000; ++i)
        {
            const float value = lfo.process();
            if (!std::isfinite(value) || value < -1.001f || value > 1.001f) return 6;
            shapePeak = std::max(shapePeak, std::fabs(value));
        }
        if (shapePeak < 0.95f) return 7;
    }

    std::puts("LFO tests: free-rate phase advance, PPQ sync, musical divisions, tempo rate, phase continuity, four shapes, stopped-transport phase hold, transport validity, seek/loop re-alignment, restart, tempo-change continuity and finite bounds PASS");
    return 0;
}
