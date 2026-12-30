// SPDX-License-Identifier: GPL-3.0-only
// Dubstep Suite band-limited wavetable bank and phase-modulation oscillator.
// Fixed-size storage; build() must be called from construction/prepare, never process().

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace dubstep {

class WavetableBank
{
public:
    static constexpr int kTableSize = 2048;
    static constexpr int kMipLevels = 10;
    static constexpr int kTableCount = 4;

    enum Table : int { Sine = 0, Saw = 1, Square = 2, Triangle = 3 };

    WavetableBank() = default;

    // Additive construction of progressively band-limited mip levels.
    // Call once during plugin preparation, outside the audio callback.
    void build()
    {
        constexpr float pi = 3.14159265358979323846f;
        for (int table = 0; table < kTableCount; ++table)
        {
            for (int mip = 0; mip < kMipLevels; ++mip)
            {
                const int maxHarmonic = 512 >> mip;
                float peak = 0.0f;

                for (int i = 0; i < kTableSize; ++i)
                {
                    const float phase = static_cast<float>(i) / static_cast<float>(kTableSize);
                    float value = 0.0f;
                    for (int h = 1; h <= maxHarmonic; ++h)
                    {
                        float coefficient = 0.0f;
                        switch (table)
                        {
                            case Sine:
                                coefficient = (h == 1) ? 1.0f : 0.0f;
                                break;
                            case Saw:
                                // Rising saw: -1 at phase 0, +1 at phase 1.
                                coefficient = -(2.0f / pi) / static_cast<float>(h);
                                break;
                            case Square:
                                coefficient = (h & 1) ? (4.0f / (pi * static_cast<float>(h))) : 0.0f;
                                break;
                            case Triangle:
                                if (h & 1)
                                {
                                    const int sign = (((h - 1) / 2) & 1) ? -1 : 1;
                                    coefficient = (8.0f / (pi * pi * static_cast<float>(h * h))) * static_cast<float>(sign);
                                }
                                break;
                        }
                        if (coefficient != 0.0f)
                            value += coefficient * std::sin(2.0f * pi * static_cast<float>(h) * phase);
                    }
                    samples_[table][mip][i] = value;
                    peak = std::max(peak, std::fabs(value));
                }

                const float normalise = peak > 0.0f ? 1.0f / peak : 1.0f;
                for (int i = 0; i < kTableSize; ++i)
                    samples_[table][mip][i] *= normalise;
                samples_[table][mip][kTableSize] = samples_[table][mip][0];
            }
        }
        ready_ = true;
    }

    bool ready() const { return ready_; }

    // Returns a safe mip level and a crossfade to the next more band-limited
    // level. The selected base table never contains more harmonics than the
    // conservative 0.45 * sample-rate Nyquist budget.
    static void mipSelection(float sampleRate, float frequency, int& base, float& blend)
    {
        const float safeFrequency = std::max(1.0f, std::fabs(frequency));
        const float allowed = std::max(1.0f, 0.45f * sampleRate / safeFrequency);
        // Select the least-filtered mip that is safe, then crossfade to the
        // next more-filtered mip as the budget approaches this level's limit.
        // ceil() plus this blend keeps both sides of each octave boundary
        // continuous while never reintroducing harmonics above the budget.
        const float raw = std::log2(512.0f / allowed);
        base = std::max(0, std::min(kMipLevels - 1, static_cast<int>(std::ceil(raw))));
        const float harmonics = static_cast<float>(512 >> base);
        blend = (base >= kMipLevels - 1)
            ? 0.0f
            : std::max(0.0f, std::min(1.0f, (2.0f * harmonics - allowed) / harmonics));
    }

    float sample(int table, int mip, float phase01) const
    {
        const float phase = phase01 - std::floor(phase01);
        return sampleWrapped(table, mip, phase);
    }

    // Fast path for callers that have already wrapped phase to [0, 1).
    float sampleWrapped(int table, int mip, float phase01) const
    {
        if (!ready_)
            return 0.0f;
        table = std::max(0, std::min(kTableCount - 1, table));
        mip = std::max(0, std::min(kMipLevels - 1, mip));
        const float position = phase01 * static_cast<float>(kTableSize);
        const int index = static_cast<int>(position);
        const float fraction = position - static_cast<float>(index);
        const float* data = samples_[table][mip];
        return data[index] + fraction * (data[index + 1] - data[index]);
    }

private:
    // 4 tables x 10 mip levels x (2048 + wrap sample), about 320 KiB.
    float samples_[kTableCount][kMipLevels][kTableSize + 1] = {};
    bool ready_ = false;
};

class WavetableOsc
{
public:
    void attach(const WavetableBank* bank, float sampleRate)
    {
        bank_ = bank;
        sampleRate_ = std::max(1.0f, sampleRate);
        positionSmoothing_ = 1.0f - std::exp(-1.0f / (0.005f * sampleRate_));
        setFrequency(frequency_);
    }

    void setFrequency(float hz)
    {
        setFrequency(hz, 0.0f);
    }

    // modulationDeviationHz is a conservative upper bound for the carrier's
    // instantaneous frequency excursion; it is used only for mip selection.
    void setFrequency(float hz, float modulationDeviationHz)
    {
        frequency_ = std::max(0.0f, std::min(0.49f * sampleRate_, hz));
        modulationDeviationHz_ = std::max(0.0f, modulationDeviationHz);
        increment_ = frequency_ / sampleRate_;
        updateMipSelection();
    }

    // Automated table scans are smoothed over 5 ms to avoid abrupt spectral jumps.
    void setTablePosition(float position)
    {
        targetTablePosition_ = std::max(0.0f, std::min(3.0f, position));
    }

    // Use for deterministic initialisation/preset restore when no sound is active.
    void snapTablePosition(float position)
    {
        tablePosition_ = targetTablePosition_ = std::max(0.0f, std::min(3.0f, position));
        updateTableSelection();
    }

    void resetPhase(float phase = 0.0f)
    {
        phase_ = phase - std::floor(phase);
    }

    float phase() const { return phase_; }
    float frequency() const { return frequency_; }
    int mipLevel() const { return mip_; }

    // phaseModCycles is a signed phase offset in cycles. This is the FM/PM
    // entry point; the caller owns modulation depth and feedback limiting.
    float process(float phaseModCycles = 0.0f)
    {
        if (bank_ == nullptr || !bank_->ready())
            return 0.0f;

        tablePosition_ += positionSmoothing_ * (targetTablePosition_ - tablePosition_);
        updateTableSelection();

        float lookupPhase = phase_ + phaseModCycles;
        lookupPhase -= std::floor(lookupPhase); // wrap once for all table lookups

        const float a0 = bank_->sampleWrapped(tableA_, mip_, lookupPhase);
        float a = a0;
        if (mipBlend_ > 0.0f)
        {
            const float a1 = bank_->sampleWrapped(
                tableA_, std::min(mip_ + 1, WavetableBank::kMipLevels - 1), lookupPhase);
            a += mipBlend_ * (a1 - a0);
        }

        float outputA = a;
        if (tableBlend_ > 0.0f)
        {
            const float b0 = bank_->sampleWrapped(tableB_, mip_, lookupPhase);
            float b = b0;
            if (mipBlend_ > 0.0f)
            {
                const float b1 = bank_->sampleWrapped(
                    tableB_, std::min(mip_ + 1, WavetableBank::kMipLevels - 1), lookupPhase);
                b += mipBlend_ * (b1 - b0);
            }
            outputA += tableBlend_ * (b - a);
        }

        phase_ += increment_;
        if (phase_ >= 1.0f)
            phase_ -= 1.0f;
        return outputA;
    }

private:
    void updateMipSelection()
    {
        const float maximumFrequency = std::min(
            sampleRate_ * 0.49f, frequency_ + modulationDeviationHz_);
        WavetableBank::mipSelection(sampleRate_, maximumFrequency, mip_, mipBlend_);
    }

    void updateTableSelection()
    {
        tableA_ = static_cast<int>(tablePosition_);
        tableB_ = std::min(WavetableBank::kTableCount - 1, tableA_ + 1);
        tableBlend_ = tablePosition_ - static_cast<float>(tableA_);
    }

    const WavetableBank* bank_ = nullptr;
    float sampleRate_ = 44100.0f;
    float frequency_ = 440.0f;
    float modulationDeviationHz_ = 0.0f;
    float increment_ = 440.0f / 44100.0f;
    float phase_ = 0.0f;
    float tablePosition_ = 0.0f;
    float targetTablePosition_ = 0.0f;
    float positionSmoothing_ = 0.0045f;
    float tableBlend_ = 0.0f;
    int tableA_ = WavetableBank::Sine;
    int tableB_ = WavetableBank::Sine;
    int mip_ = 0;
    float mipBlend_ = 0.0f;
};

} // namespace dubstep
