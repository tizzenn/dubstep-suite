#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace dubstep
{

// Transport-synchronised stereo beat repeat. Call once per process block, after
// the synth/space mix. Fixed memory; never allocates and never blocks.
class BeatRepeat
{
public:
    static constexpr std::size_t kMaxLoopSamples = 192000; // 2 s at 96 kHz
    static constexpr std::size_t kCrossfadeSamples = 64;

    void prepare(double sampleRate, float initialMix) noexcept
    {
        sampleRate_ = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 44100.0;
        mixCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.005 * sampleRate_)));
        mixCurrent_ = mixTarget_ = std::max(0.0f, std::min(initialMix, 1.0f));
        reset();
    }

    bool process(float* left, float* right, int frames, double sampleRate,
                 bool enabled, bool transportValid, bool playing,
                 bool tempoValid, bool ppqValid, double bpm, double ppqPosition,
                 float divisionBeats, float mix) noexcept
    {
        if (!enabled || left == nullptr || right == nullptr || frames <= 0 ||
            !transportValid || !playing || !tempoValid || !ppqValid ||
            !std::isfinite(sampleRate) || sampleRate < 8000.0 || sampleRate > 96000.0 ||
            !std::isfinite(bpm) || bpm < 30.0 || bpm > 300.0 ||
            !std::isfinite(ppqPosition) || !validDivision(divisionBeats) ||
            !std::isfinite(mix))
        {
            reset();
            return false;
        }

        const double exactLength = sampleRate * 60.0 / bpm * static_cast<double>(divisionBeats);
        if (!std::isfinite(exactLength) || exactLength < 64.0 ||
            exactLength > static_cast<double>(kMaxLoopSamples))
        {
            reset();
            return false;
        }
        const std::size_t requestedLength = static_cast<std::size_t>(std::llround(exactLength));
        if (requestedLength < 64 || requestedLength > kMaxLoopSamples)
        {
            reset();
            return false;
        }

        const bool discontinuity = active_ &&
            (std::fabs(bpm - lastBpm_) > 0.01 ||
             std::fabs(static_cast<double>(divisionBeats) - lastDivisionBeats_) > 1.0e-6 ||
             std::fabs(sampleRate - lastSampleRate_) > 0.1 ||
             std::fabs(ppqPosition - expectedPpq_) > 0.02);
        if (!active_ || discontinuity)
        {
            reset();
            loopSamples_ = requestedLength;
            lastBpm_ = bpm;
            lastSampleRate_ = sampleRate;
            lastDivisionBeats_ = static_cast<double>(divisionBeats);
            double phase = std::fmod(ppqPosition, static_cast<double>(divisionBeats));
            if (phase < 0.0)
                phase += static_cast<double>(divisionBeats);
            const double remainingBeats = phase < 1.0e-9
                ? 0.0 : static_cast<double>(divisionBeats) - phase;
            waitSamples_ = static_cast<std::size_t>(
                std::ceil(remainingBeats * 60.0 / bpm * sampleRate));
            active_ = true;
        }

        mixTarget_ = std::max(0.0f, std::min(mix, 1.0f));
        const std::size_t crossfade = std::min(kCrossfadeSamples, loopSamples_ / 4);
        for (int frame = 0; frame < frames; ++frame)
        {
            const float inputL = left[frame];
            const float inputR = right[frame];
            mixCurrent_ += (mixTarget_ - mixCurrent_) * mixCoeff_;
            if (waitSamples_ != 0)
            {
                --waitSamples_;
                continue;
            }

            if (!loopReady_)
            {
                bufferL_[capturePosition_] = inputL;
                bufferR_[capturePosition_] = inputR;
                ++capturePosition_;
                if (capturePosition_ == loopSamples_)
                {
                    loopReady_ = true;
                    playbackPosition_ = 0;
                }
                continue;
            }

            float wetL = bufferL_[playbackPosition_];
            float wetR = bufferR_[playbackPosition_];
            if (crossfade != 0 && playbackPosition_ < crossfade)
            {
                const float t = static_cast<float>(playbackPosition_ + 1) /
                                static_cast<float>(crossfade);
                const std::size_t tail = loopSamples_ - crossfade + playbackPosition_;
                wetL = bufferL_[tail] * (1.0f - t) + wetL * t;
                wetR = bufferR_[tail] * (1.0f - t) + wetR * t;
            }
            left[frame] = inputL + (wetL - inputL) * mixCurrent_;
            right[frame] = inputR + (wetR - inputR) * mixCurrent_;
            ++playbackPosition_;
            if (playbackPosition_ == loopSamples_)
                playbackPosition_ = 0;
        }

        expectedPpq_ = ppqPosition +
            static_cast<double>(frames) * bpm / (60.0 * sampleRate);
        return true;
    }

    void reset() noexcept
    {
        active_ = false;
        loopReady_ = false;
        loopSamples_ = 0;
        capturePosition_ = 0;
        playbackPosition_ = 0;
        waitSamples_ = 0;
        lastBpm_ = 0.0;
        lastSampleRate_ = 0.0;
        lastDivisionBeats_ = 0.0;
        expectedPpq_ = 0.0;
    }

    bool active() const noexcept { return active_; }
    bool loopReady() const noexcept { return loopReady_; }
    std::size_t loopSamples() const noexcept { return loopSamples_; }
    std::size_t capturedSamples() const noexcept { return capturePosition_; }

private:
    static bool validDivision(float division) noexcept
    {
        return std::fabs(division - 0.25f) < 1.0e-6f ||
               std::fabs(division - 0.5f) < 1.0e-6f ||
               std::fabs(division - 1.0f) < 1.0e-6f;
    }

    std::array<float, kMaxLoopSamples> bufferL_{};
    std::array<float, kMaxLoopSamples> bufferR_{};
    std::size_t loopSamples_ = 0;
    std::size_t capturePosition_ = 0;
    std::size_t playbackPosition_ = 0;
    std::size_t waitSamples_ = 0;
    double lastBpm_ = 0.0;
    double lastSampleRate_ = 0.0;
    double sampleRate_ = 44100.0;
    double lastDivisionBeats_ = 0.0;
    double expectedPpq_ = 0.0;
    float mixCurrent_ = 1.0f;
    float mixTarget_ = 1.0f;
    float mixCoeff_ = 1.0f;
    bool active_ = false;
    bool loopReady_ = false;
};

} // namespace dubstep
