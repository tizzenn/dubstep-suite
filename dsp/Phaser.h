#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace dubstep
{

struct PhaserSweep
{
    static float frequency(float position) noexcept
    {
        if (!std::isfinite(position))
            position = 0.5f;
        position = std::max(0.0f, std::min(1.0f, position));
        return 150.0f * std::pow(30.0f, position); // 150 Hz .. 4.5 kHz
    }

    // First-order all-pass coefficient. Call only at bounded control rate,
    // never once per audio sample.
    static float coefficient(float frequencyHz, float sampleRate) noexcept
    {
        if (!std::isfinite(frequencyHz) || !std::isfinite(sampleRate) || sampleRate <= 0.0f)
            return 0.0f;
        const float safeFrequency = std::max(20.0f, std::min(frequencyHz, sampleRate * 0.45f));
        const float tangent = std::tan(3.14159265358979323846f * safeFrequency / sampleRate);
        if (!std::isfinite(tangent) || tangent <= 0.0f)
            return 0.0f;
        const float value = (tangent - 1.0f) / (tangent + 1.0f);
        return std::max(-0.999f, std::min(0.999f, value));
    }

    static float coefficientFromPosition(float position, float sampleRate) noexcept
    {
        return coefficient(frequency(position), sampleRate);
    }
};

// Four fixed first-order all-pass stages with a bounded feedback loop.
// One instance belongs to each voice. The dedicated sub never enters here.
class PhaserVoice
{
public:
    static constexpr float kMaxFeedback = 0.95f;

    float process(float input, float coefficient, float feedback, float mix) noexcept
    {
        if (!std::isfinite(input))
            input = 0.0f;
        if (!std::isfinite(coefficient))
            coefficient = 0.0f;
        if (!std::isfinite(feedback))
            feedback = 0.0f;
        if (!std::isfinite(mix))
            mix = 0.0f;

        coefficient = std::max(-0.999f, std::min(0.999f, coefficient));
        feedback = std::max(0.0f, std::min(kMaxFeedback, feedback));
        mix = std::max(0.0f, std::min(1.0f, mix));

        float stageInput = input + feedback * feedbackSample_;
        for (std::size_t stage = 0; stage < kStages; ++stage)
        {
            const float output = coefficient * stageInput +
                                 inputHistory_[stage] -
                                 coefficient * outputHistory_[stage];
            inputHistory_[stage] = stageInput;
            outputHistory_[stage] = output;
            stageInput = output;
        }
        feedbackSample_ = stageInput;
        return input + (stageInput - input) * mix;
    }

    void reset() noexcept
    {
        inputHistory_.fill(0.0f);
        outputHistory_.fill(0.0f);
        feedbackSample_ = 0.0f;
    }

private:
    static constexpr std::size_t kStages = 4;
    std::array<float, kStages> inputHistory_{};
    std::array<float, kStages> outputHistory_{};
    float feedbackSample_ = 0.0f;
};

} // namespace dubstep
