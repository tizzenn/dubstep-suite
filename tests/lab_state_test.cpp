#include "../dsp/LabState.h"

#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

int main()
{
    using namespace dubstep;

    // Fixed-capacity history: initial state, undo/redo, branching and oldest eviction.
    std::array<float, 3> a{{1.0f, 2.0f, 3.0f}};
    std::array<float, 3> b{{4.0f, 5.0f, 6.0f}};
    std::array<float, 3> out{};
    LabHistory history;
    assert(!history.undo(out.data(), out.size()));
    assert(history.begin(a.data(), a.size()));
    assert(history.size() == 1 && !history.canUndo());
    assert(history.push(b.data(), b.size()));
    assert(history.canUndo() && !history.canRedo());
    assert(history.undo(out.data(), out.size()));
    assert(out == a && history.canRedo());
    assert(history.redo(out.data(), out.size()));
    assert(out == b);
    assert(history.undo(out.data(), out.size()));
    std::array<float, 3> branch{{7.0f, 8.0f, 9.0f}};
    assert(history.push(branch.data(), branch.size()));
    assert(!history.canRedo());
    assert(history.current(out.data(), out.size()) && out == branch);

    for (std::size_t i = 0; i < LabHistory::kDepth + 4; ++i)
    {
        std::array<float, 3> next{{static_cast<float>(i + 10), 0.0f, 0.0f}};
        assert(history.push(next.data(), next.size()));
    }
    assert(history.size() == LabHistory::kDepth);
    std::size_t undoCount = 0;
    while (history.undo(out.data(), out.size()))
        ++undoCount;
    assert(undoCount == LabHistory::kDepth - 1);
    assert(!history.canUndo());

    const float nan = std::numeric_limits<float>::quiet_NaN();
    std::array<float, 3> invalid{{1.0f, nan, 3.0f}};
    const auto oldSize = history.size();
    assert(!history.push(invalid.data(), invalid.size()));
    assert(history.size() == oldSize);
    assert(!history.begin(invalid.data(), invalid.size()));
    assert(history.size() == oldSize);

    // Deterministic, selected-only mutation across continuous, integer, choice and bool.
    constexpr std::size_t count = 5;
    std::array<float, count> current{{50.0f, 5.0f, 1.0f, 0.0f, 25.0f}};
    std::array<float, count> first{};
    std::array<float, count> second{};
    std::array<LabParameterSpec, count> specs{{
        {LabParameterKind::Float, 0.0f, 100.0f, 0},
        {LabParameterKind::Integer, 0.0f, 10.0f, 0},
        {LabParameterKind::Choice, 0.0f, 3.0f, 4},
        {LabParameterKind::Boolean, 0.0f, 1.0f, 0},
        {LabParameterKind::Float, 0.0f, 100.0f, 0}
    }};
    const std::array<std::uint8_t, 3> selected{{0, 2, 3}};
    assert(LabMutation::mutate(current.data(), first.data(), count, specs.data(),
                               selected.data(), selected.size(), 1.0f, 0x12345678u));
    assert(LabMutation::mutate(current.data(), second.data(), count, specs.data(),
                               selected.data(), selected.size(), 1.0f, 0x12345678u));
    assert(first == second);
    assert(first[0] >= 0.0f && first[0] <= 100.0f);
    assert(first[1] == current[1]);
    assert(first[2] >= 0.0f && first[2] < 4.0f && first[2] != current[2]);
    assert(first[3] == 1.0f);
    assert(first[4] == current[4]);

    std::array<float, count> unchanged{};
    assert(LabMutation::mutate(current.data(), unchanged.data(), count, specs.data(),
                               selected.data(), selected.size(), 0.0f, 0));
    assert(unchanged == current);

    // Different seeds are allowed to produce different continuous mutations.
    assert(LabMutation::mutate(current.data(), second.data(), count, specs.data(),
                               selected.data(), selected.size(), 1.0f, 0x87654321u));
    assert(second != first);

    // Rejection is transactional: destination remains untouched.
    std::array<float, count> sentinel{{-1, -1, -1, -1, -1}};
    const auto before = sentinel;
    const std::array<std::uint8_t, 2> duplicate{{0, 0}};
    assert(!LabMutation::mutate(current.data(), sentinel.data(), count, specs.data(),
                                duplicate.data(), duplicate.size(), 1.0f, 42));
    assert(sentinel == before);
    const std::array<std::uint8_t, 1> outOfRange{{9}};
    assert(!LabMutation::mutate(current.data(), sentinel.data(), count, specs.data(),
                                outOfRange.data(), outOfRange.size(), 1.0f, 42));
    assert(sentinel == before);

    auto badSpecs = specs;
    badSpecs[2].choiceCount = 1;
    assert(!LabMutation::mutate(current.data(), sentinel.data(), count, badSpecs.data(),
                                selected.data(), selected.size(), 1.0f, 42));
    assert(sentinel == before);
    return 0;
}
