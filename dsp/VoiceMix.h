// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace dubstep {

// Constant-power voice-count compensation. The caller should smooth changes
// to this target so note-on/voice-steal events do not cause gain pumping.
struct VoiceMix
{
    static float polyphonyGain(int activeVoices)
    {
        const int voices = std::max(1, std::min(4, activeVoices));
        return 0.5f / std::sqrt(static_cast<float>(voices));
    }
};

} // namespace dubstep
