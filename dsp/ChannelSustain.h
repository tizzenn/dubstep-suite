// SPDX-License-Identifier: GPL-3.0-only
#pragma once

namespace dubstep {

// MIDI sustain is channel-local in the plugin adapter. The SDK allocator's
// built-in sustain switch is global, so keep this tiny state separate.
class ChannelSustain
{
public:
    static constexpr int kChannels = 16;

    void reset()
    {
        for (bool& down : down_) down = false;
    }

    bool isDown(int channel) const
    {
        return channel >= 0 && channel < kChannels && down_[channel];
    }

    // Returns true only on the pedal-down -> pedal-up edge. The caller uses
    // that edge to release notes whose Note Off arrived while held.
    bool update(int channel, int value)
    {
        if (channel < 0 || channel >= kChannels) return false;
        const bool wasDown = down_[channel];
        const bool nowDown = value >= 64;
        down_[channel] = nowDown;
        return wasDown && !nowDown;
    }

private:
    bool down_[kChannels] = {};
};

} // namespace dubstep
