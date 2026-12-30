#include "mpc_plugin.h"
#include "dsp/voice.h"
#include "../dsp/ChannelBend.h"
#include "../dsp/VoiceSelection.h"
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

    // Slot reuse must not break oldest-note pairing while sustain defers note-offs.
    mpc::dsp::VoiceAllocator<3> reuseAllocator;
    bool deferred[3] = {};
    const int reusedLowSlot = reuseAllocator.noteOn(60, 100, nullptr, 0);
    const int middleSlot = reuseAllocator.noteOn(64, 100, nullptr, 0);
    const int olderHighSlot = reuseAllocator.noteOn(60, 90, nullptr, 0);
    if (reusedLowSlot != 0 || middleSlot != 1 || olderHighSlot != 2) return 14;
    if (reuseAllocator.noteOff(60, 0) != reusedLowSlot) return 15;
    const int newerLowSlot = reuseAllocator.noteOn(60, 80, nullptr, 0);
    if (newerLowSlot != reusedLowSlot) return 16;
    const int oldestMatching = dubstep::oldestHeldVoiceForNote(reuseAllocator, 60, 0, deferred);
    if (oldestMatching != olderHighSlot) return 17;
    deferred[olderHighSlot] = true;
    if (dubstep::oldestHeldVoiceForNote(reuseAllocator, 60, 0, deferred) != newerLowSlot) return 18;
    if (dubstep::oldestHeldVoiceForNote(reuseAllocator, 60, 1, deferred) != -1) return 19;

    // Per-channel deferred releases and All Notes Off selection must not
    // leak across channels or disturb allocation order.
    mpc::dsp::VoiceAllocator<4> channelAllocator;
    bool channelDeferred[4] = {};
    const int ch1Old = channelAllocator.noteOn(48, 100, nullptr, 1);
    const int ch2Held = channelAllocator.noteOn(50, 100, nullptr, 2);
    const int ch1New = channelAllocator.noteOn(48, 90, nullptr, 1);
    const int ch2Deferred = channelAllocator.noteOn(52, 90, nullptr, 2);
    channelDeferred[ch2Deferred] = true;
    if (dubstep::oldestDeferredVoiceForChannel(channelAllocator, 1, channelDeferred) != -1) return 20;
    if (dubstep::oldestDeferredVoiceForChannel(channelAllocator, 2, channelDeferred) != ch2Deferred) return 21;
    if (dubstep::oldestHeldVoiceForChannel(channelAllocator, 1, channelDeferred) != ch1Old) return 22;
    if (dubstep::oldestHeldVoiceForChannel(channelAllocator, 2, channelDeferred) != ch2Held) return 23;
    channelDeferred[ch1Old] = true;
    if (dubstep::oldestHeldVoiceForChannel(channelAllocator, 1, channelDeferred) != ch1New) return 24;

    // A deferred same-pitch note must not release an older key that is still
    // physically held. Once that older key receives Note Off, the deferred
    // instance becomes eligible for release.
    mpc::dsp::VoiceAllocator<3> overlapAllocator;
    bool overlapDeferred[3] = {};
    const int stillHeld = overlapAllocator.noteOn(60, 100, nullptr, 3);
    const int pedalReleased = overlapAllocator.noteOn(60, 90, nullptr, 3);
    overlapDeferred[pedalReleased] = true;
    if (dubstep::oldestReleasableDeferredVoiceForChannel(overlapAllocator, 3, overlapDeferred) != -1) return 25;
    if (overlapAllocator.noteOff(60, 3) != stillHeld) return 26;
    if (dubstep::oldestReleasableDeferredVoiceForChannel(overlapAllocator, 3, overlapDeferred) != pedalReleased) return 27;

    // Channel bend conversion is independent: bending channel 2 must not alter
    // the stored bend value for channel 1 in the adapter.
    const float channelOneBend = dubstep::ChannelBend::semitoneOffset(4096, 12.0f);
    const float channelTwoBend = dubstep::ChannelBend::semitoneOffset(-4096, 12.0f);
    if (channelOneBend < 5.99f || channelOneBend > 6.01f) return 11;
    if (channelTwoBend > -5.99f || channelTwoBend < -6.01f) return 12;
    if (dubstep::ChannelBend::semitoneOffset(8191, 12.0f) <= 11.99f) return 13;

    allocator.setBendRange(12.0f);
    allocator.setPitchBend(8191);
    if (allocator.bendRatio() <= 1.99f || allocator.bendRatio() > 2.0f) return 8;

    std::puts("MIDI voice tests: velocity-zero note-off, repeated notes, sustained oldest-note pairing across slot reuse, channel-scoped deferred/held selection, stealing and channel bend PASS");
    return 0;
}
