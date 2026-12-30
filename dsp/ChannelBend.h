// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>

namespace dubstep {

// Convert a MIDI pitch-bend value to a semitone offset. Keep this state per
// MIDI channel in the host adapter; the SDK allocator's bend is global.
struct ChannelBend
{
    static float semitoneOffset(int raw, float range)
    {
        const int value = std::max(-8192, std::min(8191, raw));
        const float normalised = static_cast<float>(value) / 8192.0f;
        return normalised * std::max(0.0f, range);
    }
};

} // namespace dubstep
