// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "WavetableOsc.h"
#include <algorithm>
#include <cmath>

namespace dubstep {

// Fixed-memory low-frequency oscillator that reuses the already-built shared
// wavetable bank. process() performs no allocation and no transcendental math.
class LFO
{
public:
    // Musical division indices must match the plugin's LFO Division choice list.
    // Return complete LFO cycles per quarter note.
    static float cyclesPerQuarterForDivision(int division)
    {
        static constexpr float cycles[] = {
            0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 3.0f, 6.0f, 2.0f / 3.0f, 4.0f / 3.0f
        };
        const int index = std::max(0, std::min(8, division));
        return cycles[index];
    }

    static float tempoSyncedRate(float bpm, int division)
    {
        const float safeBpm = std::max(1.0f, std::min(1000.0f, bpm));
        return std::max(0.01f, std::min(20.0f,
            (safeBpm / 60.0f) * cyclesPerQuarterForDivision(division)));
    }

    void attach(const WavetableBank* bank, float sampleRate)
    {
        bank_ = bank;
        setSampleRate(sampleRate);
    }

    void setSampleRate(float sampleRate)
    {
        sampleRate_ = std::max(1.0f, sampleRate);
        updateIncrement();
    }

    void setRate(float hz)
    {
        rateHz_ = std::max(0.01f, std::min(20.0f, hz));
        updateIncrement();
    }

    // Choice order follows the plugin UI: Sine, Triangle, Saw, Square.
    void setShape(int choice)
    {
        switch (choice)
        {
            case 1: table_ = WavetableBank::Triangle; break;
            case 2: table_ = WavetableBank::Saw; break;
            case 3: table_ = WavetableBank::Square; break;
            default: table_ = WavetableBank::Sine; break;
        }
    }

    void resetPhase(float phase = 0.0f)
    {
        phase_ = phase - std::floor(phase);
    }

    // Transport helpers are shared by both plugin LFOs and host-independent tests.
    static bool shouldAdvanceWithTransport(bool syncEnabled, bool transportValid, bool playing)
    {
        return !(syncEnabled && transportValid && !playing);
    }

    bool syncToTransport(bool syncEnabled, bool transportValid, bool tempoValid,
                         bool playing, bool ppqValid, double ppqPosition, int division)
    {
        if (!syncEnabled || !transportValid || !tempoValid || !playing || !ppqValid)
            return false;
        syncPhase(ppqPosition, cyclesPerQuarterForDivision(division));
        return true;
    }

    // Align the oscillator to the host song position, expressed in quarter notes.
    // cyclesPerQuarter is derived from the selected musical division.
    void syncPhase(double ppqPosition, double cyclesPerQuarter)
    {
        const double cycles = ppqPosition * cyclesPerQuarter;
        phase_ = static_cast<float>(cycles - std::floor(cycles));
    }

    float process(bool advance = true)
    {
        if (!bank_)
            return 0.0f;

        // At the maximum 20 Hz LFO rate, even the 512-harmonic mip remains
        // below Nyquist at normal MPC sample rates. A tempo-synced LFO can
        // hold its phase while the host transport is stopped.
        const float output = bank_->sampleWrapped(static_cast<int>(table_), 0, phase_);
        if (advance)
        {
            phase_ += phaseIncrement_;
            if (phase_ >= 1.0f)
                phase_ -= std::floor(phase_);
        }
        return output;
    }

    float phase() const { return phase_; }
    float rate() const { return rateHz_; }

private:
    void updateIncrement()
    {
        phaseIncrement_ = rateHz_ / sampleRate_;
    }

    const WavetableBank* bank_ = nullptr;
    float sampleRate_ = 44100.0f;
    float rateHz_ = 1.0f;
    float phaseIncrement_ = 1.0f / 44100.0f;
    float phase_ = 0.0f;
    WavetableBank::Table table_ = WavetableBank::Sine;
};

} // namespace dubstep
