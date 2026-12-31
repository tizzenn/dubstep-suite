// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace dubstep {

// Compact two-formant vowel targets. Frequencies are approximate musical
// formant centres for a synthetic voice character, not a physical vocal model.
class FormantSweep
{
public:
    static constexpr int kVowelCount = 5;

    // Vowel order is A, E, I, O, U. Morph travels cyclically to the next vowel.
    static void frequencies(int vowel, float morph, float& firstHz, float& secondHz)
    {
        static constexpr float first[kVowelCount] = {
            800.0f, 400.0f, 300.0f, 500.0f, 350.0f
        };
        static constexpr float second[kVowelCount] = {
            1150.0f, 1700.0f, 2200.0f, 900.0f, 800.0f
        };
        const int index = std::max(0, std::min(kVowelCount - 1, vowel));
        const int next = (index + 1) % kVowelCount;
        const float amount = clamp01(morph);
        firstHz = interpolateLog(first[index], first[next], amount);
        secondHz = interpolateLog(second[index], second[next], amount);
    }

    static float clamp01(float value)
    {
        if (!std::isfinite(value)) return 0.0f;
        return std::max(0.0f, std::min(1.0f, value));
    }

private:
    static float interpolateLog(float from, float to, float amount)
    {
        return from * std::pow(to / from, amount);
    }
};

} // namespace dubstep
