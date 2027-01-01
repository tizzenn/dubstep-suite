#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace dubstep
{

// Fixed-capacity, control-thread-only Lab history. Never use from process().
class LabHistory
{
public:
    static constexpr std::size_t kMaxParameters = 80;
    static constexpr std::size_t kDepth = 16;

    bool begin(const float* values, std::size_t count) noexcept
    {
        if (!valid(values, count))
            return false;
        clear();
        copyInto(entries_[0], values, count);
        count_ = count;
        size_ = 1;
        cursor_ = 0;
        return true;
    }

    bool push(const float* values, std::size_t count) noexcept
    {
        if (size_ == 0 || count != count_ || !valid(values, count))
            return false;

        // A new edit after undo discards the redo branch.
        size_ = cursor_ + 1;
        if (size_ == kDepth)
        {
            for (std::size_t i = 1; i < size_; ++i)
                entries_[i - 1] = entries_[i];
            --size_;
            --cursor_;
        }

        copyInto(entries_[size_], values, count);
        cursor_ = size_;
        ++size_;
        return true;
    }

    bool undo(float* destination, std::size_t count) noexcept
    {
        if (destination == nullptr || count != count_ || size_ == 0 || cursor_ == 0)
            return false;
        --cursor_;
        copyOut(entries_[cursor_], destination, count_);
        return true;
    }

    bool redo(float* destination, std::size_t count) noexcept
    {
        if (destination == nullptr || count != count_ || size_ == 0 || cursor_ + 1 >= size_)
            return false;
        ++cursor_;
        copyOut(entries_[cursor_], destination, count_);
        return true;
    }

    bool current(float* destination, std::size_t count) const noexcept
    {
        if (destination == nullptr || count != count_ || size_ == 0)
            return false;
        copyOut(entries_[cursor_], destination, count_);
        return true;
    }

    void clear() noexcept
    {
        size_ = 0;
        cursor_ = 0;
        count_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t cursor() const noexcept { return cursor_; }
    std::size_t parameterCount() const noexcept { return count_; }
    bool canUndo() const noexcept { return size_ != 0 && cursor_ != 0; }
    bool canRedo() const noexcept { return size_ != 0 && cursor_ + 1 < size_; }

private:
    using Snapshot = std::array<float, kMaxParameters>;

    static bool valid(const float* values, std::size_t count) noexcept
    {
        if (values == nullptr || count == 0 || count > kMaxParameters)
            return false;
        for (std::size_t i = 0; i < count; ++i)
            if (!std::isfinite(values[i]))
                return false;
        return true;
    }

    static void copyInto(Snapshot& destination, const float* source,
                         std::size_t count) noexcept
    {
        for (std::size_t i = 0; i < count; ++i)
            destination[i] = source[i];
    }

    static void copyOut(const Snapshot& source, float* destination,
                        std::size_t count) noexcept
    {
        for (std::size_t i = 0; i < count; ++i)
            destination[i] = source[i];
    }

    std::array<Snapshot, kDepth> entries_{};
    std::size_t count_ = 0;
    std::size_t size_ = 0;
    std::size_t cursor_ = 0;
};

enum class LabParameterKind : std::uint8_t
{
    Float, Integer, Choice, Boolean
};

struct LabParameterSpec
{
    LabParameterKind kind = LabParameterKind::Float;
    float minimum = 0.0f;
    float maximum = 1.0f;
    std::uint16_t choiceCount = 0;
};

// Deterministic, selected-only parameter mutation. It returns a working snapshot;
// the caller decides when to apply it through the host parameter API.
class LabMutation
{
public:
    static constexpr std::size_t kMaxParameters = LabHistory::kMaxParameters;

    static bool mutate(const float* current, float* destination, std::size_t count,
                       const LabParameterSpec* specs, const std::uint8_t* selected,
                       std::size_t selectedCount, float amount,
                       std::uint32_t seed) noexcept
    {
        if (current == nullptr || destination == nullptr || specs == nullptr ||
            count == 0 || count > kMaxParameters || selectedCount > count ||
            (selectedCount != 0 && selected == nullptr) ||
            !std::isfinite(amount) || amount < 0.0f || amount > 1.0f)
            return false;

        std::array<float, kMaxParameters> candidate{};
        for (std::size_t i = 0; i < count; ++i)
        {
            if (!std::isfinite(current[i]))
                return false;
            candidate[i] = current[i];
        }

        for (std::size_t i = 0; i < selectedCount; ++i)
        {
            const std::size_t index = selected[i];
            if (index >= count)
                return false;
            for (std::size_t j = 0; j < i; ++j)
                if (selected[j] == selected[i])
                    return false;

            const LabParameterSpec& spec = specs[index];
            if (!std::isfinite(spec.minimum) || !std::isfinite(spec.maximum) ||
                spec.minimum > spec.maximum ||
                current[index] < spec.minimum || current[index] > spec.maximum)
                return false;

            switch (spec.kind)
            {
                case LabParameterKind::Float:
                    break;
                case LabParameterKind::Integer:
                    if (std::round(current[index]) != current[index])
                        return false;
                    break;
                case LabParameterKind::Choice:
                    if (spec.choiceCount < 2 || std::round(current[index]) != current[index] ||
                        current[index] < 0.0f ||
                        current[index] >= static_cast<float>(spec.choiceCount))
                        return false;
                    break;
                case LabParameterKind::Boolean:
                    if (current[index] != 0.0f && current[index] != 1.0f)
                        return false;
                    break;
            }
        }

        if (amount > 0.0f)
        {
            std::uint32_t state = seed == 0 ? 0x9e3779b9u : seed;
            for (std::size_t i = 0; i < selectedCount; ++i)
            {
                const std::size_t index = selected[i];
                const LabParameterSpec& spec = specs[index];
                const float unit = randomUnit(state);
                if (spec.kind == LabParameterKind::Boolean)
                {
                    if (unit < amount)
                        candidate[index] = current[index] == 0.0f ? 1.0f : 0.0f;
                }
                else if (spec.kind == LabParameterKind::Choice)
                {
                    if (unit < amount)
                    {
                        const std::uint32_t offset = 1u + (next(state) % (spec.choiceCount - 1u));
                        const auto oldChoice = static_cast<std::uint32_t>(current[index]);
                        candidate[index] = static_cast<float>((oldChoice + offset) % spec.choiceCount);
                    }
                }
                else
                {
                    const float span = spec.maximum - spec.minimum;
                    const float signedUnit = randomUnit(state) * 2.0f - 1.0f;
                    float value = current[index] + signedUnit * span * 0.25f * amount;
                    value = std::max(spec.minimum, std::min(value, spec.maximum));
                    if (spec.kind == LabParameterKind::Integer)
                    {
                        value = std::round(value);
                        if (value == current[index] && span >= 1.0f)
                        {
                            value = current[index] + (signedUnit < 0.0f ? -1.0f : 1.0f);
                            value = std::max(spec.minimum, std::min(value, spec.maximum));
                        }
                    }
                    candidate[index] = value;
                }
            }
        }

        for (std::size_t i = 0; i < count; ++i)
            destination[i] = candidate[i];
        return true;
    }

private:
    static std::uint32_t next(std::uint32_t& state) noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    static float randomUnit(std::uint32_t& state) noexcept
    {
        return static_cast<float>(next(state) >> 8) * (1.0f / 16777216.0f);
    }
};

} // namespace dubstep
