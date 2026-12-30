#include "mpc_plugin.h"
#include "dsp/voice.h"
#include "../dsp/MidiVoiceLifecycle.h"
#include <cstdio>

int main()
{
    using Allocator = mpc::dsp::VoiceAllocator<4>;
    Allocator allocator;
    dubstep::MidiVoiceLifecycle<Allocator, 4> midi;
    int released[4] = {};
    int releaseCount = 0;
    int killed[4] = {};
    int killCount = 0;
    const auto release = [&](int voice) { released[releaseCount++] = voice; };
    const auto kill = [&](int voice) { killed[killCount++] = voice; };

    // Sustain is channel-local: channel 1 defers, channel 2 releases immediately.
    const int ch1 = midi.noteOn(allocator, 60, 100, 1);
    const int ch2 = midi.noteOn(allocator, 60, 100, 2);
    midi.controller(allocator, 1, 64, 127, release, kill);
    if (!midi.sustainDown(1) || midi.sustainDown(2)) return 1;
    midi.noteOff(allocator, 60, 1, release);
    if (!midi.deferred(ch1) || !allocator.slot(ch1).held || releaseCount != 0) return 2;
    midi.noteOff(allocator, 60, 2, release);
    if (releaseCount != 1 || released[0] != ch2 || allocator.slot(ch2).held) return 3;
    midi.controller(allocator, 1, 64, 0, release, kill);
    if (releaseCount != 2 || released[1] != ch1 || allocator.slot(ch1).held) return 4;

    // CC123 acts like key-up for every held note and honours that channel's pedal.
    midi.reset();
    allocator.reset();
    releaseCount = 0;
    const int all1 = midi.noteOn(allocator, 48, 100, 1);
    const int all2 = midi.noteOn(allocator, 52, 100, 1);
    const int other = midi.noteOn(allocator, 55, 100, 2);
    midi.controller(allocator, 1, 64, 127, release, kill);
    midi.controller(allocator, 1, 123, 0, release, kill);
    if (!midi.deferred(all1) || !midi.deferred(all2) || !allocator.slot(all1).held ||
        !allocator.slot(all2).held || !allocator.slot(other).held || releaseCount != 0) return 5;
    midi.controller(allocator, 1, 64, 0, release, kill);
    if (releaseCount != 2 || allocator.slot(all1).held || allocator.slot(all2).held ||
        !allocator.slot(other).held) return 6;

    // CC123 must also mark still-held duplicates when an older same-pitch
    // instance was already deferred by an individual Note Off.
    midi.reset();
    allocator.reset();
    releaseCount = 0;
    const int duplicateOld = midi.noteOn(allocator, 60, 100, 12);
    const int duplicateNew = midi.noteOn(allocator, 60, 90, 12);
    midi.controller(allocator, 12, 64, 127, release, kill);
    midi.noteOff(allocator, 60, 12, release);
    if (!midi.deferred(duplicateOld) || midi.deferred(duplicateNew)) return 19;
    midi.controller(allocator, 12, 123, 0, release, kill);
    if (!midi.deferred(duplicateOld) || !midi.deferred(duplicateNew) ||
        releaseCount != 0) return 20;
    midi.controller(allocator, 12, 64, 0, release, kill);
    if (releaseCount != 2 || allocator.slot(duplicateOld).held ||
        allocator.slot(duplicateNew).held) return 21;

    // CC123 without sustain releases only the addressed channel.
    midi.reset();
    allocator.reset();
    releaseCount = 0;
    const int notesA = midi.noteOn(allocator, 60, 100, 3);
    const int notesB = midi.noteOn(allocator, 62, 100, 3);
    const int notesOther = midi.noteOn(allocator, 64, 100, 4);
    midi.controller(allocator, 3, 123, 0, release, kill);
    if (releaseCount != 2 || allocator.slot(notesA).held || allocator.slot(notesB).held ||
        !allocator.slot(notesOther).held) return 7;

    // CC120 kills only sounding voices on its channel and does not issue releases.
    midi.reset();
    allocator.reset();
    releaseCount = killCount = 0;
    const int soundA = midi.noteOn(allocator, 36, 100, 5);
    const int soundB = midi.noteOn(allocator, 40, 100, 5);
    const int soundOther = midi.noteOn(allocator, 43, 100, 6);
    midi.controller(allocator, 5, 120, 0, release, kill);
    if (killCount != 2 || releaseCount != 0 || allocator.numActive() != 1 ||
        allocator.isActive(soundA) || allocator.isActive(soundB) ||
        !allocator.isActive(soundOther) || killed[0] == killed[1]) return 8;

    // CC120 cuts deferred notes immediately but leaves the pedal state
    // intact; lifting the pedal afterwards must not release a killed voice.
    midi.reset();
    allocator.reset();
    releaseCount = killCount = 0;
    const int killedDeferred = midi.noteOn(allocator, 41, 100, 8);
    const int unaffected = midi.noteOn(allocator, 45, 100, 9);
    midi.controller(allocator, 8, 64, 127, release, kill);
    midi.noteOff(allocator, 41, 8, release);
    if (!midi.deferred(killedDeferred) || !allocator.slot(killedDeferred).held) return 12;
    midi.controller(allocator, 8, 120, 0, release, kill);
    if (allocator.isActive(killedDeferred) || midi.deferred(killedDeferred) ||
        !midi.sustainDown(8) || !allocator.isActive(unaffected) || killCount != 1) return 13;
    midi.controller(allocator, 8, 64, 0, release, kill);
    if (releaseCount != 0 || !allocator.isActive(unaffected)) return 14;

    // A same-pitch deferred note cannot steal the Note Off belonging to an
    // older physical key; after that key-up, the deferred one becomes releasable.
    midi.reset();
    allocator.reset();
    releaseCount = 0;
    const int older = midi.noteOn(allocator, 60, 100, 7);
    const int newer = midi.noteOn(allocator, 60, 90, 7);
    midi.controller(allocator, 7, 64, 127, release, kill);
    midi.noteOff(allocator, 60, 7, release);
    if (!midi.deferred(older) || midi.deferred(newer) || releaseCount != 0) return 9;
    midi.noteOff(allocator, 60, 7, release);
    if (releaseCount != 0 || !midi.deferred(newer)) return 10;
    midi.controller(allocator, 7, 64, 0, release, kill);
    if (releaseCount != 2 || allocator.slot(older).held || allocator.slot(newer).held) return 11;

    // CC121 resets sustain on its channel only and releases its deferred notes.
    midi.reset();
    allocator.reset();
    releaseCount = killCount = 0;
    const int resetA = midi.noteOn(allocator, 50, 100, 10);
    const int resetB = midi.noteOn(allocator, 53, 100, 11);
    midi.controller(allocator, 10, 64, 127, release, kill);
    midi.controller(allocator, 11, 64, 127, release, kill);
    midi.noteOff(allocator, 50, 10, release);
    midi.noteOff(allocator, 53, 11, release);
    midi.controller(allocator, 10, 121, 0, release, kill);
    if (releaseCount != 1 || released[0] != resetA || midi.sustainDown(10) ||
        !midi.sustainDown(11) || allocator.slot(resetA).held ||
        !allocator.slot(resetB).held || !midi.deferred(resetB)) return 17;
    midi.controller(allocator, 11, 121, 0, release, kill);
    if (releaseCount != 2 || released[1] != resetB || midi.sustainDown(11) ||
        allocator.slot(resetB).held) return 18;

    // Reset must clear both channel pedal state and any deferred key-up.
    midi.reset();
    allocator.reset();
    const int resetVoice = midi.noteOn(allocator, 67, 100, 9);
    midi.controller(allocator, 9, 64, 127, release, kill);
    midi.noteOff(allocator, 67, 9, release);
    if (!midi.deferred(resetVoice) || !midi.sustainDown(9)) return 15;
    midi.reset();
    if (midi.deferred(resetVoice) || midi.sustainDown(9)) return 16;

    std::puts("MIDI lifecycle tests: channel sustain isolation, CC64/CC121 release, CC120 with sustain, CC123 with/without sustain, channel-scoped sound-off, overlapping same-pitch notes and reset PASS");
    return 0;
}
