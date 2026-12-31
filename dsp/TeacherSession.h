#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>

namespace dubstep
{

// UI/control-thread-only Teacher state. The audio callback must never read this.
class TeacherSession
{
public:
    static constexpr std::size_t kMaxParameters = 64;

    enum class Stage : std::uint8_t
    {
        Idle, Listen, Explain, Try, Compare, Check, Complete
    };

    enum class Result : std::uint8_t
    {
        NotReady, Advanced, StepComplete, LessonComplete, Invalid
    };

    bool begin(std::uint8_t stepCount, const float* current, std::size_t parameterCount) noexcept
    {
        if (stepCount == 0 || current == nullptr || parameterCount == 0 ||
            parameterCount > kMaxParameters)
            return false;
        for (std::size_t i = 0; i < parameterCount; ++i)
            if (!std::isfinite(current[i]))
                return false;
        stepCount_ = stepCount;
        stepIndex_ = 0;
        parameterCount_ = parameterCount;
        capture(current);
        stage_ = Stage::Listen;
        active_ = true;
        return true;
    }

    void captureStepStart(const float* current, std::size_t parameterCount) noexcept
    {
        if (!active_ || current == nullptr || parameterCount != parameterCount_)
            return;
        for (std::size_t i = 0; i < parameterCount_; ++i)
            if (!std::isfinite(current[i]))
                return;
        capture(current);
    }

    bool copyStepStart(float* destination, std::size_t parameterCount) const noexcept
    {
        if (!active_ || destination == nullptr || parameterCount != parameterCount_)
            return false;
        for (std::size_t i = 0; i < parameterCount_; ++i)
            destination[i] = stepStart_[i];
        return true;
    }

    bool markListened() noexcept { return move(Stage::Listen, Stage::Explain); }
    bool markExplained() noexcept { return move(Stage::Explain, Stage::Try); }
    bool markTried() noexcept { return move(Stage::Try, Stage::Compare); }
    bool markCompared() noexcept { return move(Stage::Compare, Stage::Check); }

    bool check(const float* current, const std::uint8_t* indices,
               const float* targets, const float* tolerances,
               std::size_t targetCount, bool listeningConfirmed) noexcept
    {
        if (!active_ || stage_ != Stage::Check || current == nullptr ||
            targetCount > parameterCount_ ||
            (targetCount != 0 && (indices == nullptr || targets == nullptr || tolerances == nullptr)))
            return false;

        for (std::size_t i = 0; i < targetCount; ++i)
        {
            const std::size_t index = indices[i];
            if (index >= parameterCount_ || !std::isfinite(current[index]) ||
                !std::isfinite(targets[i]) || !std::isfinite(tolerances[i]) || tolerances[i] < 0.0f)
                return false;
            for (std::size_t previous = 0; previous < i; ++previous)
                if (indices[previous] == indices[i])
                    return false;
            const float delta = current[index] - targets[i];
            if (delta > tolerances[i] || delta < -tolerances[i])
                return false;
        }
        if (!listeningConfirmed)
            return false;
        checked_ = true;
        return true;
    }

    Result continueLesson() noexcept
    {
        if (!active_ || stage_ != Stage::Check || !checked_)
            return Result::NotReady;
        checked_ = false;
        if (static_cast<unsigned>(stepIndex_) + 1u >= stepCount_)
        {
            stage_ = Stage::Complete;
            active_ = false;
            return Result::LessonComplete;
        }
        ++stepIndex_;
        stage_ = Stage::Listen;
        return Result::StepComplete;
    }

    bool resetStepStart(float* destination, std::size_t parameterCount) const noexcept
    {
        return copyStepStart(destination, parameterCount);
    }

    void end() noexcept
    {
        active_ = false;
        checked_ = false;
        stage_ = Stage::Idle;
        stepCount_ = stepIndex_ = 0;
        parameterCount_ = 0;
    }

    bool active() const noexcept { return active_; }
    bool checked() const noexcept { return checked_; }
    std::uint8_t stepIndex() const noexcept { return stepIndex_; }
    std::uint8_t stepCount() const noexcept { return stepCount_; }
    Stage stage() const noexcept { return stage_; }

private:
    bool move(Stage expected, Stage next) noexcept
    {
        if (!active_ || stage_ != expected)
            return false;
        stage_ = next;
        return true;
    }

    void capture(const float* current) noexcept
    {
        for (std::size_t i = 0; i < parameterCount_; ++i)
            stepStart_[i] = current[i];
    }

    std::array<float, kMaxParameters> stepStart_{};
    std::size_t parameterCount_ = 0;
    std::uint8_t stepCount_ = 0;
    std::uint8_t stepIndex_ = 0;
    Stage stage_ = Stage::Idle;
    bool active_ = false;
    bool checked_ = false;
};

} // namespace dubstep
