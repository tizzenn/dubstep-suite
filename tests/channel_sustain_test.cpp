#include "../dsp/ChannelSustain.h"
#include <cstdio>

int main()
{
    dubstep::ChannelSustain sustain;
    if (sustain.isDown(0) || sustain.isDown(15)) return 1;

    // MIDI threshold and edge detection.
    if (sustain.update(0, 63)) return 2;
    if (sustain.isDown(0)) return 3;
    if (sustain.update(0, 64)) return 4;
    if (!sustain.isDown(0)) return 5;
    if (sustain.update(0, 127)) return 6; // Repeated down is not a new edge.
    if (!sustain.update(0, 0)) return 7;
    if (sustain.isDown(0)) return 8;
    if (sustain.update(0, 0)) return 9; // Repeated up is not a new edge.

    // Pedal state on one channel must not affect any other channel.
    sustain.update(2, 127);
    sustain.update(9, 127);
    if (!sustain.isDown(2) || !sustain.isDown(9) || sustain.isDown(3)) return 10;
    if (!sustain.update(2, 0)) return 11;
    if (sustain.isDown(2) || !sustain.isDown(9)) return 12;

    // Invalid channels are ignored safely.
    if (sustain.update(-1, 127) || sustain.update(16, 0)) return 13;
    if (sustain.isDown(-1) || sustain.isDown(16)) return 14;

    sustain.reset();
    for (int channel = 0; channel < dubstep::ChannelSustain::kChannels; ++channel)
        if (sustain.isDown(channel)) return 15;

    std::puts("MIDI channel sustain tests: threshold, edge detection, channel isolation, invalid channels and reset PASS");
    return 0;
}
