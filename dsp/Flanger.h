// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace dubstep
{

// Fixed-memory, per-voice fractional delay flanger.
// The buffer is deliberately oversized for a 7.75 ms maximum delay at
// sample rates up to 384 kHz. No allocation or clearing is needed on reset.
class FlangerVoice
{
public:
    static constexpr float kMaxFeedback = 0.85f;
    static constexpr std::size_t kBufferSize = 4096;

    float process(float input, float delaySamples, float feedback, float mix) noexcept
    {
        if (!std::isfinite(input)) input = 0.0f;
        if (!std::isfinite(delaySamples)) delaySamples = 1.0f;
        if (!std::isfinite(feedback)) feedback = 0.0f;
        if (!std::isfinite(mix)) mix = 0.0f;

        delaySamples = std::max(1.0f, std::min(delaySamples, static_cast<float>(kBufferSize - 2)));
        feedback = std::max(0.0f, std::min(feedback, kMaxFeedback));
        mix = std::max(0.0f, std::min(mix, 1.0f));

        const auto wholeDelay = static_cast<std::size_t>(delaySamples);
        const float fraction = delaySamples - static_cast<float>(wholeDelay);
        float delayed = 0.0f;
        const std::size_t requiredSamples = wholeDelay + (fraction > 0.0f ? 1u : 0u);
        if (samplesWritten_ >= requiredSamples)
        {
            const std::size_t newerIndex = (writeIndex_ - wholeDelay) & kMask;
            const float newer = buffer_[newerIndex];
            float older = newer;
            if (fraction > 0.0f)
            {
                const std::size_t olderIndex = (newerIndex - 1u) & kMask;
                older = buffer_[olderIndex];
            }
            delayed = newer + (older - newer) * fraction;
        }

        float writeValue = input + delayed * feedback;
        if (!std::isfinite(writeValue))
            writeValue = 0.0f;
        writeValue = std::max(-8.0f, std::min(writeValue, 8.0f));
        buffer_[writeIndex_] = writeValue;
        writeIndex_ = (writeIndex_ + 1u) & kMask;
        if (samplesWritten_ < kBufferSize)
            ++samplesWritten_;

        const float output = input + (delayed - input) * mix;
        return std::isfinite(output) ? output : 0.0f;
    }

    void reset() noexcept
    {
        // Old samples become unreachable; avoiding a 16 KB clear on note-on
        // keeps voice allocation bounded and prevents stale reads via the
        // samplesWritten_ warm-up guard.
        writeIndex_ = 0;
        samplesWritten_ = 0;
    }

private:
    static constexpr std::size_t kMask = kBufferSize - 1u;
    static_assert((kBufferSize & kMask) == 0u, "Flanger ring buffer must be a power of two");
    std::array<float, kBufferSize> buffer_{};
    std::size_t writeIndex_ = 0;
    std::size_t samplesWritten_ = 0;
};

struct FlangerSweep
{
    static constexpr float kCenterDelayMs = 4.25f;
    static constexpr float kExcursionMs = 3.5f;

    static float delayMilliseconds(float lfoValue, float depth) noexcept
    {
        if (!std::isfinite(lfoValue)) lfoValue = 0.0f;
        if (!std::isfinite(depth)) depth = 0.0f;
        lfoValue = std::max(-1.0f, std::min(lfoValue, 1.0f));
        depth = std::max(0.0f, std::min(depth, 1.0f));
        return kCenterDelayMs + kExcursionMs * lfoValue * depth;
    }

    static float delaySamples(float lfoValue, float depth, float sampleRate) noexcept
    {
        if (!std::isfinite(sampleRate) || sampleRate <= 0.0f)
            return 1.0f;
        return delayMilliseconds(lfoValue, depth) * 0.001f * sampleRate;
    }
};

} // namespace dubstep
