#include "mpc_plugin.h"
#include "dsp/voice.h"
#include <cstdio>

int main()
{
    const mpc::MidiEvent zeroVelocity = mpc::MidiEvent::noteOn(0, 60, 0);
    if (zeroVelocity.isNoteOn() || !zeroVelocity.isNoteOff()) return 1;

    mpc::dsp::VoiceAllocator<2> allocator;
    const int first = allocator.noteOn(60, 100);
    const int second = allocator.noteOn(60, 90);
    if (first == second || allocator.numActive() != 2) return 2;

    // Repeated same-pitch note-offs pair with the oldest still-held instance.
    if (allocator.noteOff(60) != first) return 3;
    if (allocator.noteOff(60) != second) return 4;

    allocator.reset();
    const int sustained = allocator.noteOn(64, 110);
    allocator.setSustain(true, [](int) {});
    if (allocator.noteOff(64) != -1 || !allocator.slot(sustained).sustained) return 5;
    int released = -1;
    allocator.setSustain(false, [&](int voice) { released = voice; });
    if (released != sustained || allocator.slot(sustained).sustained) return 6;

    // Released voices are stolen before held voices; when all are held, the
    // oldest allocation is selected and reported to the DSP adapter.
    allocator.reset();
    const int oldHeld = allocator.noteOn(48, 100);
    allocator.noteOn(55, 100);
    bool stolen = false;
    const int replacement = allocator.noteOn(60, 100, &stolen);
    if (!stolen || replacement != oldHeld || allocator.slot(replacement).note != 60) return 7;

    // Identical pitches on separate MIDI channels must release the matching channel.
    allocator.reset();
    const int channelOne = allocator.noteOn(60, 100, nullptr, 1);
    const int channelTwo = allocator.noteOn(60, 100, nullptr, 2);
    if (allocator.noteOff(60, 2) != channelTwo) return 9;
    if (allocator.noteOff(60, 1) != channelOne) return 10;

    allocator.setBendRange(12.0f);
    allocator.setPitchBend(8191);
    if (allocator.bendRatio() <= 1.99f || allocator.bendRatio() > 2.0f) return 8;

    std::puts("MIDI voice tests: velocity-zero note-off, repeated notes, sustain, stealing and bend PASS");
    return 0;
}
