#include "../dsp/LabController.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

class FakeLabBridge
{
public:
    static constexpr std::size_t kCount = 5;
    std::array<float, kCount> values{{50.0f, 5.0f, 1.0f, 0.0f, 25.0f}};

    std::size_t parameterCount() const noexcept { return kCount; }

    bool capture(float* destination, std::size_t count) const noexcept
    {
        if (destination == nullptr || count != kCount)
            return false;
        for (std::size_t i = 0; i < count; ++i)
            destination[i] = values[i];
        return true;
    }

    bool restore(const float* snapshot, std::size_t count) noexcept
    {
        if (snapshot == nullptr || count != kCount)
            return false;
        for (std::size_t i = 0; i < count; ++i)
            values[i] = snapshot[i];
        return true;
    }

    bool describeLabParameters(dubstep::LabParameterSpec* destination,
                               std::size_t count) const noexcept
    {
        if (destination == nullptr || count != kCount)
            return false;
        const dubstep::LabParameterSpec specs[kCount] = {
            {dubstep::LabParameterKind::Float, 0.0f, 100.0f, 0},
            {dubstep::LabParameterKind::Integer, 0.0f, 10.0f, 0},
            {dubstep::LabParameterKind::Choice, 0.0f, 3.0f, 4},
            {dubstep::LabParameterKind::Boolean, 0.0f, 1.0f, 0},
            {dubstep::LabParameterKind::Float, 0.0f, 100.0f, 0}
        };
        for (std::size_t i = 0; i < count; ++i)
            destination[i] = specs[i];
        return true;
    }
};

int main()
{
    using namespace dubstep;
    FakeLabBridge bridge;
    LabController<FakeLabBridge> lab(bridge);
    assert(!lab.recallA());
    assert(lab.begin());
    assert(lab.active() && lab.parameterCount() == FakeLabBridge::kCount);
    assert(!lab.begin());

    std::array<float, FakeLabBridge::kCount> initial{};
    assert(lab.capture(initial.data(), initial.size()));
    assert(initial == bridge.values);
    assert(lab.saveA());

    const std::array<std::uint8_t, 2> selected{{0, 2}};
    assert(lab.mutateSelected(selected.data(), selected.size(), 1.0f, 0x12345678u));
    const auto mutated = bridge.values;
    assert(mutated[0] != initial[0] || mutated[2] != initial[2]);
    assert(mutated[1] == initial[1] && mutated[3] == initial[3] && mutated[4] == initial[4]);
    assert(lab.canUndo() && !lab.canRedo());

    assert(lab.saveB());
    assert(lab.undo());
    assert(bridge.values == initial);
    assert(lab.canRedo());
    assert(lab.redo());
    assert(bridge.values == mutated);

    assert(lab.recallA());
    assert(bridge.values == initial);
    assert(lab.undo());
    assert(bridge.values == mutated);
    assert(lab.recallB());
    assert(bridge.values == mutated);

    const auto beforeInvalid = bridge.values;
    const std::array<std::uint8_t, 2> duplicate{{0, 0}};
    assert(!lab.mutate(specs.data(), duplicate.data(), duplicate.size(), 1.0f, 7));
    assert(bridge.values == beforeInvalid);

    std::array<float, FakeLabBridge::kCount> captured{};
    assert(lab.capture(captured.data(), captured.size()));
    assert(captured == bridge.values);
    lab.end();
    assert(!lab.active() && !lab.canUndo() && !lab.recallA());
    return 0;
}
