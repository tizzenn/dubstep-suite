#pragma once

#include "TeacherSession.h"
#include "TeacherParameterAdapter.h"
#include "../plugins/Dubstep Suite/src/TeacherLessonCatalog.generated.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dubstep
{

// UI/control-thread-only orchestration. Never call from the audio callback.
template <typename ParameterBridge = TeacherParameterAdapter>
class TeacherController
{
public:
    static constexpr std::size_t kMaxParameters = TeacherSession::kMaxParameters;

    explicit TeacherController(ParameterBridge& parameters) noexcept
        : parameters_(parameters)
    {
    }

    bool begin(std::size_t lessonIndex) noexcept
    {
        if (active_ || lessonIndex >= teacher_catalog::kLessonCount)
            return false;
        const teacher_catalog::Lesson& selected = teacher_catalog::kLessons[lessonIndex];
        parameterCount_ = parameters_.parameterCount();
        if (selected.steps == nullptr || selected.stepCount == 0 ||
            selected.stepCount > 255 || parameterCount_ == 0 || parameterCount_ > kMaxParameters ||
            !parameters_.capture(values_.data(), parameterCount_))
            return false;
        if (!session_.begin(static_cast<std::uint8_t>(selected.stepCount),
                            values_.data(), parameterCount_))
            return false;
        lessonIndex_ = lessonIndex;
        active_ = true;
        return true;
    }

    bool markListened() noexcept { return active_ && session_.markListened(); }
    bool markExplained() noexcept { return active_ && session_.markExplained(); }
    bool markTried() noexcept { return active_ && session_.markTried(); }
    bool markCompared() noexcept { return active_ && session_.markCompared(); }

    bool check(bool listeningConfirmed) noexcept
    {
        if (!active_ || !parameters_.capture(values_.data(), parameterCount_))
            return false;
        const teacher_catalog::Step* current = step();
        if (current == nullptr || current->targetCount > kMaxParameters)
            return false;
        if (!parameters_.resolveTargets(current->targets, current->targetCount,
                                        targetIndices_.data(), targetValues_.data(),
                                        targetTolerances_.data()))
            return false;
        return session_.check(values_.data(), targetIndices_.data(), targetValues_.data(),
                              targetTolerances_.data(), current->targetCount,
                              listeningConfirmed);
    }

    TeacherSession::Result continueStep() noexcept
    {
        if (!active_ || !parameters_.capture(values_.data(), parameterCount_))
            return TeacherSession::Result::Invalid;
        const TeacherSession::Result result = session_.continueLesson();
        if (result == TeacherSession::Result::StepComplete)
            session_.captureStepStart(values_.data(), parameterCount_);
        else if (result == TeacherSession::Result::LessonComplete)
            active_ = false;
        return result;
    }

    bool resetStepStart() noexcept
    {
        return active_ && session_.copyStepStart(snapshot_.data(), parameterCount_) &&
               parameters_.restore(snapshot_.data(), parameterCount_);
    }

    void end() noexcept
    {
        session_.end();
        active_ = false;
        lessonIndex_ = 0;
        parameterCount_ = 0;
    }

    bool active() const noexcept { return active_; }
    std::size_t lessonIndex() const noexcept { return lessonIndex_; }
    const teacher_catalog::Lesson* lesson() const noexcept
    {
        return active_ ? &teacher_catalog::kLessons[lessonIndex_] : nullptr;
    }
    const teacher_catalog::Step* step() const noexcept
    {
        const teacher_catalog::Lesson* selected = lesson();
        if (selected == nullptr || session_.stepIndex() >= selected->stepCount)
            return nullptr;
        return &selected->steps[session_.stepIndex()];
    }
    TeacherSession::Stage stage() const noexcept { return session_.stage(); }
    std::uint8_t stepIndex() const noexcept { return session_.stepIndex(); }
    std::uint8_t stepCount() const noexcept { return session_.stepCount(); }

private:
    ParameterBridge& parameters_;
    TeacherSession session_;
    std::array<float, kMaxParameters> values_{};
    std::array<float, kMaxParameters> snapshot_{};
    std::array<std::uint8_t, kMaxParameters> targetIndices_{};
    std::array<float, kMaxParameters> targetValues_{};
    std::array<float, kMaxParameters> targetTolerances_{};
    std::size_t lessonIndex_ = 0;
    std::size_t parameterCount_ = 0;
    bool active_ = false;
};

} // namespace dubstep
