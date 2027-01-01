#pragma once

#include "mpc_plugin.h"
#include "LabState.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace dubstep
{

// Control-thread bridge between validated lesson targets and the SDK parameter API.
// Never call this from process(); the SDK parameter atomics feed the existing smoothing path.
class TeacherParameterAdapter
{
public:
    static constexpr std::size_t kMaxParameters = 80;

    enum class TargetKind : std::uint8_t { Numeric, Choice, Boolean };

    struct Target
    {
        int parameterIndex = -1;
        TargetKind kind = TargetKind::Numeric;
        float numericValue = 0.0f;
        const char* choiceLabel = nullptr;
        bool booleanValue = false;
    };

    explicit TeacherParameterAdapter(mpc::Plugin& plugin) noexcept : plugin_(plugin) {}

    std::size_t parameterCount() const noexcept
    {
        return static_cast<std::size_t>(plugin_.numParams());
    }

    bool describeLabParameters(LabParameterSpec* destination, std::size_t count) const noexcept
    {
        if (destination == nullptr || count != static_cast<std::size_t>(plugin_.numParams()) ||
            count == 0 || count > kMaxParameters)
            return false;

        std::array<LabParameterSpec, kMaxParameters> resolved{};
        for (std::size_t i = 0; i < count; ++i)
        {
            const mpc::Param& parameter = plugin_.param(static_cast<int>(i));
            LabParameterSpec spec;
            switch (parameter.kind)
            {
                case mpc::Param::Kind::Float:
                    spec = {LabParameterKind::Float, parameter.min, parameter.max, 0};
                    break;
                case mpc::Param::Kind::Int:
                    spec = {LabParameterKind::Integer, parameter.min, parameter.max, 0};
                    break;
                case mpc::Param::Kind::Choice:
                    if (parameter.choices.size() < 2 ||
                        parameter.choices.size() > 65535)
                        return false;
                    spec = {LabParameterKind::Choice, 0.0f,
                            static_cast<float>(parameter.choices.size() - 1),
                            static_cast<std::uint16_t>(parameter.choices.size())};
                    break;
                case mpc::Param::Kind::Bool:
                    spec = {LabParameterKind::Boolean, 0.0f, 1.0f, 0};
                    break;
                default:
                    return false;
            }
            if (!std::isfinite(spec.minimum) || !std::isfinite(spec.maximum) ||
                spec.minimum > spec.maximum)
                return false;
            resolved[i] = spec;
        }

        for (std::size_t i = 0; i < count; ++i)
            destination[i] = resolved[i];
        return true;
    }

    bool capture(float* destination, std::size_t count) const noexcept
    {
        if (destination == nullptr || count != static_cast<std::size_t>(plugin_.numParams()) ||
            count > kMaxParameters || count == 0)
            return false;
        for (std::size_t i = 0; i < count; ++i)
        {
            const float value = plugin_.get(static_cast<int>(i));
            if (!std::isfinite(value))
                return false;
            destination[i] = value;
        }
        return true;
    }

    bool restore(const float* snapshot, std::size_t count) noexcept
    {
        if (snapshot == nullptr || count != static_cast<std::size_t>(plugin_.numParams()) ||
            count > kMaxParameters || count == 0)
            return false;
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto& parameter = plugin_.param(static_cast<int>(i));
            const float value = snapshot[i];
            if (!std::isfinite(value) || value < parameter.min || value > parameter.max ||
                (parameter.kind == mpc::Param::Kind::Int && std::round(value) != value) ||
                (parameter.kind == mpc::Param::Kind::Bool && value != 0.0f && value != 1.0f) ||
                (parameter.kind == mpc::Param::Kind::Choice &&
                 (std::round(value) != value || value < 0.0f ||
                  value >= static_cast<float>(parameter.choices.size()))))
                return false;
        }
        for (std::size_t i = 0; i < count; ++i)
        {
            plugin_.set(static_cast<int>(i), snapshot[i]);
            plugin_.notifyHostParameterChanged(static_cast<int>(i));
        }
        return true;
    }

    bool resolveTargets(const Target* targets, std::size_t targetCount,
                        std::uint8_t* parameterIndices, float* values,
                        float* tolerances) const noexcept
    {
        if (targetCount > kMaxParameters ||
            (targetCount != 0 && (targets == nullptr || parameterIndices == nullptr ||
                                  values == nullptr || tolerances == nullptr)))
            return false;
        for (std::size_t i = 0; i < targetCount; ++i)
        {
            const Target& target = targets[i];
            const int index = target.parameterIndex;
            if (index < 0 || index >= plugin_.numParams())
                return false;
            for (std::size_t j = 0; j < i; ++j)
                if (parameterIndices[j] == static_cast<std::uint8_t>(index))
                    return false;
            const mpc::Param& parameter = plugin_.param(index);
            float resolved = 0.0f;
            float tolerance = 0.0f;
            switch (target.kind)
            {
                case TargetKind::Numeric:
                    if (parameter.kind != mpc::Param::Kind::Float &&
                        parameter.kind != mpc::Param::Kind::Int)
                        return false;
                    if (!std::isfinite(target.numericValue) ||
                        target.numericValue < parameter.min || target.numericValue > parameter.max ||
                        (parameter.kind == mpc::Param::Kind::Int &&
                         std::round(target.numericValue) != target.numericValue))
                        return false;
                    resolved = target.numericValue;
                    if (parameter.kind == mpc::Param::Kind::Float)
                        tolerance = std::max(0.01f, std::fabs(resolved) * 0.02f);
                    break;

                case TargetKind::Choice:
                    if (parameter.kind != mpc::Param::Kind::Choice || target.choiceLabel == nullptr ||
                        parameter.choices.empty())
                        return false;
                    {
                        int choiceIndex = -1;
                        for (std::size_t c = 0; c < parameter.choices.size(); ++c)
                            if (parameter.choices[c] == target.choiceLabel)
                            {
                                choiceIndex = static_cast<int>(c);
                                break;
                            }
                        if (choiceIndex < 0)
                            return false;
                        resolved = static_cast<float>(choiceIndex);
                    }
                    break;

                case TargetKind::Boolean:
                    if (parameter.kind != mpc::Param::Kind::Bool)
                        return false;
                    resolved = target.booleanValue ? 1.0f : 0.0f;
                    break;
            }
            parameterIndices[i] = static_cast<std::uint8_t>(index);
            values[i] = resolved;
            tolerances[i] = tolerance;
        }
        return true;
    }

    bool apply(const Target* targets, std::size_t targetCount) noexcept
    {
        if (targetCount > kMaxParameters || (targetCount != 0 && targets == nullptr))
            return false;

        std::array<float, kMaxParameters> resolved{};
        std::array<int, kMaxParameters> indices{};

        // Validate the entire batch before changing any host parameter.
        for (std::size_t i = 0; i < targetCount; ++i)
        {
            const Target& target = targets[i];
            const int index = target.parameterIndex;
            if (index < 0 || index >= plugin_.numParams())
                return false;
            for (std::size_t j = 0; j < i; ++j)
                if (indices[j] == index)
                    return false;
            indices[i] = index;

            const mpc::Param& parameter = plugin_.param(index);
            switch (target.kind)
            {
                case TargetKind::Numeric:
                    if (parameter.kind != mpc::Param::Kind::Float &&
                        parameter.kind != mpc::Param::Kind::Int)
                        return false;
                    if (!std::isfinite(target.numericValue) ||
                        target.numericValue < parameter.min || target.numericValue > parameter.max ||
                        (parameter.kind == mpc::Param::Kind::Int &&
                         std::round(target.numericValue) != target.numericValue))
                        return false;
                    resolved[i] = target.numericValue;
                    break;

                case TargetKind::Choice:
                    if (parameter.kind != mpc::Param::Kind::Choice || target.choiceLabel == nullptr ||
                        parameter.choices.empty())
                        return false;
                    {
                        int choiceIndex = -1;
                        for (std::size_t c = 0; c < parameter.choices.size(); ++c)
                            if (parameter.choices[c] == target.choiceLabel)
                            {
                                choiceIndex = static_cast<int>(c);
                                break;
                            }
                        if (choiceIndex < 0)
                            return false;
                        resolved[i] = static_cast<float>(choiceIndex);
                    }
                    break;

                case TargetKind::Boolean:
                    if (parameter.kind != mpc::Param::Kind::Bool)
                        return false;
                    resolved[i] = target.booleanValue ? 1.0f : 0.0f;
                    break;
            }
        }

        for (std::size_t i = 0; i < targetCount; ++i)
        {
            plugin_.set(indices[i], resolved[i]);
            plugin_.notifyHostParameterChanged(indices[i]);
        }
        return true;
    }

private:
    mpc::Plugin& plugin_;
};

} // namespace dubstep
