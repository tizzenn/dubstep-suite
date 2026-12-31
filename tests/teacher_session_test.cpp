#include "../dsp/TeacherSession.h"

#include <array>
#include <cassert>
#include <cstdint>

int main()
{
    using Session = dubstep::TeacherSession;
    std::array<float, 53> values{};
    values[3] = 42.0f;
    Session session;

    assert(!session.begin(0, values.data(), values.size()));
    assert(!session.begin(2, values.data(), 65));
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
    assert(session.check(values.data(), indices, targets, tolerances, 1, true));
    assert(session.checked());
    assert(session.continueLesson() == Session::Result::StepComplete);
    assert(session.stepIndex() == 1);
    assert(session.stage() == Session::Stage::Listen);
    assert(!session.checked());

    values[3] = 50.0f;
    session.captureStepStart(values.data(), values.size());
    std::array<float, 53> restored{};
    assert(session.resetStepStart(restored.data(), restored.size()));
    assert(restored[3] == 50.0f);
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
