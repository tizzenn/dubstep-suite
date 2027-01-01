#include "../dsp/TeacherSession.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <limits>

int main()
{
    using Session = dubstep::TeacherSession;
    std::array<float, 61> values{};
    values[3] = 42.0f;
    Session session;

    assert(!session.begin(0, values.data(), values.size()));
    assert(!session.begin(2, values.data(), 65));
    auto invalidValues = values;
    invalidValues[7] = std::numeric_limits<float>::quiet_NaN();
    assert(!session.begin(2, invalidValues.data(), invalidValues.size()));
    assert(session.begin(2, values.data(), values.size()));
    assert(session.active());
    assert(session.stage() == Session::Stage::Listen);
    assert(!session.markExplained());
    assert(session.markListened());
    assert(session.markExplained());
    assert(session.markTried());
    assert(session.markCompared());
    assert(session.stage() == Session::Stage::Check);

    const std::uint8_t indices[] = {3};
    const float targets[] = {42.0f};
    const float tolerances[] = {0.01f};
    assert(!session.check(values.data(), indices, targets, tolerances, 1, false));
    auto invalidTargets = targets[0];
    invalidTargets = std::numeric_limits<float>::quiet_NaN();
    assert(!session.check(values.data(), indices, &invalidTargets, tolerances, 1, true));
    auto invalidTolerance = tolerances[0];
    invalidTolerance = std::numeric_limits<float>::infinity();
    assert(!session.check(values.data(), indices, targets, &invalidTolerance, 1, true));
    const std::uint8_t duplicateIndices[] = {3, 3};
    const float duplicateTargets[] = {42.0f, 42.0f};
    const float duplicateTolerances[] = {0.01f, 0.01f};
    assert(!session.check(values.data(), duplicateIndices, duplicateTargets, duplicateTolerances, 2, true));
    assert(!session.check(values.data(), indices, targets, tolerances, 62, true));
    assert(session.check(values.data(), indices, targets, tolerances, 1, true));
    assert(session.checked());
    assert(session.continueLesson() == Session::Result::StepComplete);
    assert(session.stepIndex() == 1);
    assert(session.stage() == Session::Stage::Listen);
    assert(!session.checked());

    values[3] = 50.0f;
    session.captureStepStart(values.data(), values.size());
    const float previousSnapshot = values[3];
    invalidValues = values;
    invalidValues[3] = std::numeric_limits<float>::quiet_NaN();
    session.captureStepStart(invalidValues.data(), invalidValues.size());
    std::array<float, 61> restored{};
    assert(session.resetStepStart(restored.data(), restored.size()));
    assert(restored[3] == previousSnapshot);
    assert(!session.resetStepStart(restored.data(), 52));

    assert(session.markListened());
    assert(session.markExplained());
    assert(session.markTried());
    assert(session.markCompared());
    assert(session.check(values.data(), nullptr, nullptr, nullptr, 0, true));
    assert(session.continueLesson() == Session::Result::LessonComplete);
    assert(!session.active());
    assert(session.stage() == Session::Stage::Complete);
    session.end();
    assert(session.stage() == Session::Stage::Idle);
    return 0;
}
