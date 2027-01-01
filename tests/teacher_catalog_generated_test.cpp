#include "../plugins/Dubstep Suite/src/TeacherLessonCatalog.generated.h"
#include <cassert>
#include <cstring>

int main()
{
    using namespace dubstep::teacher_catalog;
    assert(kParameterCount == 69);
    assert(kLessonCount == 7);
    std::size_t stepCount = 0;
    std::size_t targetCount = 0;
    bool sawChoice = false;
    bool sawBoolean = false;
    for (std::size_t l = 0; l < kLessonCount; ++l)
    {
        assert(kLessons[l].steps != nullptr);
        for (std::size_t s = 0; s < kLessons[l].stepCount; ++s)
        {
            const Step& step = kLessons[l].steps[s];
            ++stepCount;
            for (std::size_t p = 0; p < step.parameterCount; ++p)
                assert(step.parameterIndices[p] < kParameterCount);
            for (std::size_t t = 0; t < step.targetCount; ++t)
            {
                const auto& target = step.targets[t];
                assert(target.parameterIndex >= 0 && target.parameterIndex < static_cast<int>(kParameterCount));
                sawChoice |= target.kind == dubstep::TeacherParameterAdapter::TargetKind::Choice;
                sawBoolean |= target.kind == dubstep::TeacherParameterAdapter::TargetKind::Boolean;
                ++targetCount;
            }
        }
    }
    assert(stepCount == 23);
    assert(targetCount == 23);
    assert(sawChoice && sawBoolean);
    const Step& wobble = kLessons[1].steps[1];
    assert(wobble.targetCount == 3);
    assert(std::strcmp(wobble.targets[1].choiceLabel, "Filter A") == 0);
    return 0;
}
