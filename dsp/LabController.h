#pragma once

#include "LabState.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dubstep
{

// UI/control-thread-only Lab orchestration. The bridge must use the host parameter API.
template <typename ParameterBridge>
class LabController
{
public:
    static constexpr std::size_t kMaxParameters = LabHistory::kMaxParameters;

    explicit LabController(ParameterBridge& parameters) noexcept : parameters_(parameters) {}

    bool begin() noexcept
    {
        if (active_)
            return false;
        const std::size_t count = parameters_.parameterCount();
        if (count == 0 || count > kMaxParameters ||
            !parameters_.capture(working_.data(), count) ||
            !history_.begin(working_.data(), count))
            return false;
        count_ = count;
        hasA_ = false;
        hasB_ = false;
        active_ = true;
        return true;
    }

    bool saveA() noexcept { return save(a_, hasA_); }
    bool saveB() noexcept { return save(b_, hasB_); }

    bool recallA() noexcept { return recall(a_, hasA_); }
    bool recallB() noexcept { return recall(b_, hasB_); }

    bool mutate(const LabParameterSpec* specs, const std::uint8_t* selected,
                std::size_t selectedCount, float amount, std::uint32_t seed) noexcept
    {
        if (!active_ || !parameters_.capture(working_.data(), count_))
            return false;
        if (!LabMutation::mutate(working_.data(), candidate_.data(), count_, specs,
                                 selected, selectedCount, amount, seed))
            return false;
        if (!parameters_.restore(candidate_.data(), count_))
            return false;
        if (!history_.push(candidate_.data(), count_))
        {
            parameters_.restore(working_.data(), count_);
            return false;
        }
        working_ = candidate_;
        return true;
    }

    bool mutateSelected(const std::uint8_t* selected, std::size_t selectedCount,
                        float amount, std::uint32_t seed) noexcept
    {
        if (!active_ || !parameters_.describeLabParameters(specs_.data(), count_))
            return false;
        return mutate(specs_.data(), selected, selectedCount, amount, seed);
    }

    bool undo() noexcept
    {
        if (!active_ || !history_.undo(candidate_.data(), count_))
            return false;
        if (!parameters_.restore(candidate_.data(), count_))
        {
            history_.redo(working_.data(), count_);
            return false;
        }
        working_ = candidate_;
        return true;
    }

    bool redo() noexcept
    {
        if (!active_ || !history_.redo(candidate_.data(), count_))
            return false;
        if (!parameters_.restore(candidate_.data(), count_))
        {
            history_.undo(working_.data(), count_);
            return false;
        }
        working_ = candidate_;
        return true;
    }

    bool capture(float* destination, std::size_t count) const noexcept
    {
        return active_ && destination != nullptr && count == count_ &&
               parameters_.capture(destination, count_);
    }

    void end() noexcept
    {
        history_.clear();
        count_ = 0;
        hasA_ = false;
        hasB_ = false;
        active_ = false;
    }

    bool active() const noexcept { return active_; }
    bool hasSnapshotA() const noexcept { return hasA_; }
    bool hasSnapshotB() const noexcept { return hasB_; }
    bool canUndo() const noexcept { return active_ && history_.canUndo(); }
    bool canRedo() const noexcept { return active_ && history_.canRedo(); }
    std::size_t parameterCount() const noexcept { return active_ ? count_ : 0; }

private:
    bool save(std::array<float, kMaxParameters>& destination, bool& available) noexcept
    {
        if (!active_ || !parameters_.capture(working_.data(), count_))
            return false;
        destination = working_;
        available = true;
        return true;
    }

    bool recall(const std::array<float, kMaxParameters>& snapshot, bool available) noexcept
    {
        if (!active_ || !available)
            return false;
        if (!parameters_.restore(snapshot.data(), count_))
            return false;
        if (!history_.push(snapshot.data(), count_))
        {
            parameters_.restore(working_.data(), count_);
            return false;
        }
        working_ = snapshot;
        return true;
    }

    ParameterBridge& parameters_;
    LabHistory history_;
    std::array<float, kMaxParameters> working_{};
    std::array<float, kMaxParameters> candidate_{};
    std::array<float, kMaxParameters> a_{};
    std::array<float, kMaxParameters> b_{};
    std::array<LabParameterSpec, kMaxParameters> specs_{};
    std::size_t count_ = 0;
    bool active_ = false;
    bool hasA_ = false;
    bool hasB_ = false;
};

} // namespace dubstep
