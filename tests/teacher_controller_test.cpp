#include "../dsp/TeacherController.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

class FakeTeacherBridge
{
public:
    static constexpr std::size_t kCount = 57;

    FakeTeacherBridge()
    {
        for (std::size_t i = 0; i < values.size(); ++i)
            values[i] = static_cast<float>(i);
    }

    std::size_t parameterCount() const noexcept { return kCount; }

    bool capture(float* destination, std::size_t count) const noexcept
    {
        if (destination == nullptr || count != kCount)
            return false;
        std::copy(values.begin(), values.end(), destination);
        return true;
    }

    bool restore(const float* snapshot, std::size_t count) noexcept
    {
        if (snapshot == nullptr || count != kCount)
            return false;
        std::copy(snapshot, snapshot + count, values.begin());
        return true;
    }

    bool resolveTargets(const dubstep::TeacherParameterAdapter::Target* targets,
                        std::size_t count, std::uint8_t* indices,
                        float* resolved, float* tolerances) const noexcept
    {
        if (count > kCount || (count != 0 &&
            (targets == nullptr || indices == nullptr || resolved == nullptr || tolerances == nullptr)))
            return false;
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto& target = targets[i];
            if (target.parameterIndex < 0 || target.parameterIndex >= static_cast<int>(kCount))
                return false;
            indices[i] = static_cast<std::uint8_t>(target.parameterIndex);
            switch (target.kind)
            {
                case dubstep::TeacherParameterAdapter::TargetKind::Numeric:
                    resolved[i] = target.numericValue;
                    tolerances[i] = std::max(0.01f, std::fabs(resolved[i]) * 0.02f);
                    break;
                case dubstep::TeacherParameterAdapter::TargetKind::Boolean:
                    resolved[i] = target.booleanValue ? 1.0f : 0.0f;
                    tolerances[i] = 0.0f;
                    break;
                case dubstep::TeacherParameterAdapter::TargetKind::Choice:
                    if (target.choiceLabel == nullptr)
                        return false;
                    resolved[i] = choiceIndex(target.parameterIndex, target.choiceLabel);
                    if (resolved[i] < 0.0f)
                        return false;
                    tolerances[i] = 0.0f;
                    break;
            }
        }
        return true;
    }

    void setTargets(const dubstep::teacher_catalog::Step& step)
    {
        std::array<std::uint8_t, kCount> indices{};
        std::array<float, kCount> resolved{};
        std::array<float, kCount> tolerances{};
        assert(resolveTargets(step.targets, step.targetCount, indices.data(),
                              resolved.data(), tolerances.data()));
        for (std::size_t i = 0; i < step.targetCount; ++i)
            values[indices[i]] = resolved[i];
    }

    std::array<float, kCount> values{};

private:
    static float choiceIndex(int parameterIndex, const char* label)
    {
        struct Choice { int index; const char* label; float value; };
        static constexpr Choice choices[] = {
            {12, "Triangle", 1.0f},
            {13, "Filter A", 1.0f},
            {15, "1/8", 3.0f},
            {18, "Sine", 0.0f},
            {19, "B Morph", 3.0f},
            {36, "Tube", 1.0f}
        };
        for (const Choice& choice : choices)
            if (choice.index == parameterIndex && std::strcmp(choice.label, label) == 0)
                return choice.value;
        return -1.0f;
    }
};

int main()
{
    using Session = dubstep::TeacherSession;
    FakeTeacherBridge bridge;
    dubstep::TeacherController<FakeTeacherBridge> teacher(bridge);

    assert(!teacher.begin(dubstep::teacher_catalog::kLessonCount));
    std::size_t totalSteps = 0;
    std::size_t totalTargets = 0;

    for (std::size_t lessonIndex = 0;
         lessonIndex < dubstep::teacher_catalog::kLessonCount; ++lessonIndex)
    {
        assert(teacher.begin(lessonIndex));
        assert(teacher.active());
        assert(teacher.lessonIndex() == lessonIndex);
        const auto* lesson = teacher.lesson();
        assert(lesson != nullptr);
        assert(teacher.stepCount() == lesson->stepCount);

        for (std::size_t stepIndex = 0; stepIndex < lesson->stepCount; ++stepIndex)
        {
            const auto* step = teacher.step();
            assert(step != nullptr);
            assert(std::strcmp(step->id, lesson->steps[stepIndex].id) == 0);
            ++totalSteps;
            totalTargets += step->targetCount;

            assert(teacher.markListened());
            assert(teacher.markExplained());
            assert(teacher.markTried());
            assert(teacher.markCompared());
            assert(teacher.stage() == Session::Stage::Check);
            assert(!teacher.check(false));

            bridge.setTargets(*step);
            assert(teacher.check(true));
            const auto result = teacher.continueStep();
            if (stepIndex + 1 < lesson->stepCount)
            {
                assert(result == Session::Result::StepComplete);
                assert(teacher.stepIndex() == stepIndex + 1);
                const float before = bridge.values[52];
                bridge.values[52] = -999.0f;
                assert(teacher.resetStepStart());
                assert(bridge.values[52] == before);
            }
            else
            {
                assert(result == Session::Result::LessonComplete);
                assert(!teacher.active());
                assert(teacher.lesson() == nullptr);
            }
        }
    }

    assert(totalSteps == 23);
    assert(totalTargets == 23);
    return 0;
}
