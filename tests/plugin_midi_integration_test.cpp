// SPDX-License-Identifier: GPL-3.0-only
// Directly exercise the real plugin process() MIDI dispatch and DSP callbacks.
#include "../plugins/Dubstep Suite/src/DubstepSuite.cpp"

#include <cmath>
#include <cstdio>

namespace {

double rms(const float* samples, int count)
{
    double sum = 0.0;
    for (int i = 0; i < count; ++i)
        sum += static_cast<double>(samples[i]) * samples[i];
    return std::sqrt(sum / count);
}

double renderBlock(DubstepSuite& plugin, const mpc::MidiEvent* events,
                   int eventCount, int frames = 512)
{
    float left[512] = {};
    float right[512] = {};
    float* outputs[2] = {left, right};
    mpc::ProcessContext context;
    context.outputs = outputs;
    context.numOutputs = 2;
    context.numFrames = frames;
    context.midi = events;
    context.numMidiEvents = eventCount;
    context.sampleRate = 44100.0;
    plugin.process(context);
    return rms(left, frames);
}


double renderFrequency(DubstepSuite& plugin, const mpc::MidiEvent* event,
                       double sampleRate = 44100.0)
{
    float captured[4096] = {};
    for (int block = 0; block < 8; ++block)
    {
        float left[512] = {};
        float right[512] = {};
        float* outputs[2] = {left, right};
        mpc::ProcessContext context;
        context.outputs = outputs;
        context.numOutputs = 2;
        context.numFrames = 512;
        context.midi = block == 0 ? event : nullptr;
        context.numMidiEvents = block == 0 && event ? 1 : 0;
        context.sampleRate = sampleRate;
        plugin.process(context);
        for (int i = 0; i < 512; ++i)
            captured[block * 512 + i] = left[i];
    }

    double first = -1.0;
    double last = -1.0;
    int crossings = 0;
    for (int i = 1; i < 4096; ++i)
    {
        if (captured[i - 1] <= 0.0f && captured[i] > 0.0f)
        {
            const double a = captured[i - 1];
            const double b = captured[i];
            const double crossing = static_cast<double>(i - 1) - a / (b - a);
            if (crossings == 0) first = crossing;
            last = crossing;
            ++crossings;
        }
    }
    if (crossings < 2 || last <= first) return 0.0;
    return static_cast<double>(crossings - 1) * sampleRate / (last - first);
}

mpc::MidiEvent makePitchBend(int channel, int raw)
{
    const int value = std::max(-8192, std::min(8191, raw)) + 8192;
    mpc::MidiEvent event;
    event.size = 3;
    event.data[0] = static_cast<uint8_t>(0xE0 | (channel & 15));
    event.data[1] = static_cast<uint8_t>(value & 0x7F);
    event.data[2] = static_cast<uint8_t>((value >> 7) & 0x7F);
    return event;
}

void configure(DubstepSuite& plugin)
{
    plugin.set(kMaster, 0.0f);
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kOscAWave, 0.0f); // sine
    plugin.set(kAttack, 1.0f);
    plugin.set(kDecay, 1.0f);
    plugin.set(kSustain, 100.0f);
    plugin.set(kRelease, 1.0f);
    plugin.set(kFilterACutoff, 18000.0f);
    plugin.set(kFilterAResonance, 0.0f);
}

} // namespace

int main()
{
    DubstepSuite plugin;
    plugin.prepare(44100.0, 512);
    configure(plugin);
    plugin.reset();

    // Negative MIDI offsets are clamped to the start of the current block.
    plugin.reset();
    const mpc::MidiEvent negativeOffsetNote = mpc::MidiEvent::noteOn(0, 60, 110, -12);
    if (renderBlock(plugin, &negativeOffsetNote, 1, 128) < 1.0e-3) return 24;

    // An event beyond the block is deferred to the block boundary, not lost.
    plugin.reset();
    const mpc::MidiEvent beyondBlockNote = mpc::MidiEvent::noteOn(0, 60, 110, 140);
    if (renderBlock(plugin, &beyondBlockNote, 1, 128) > 1.0e-8) return 25;
    if (renderBlock(plugin, nullptr, 0, 128) < 1.0e-3) return 26;

    // A MIDI event at sample 64 must not start the voice in the first half.
    plugin.reset();
    const mpc::MidiEvent offsetNote = mpc::MidiEvent::noteOn(0, 60, 110, 64);
    float left[128] = {};
    float right[128] = {};
    float* outputs[2] = {left, right};
    mpc::ProcessContext context;
    context.outputs = outputs;
    context.numOutputs = 2;
    context.numFrames = 128;
    context.midi = &offsetNote;
    context.numMidiEvents = 1;
    context.sampleRate = 44100.0;
    plugin.process(context);
    if (rms(left, 64) > 1.0e-8 || rms(left + 64, 64) < 1.0e-3)
    {
        std::fprintf(stderr, "sample-offset MIDI dispatch failed: before=%g after=%g\\n",
                     rms(left, 64), rms(left + 64, 64));
        return 1;
    }

    // All Sound Off on one MIDI channel must not kill another channel's voice.
    plugin.reset();
    const mpc::MidiEvent twoNotes[] = {
        mpc::MidiEvent::noteOn(0, 48, 110),
        mpc::MidiEvent::noteOn(1, 48, 110)
    };
    if (renderBlock(plugin, twoNotes, 2) < 1.0e-3) return 2;
    const mpc::MidiEvent killChannel0 = mpc::MidiEvent::cc(0, 120, 0);
    if (renderBlock(plugin, &killChannel0, 1) < 1.0e-3) return 3;
    const mpc::MidiEvent killChannel1 = mpc::MidiEvent::cc(1, 120, 0);
    if (renderBlock(plugin, &killChannel1, 1) > 1.0e-8) return 4;

    // CC121 must lift this channel's sustain and invoke the real ADSR release.
    plugin.reset();
    const mpc::MidiEvent noteOn = mpc::MidiEvent::noteOn(2, 55, 110);
    renderBlock(plugin, &noteOn, 1);
    const mpc::MidiEvent pedalDown = mpc::MidiEvent::cc(2, 64, 127);
    renderBlock(plugin, &pedalDown, 1);
    const mpc::MidiEvent noteOff = mpc::MidiEvent::noteOff(2, 55);
    renderBlock(plugin, &noteOff, 1);
    const mpc::MidiEvent resetControllers = mpc::MidiEvent::cc(2, 121, 0);
    renderBlock(plugin, &resetControllers, 1); // allow the short release transient to finish
    if (renderBlock(plugin, nullptr, 0) > 1.0e-5) return 5;

    // Velocity-zero Note On is decoded as Note Off by the actual plugin path.
    plugin.reset();
    const mpc::MidiEvent zeroVelocityStart = mpc::MidiEvent::noteOn(3, 60, 110);
    renderBlock(plugin, &zeroVelocityStart, 1);
    mpc::MidiEvent zeroVelocityOff = mpc::MidiEvent::noteOn(3, 60, 0);
    if (!zeroVelocityOff.isNoteOff()) return 6;
    renderBlock(plugin, &zeroVelocityOff, 1);
    if (renderBlock(plugin, nullptr, 0) > 1.0e-5) return 7;

    // All Notes Off must release the channel through the ADSR, not hard-kill it.
    plugin.reset();
    const mpc::MidiEvent allNotesStart = mpc::MidiEvent::noteOn(4, 60, 110);
    renderBlock(plugin, &allNotesStart, 1);
    const mpc::MidiEvent allNotesOff = mpc::MidiEvent::cc(4, 123, 0);
    renderBlock(plugin, &allNotesOff, 1);
    if (renderBlock(plugin, nullptr, 0) > 1.0e-5) return 8;


    // Exercise pitch bend through the actual plugin MIDI decoder and audio path.
    // Maximum positive bend with the default 2-semitone range should raise pitch
    // by approximately 2^(2/12), and CC121 should return it to centre.
    plugin.reset();
    const mpc::MidiEvent bendNote = mpc::MidiEvent::noteOn(0, 60, 110);
    const double bendBaseHz = renderFrequency(plugin, &bendNote);
    const mpc::MidiEvent bendUp = makePitchBend(0, 8191);
    const double bendUpHz = renderFrequency(plugin, &bendUp);
    const double expectedBendRatio = std::pow(2.0, 2.0 / 12.0);
    if (bendBaseHz < 250.0 || bendUpHz / bendBaseHz < expectedBendRatio * 0.985 ||
        bendUpHz / bendBaseHz > expectedBendRatio * 1.015)
    {
        std::fprintf(stderr, "plugin pitch bend range failed: base=%g bent=%g ratio=%g\\n",
                     bendBaseHz, bendUpHz, bendUpHz / bendBaseHz);
        return 9;
    }
    const mpc::MidiEvent bendReset = mpc::MidiEvent::cc(0, 121, 0);
    const double recenteredHz = renderFrequency(plugin, &bendReset);
    if (std::abs(recenteredHz / bendBaseHz - 1.0) > 0.005)
    {
        std::fprintf(stderr, "plugin CC121 did not centre pitch bend: base=%g reset=%g\\n",
                     bendBaseHz, recenteredHz);
        return 10;
    }

    // A bend on channel 0 must not retune a voice sounding on channel 1.
    plugin.reset();
    const mpc::MidiEvent otherChannelNote = mpc::MidiEvent::noteOn(1, 60, 110);
    const double otherChannelBaseHz = renderFrequency(plugin, &otherChannelNote);
    const mpc::MidiEvent unrelatedBend = makePitchBend(0, 8191);
    const double otherChannelAfterBendHz = renderFrequency(plugin, &unrelatedBend);
    if (std::abs(otherChannelAfterBendHz / otherChannelBaseHz - 1.0) > 0.005)
    {
        std::fprintf(stderr, "pitch bend leaked across MIDI channels: before=%g after=%g\\n",
                     otherChannelBaseHz, otherChannelAfterBendHz);
        return 11;
    }


    // Overlapping same-pitch notes must remain paired by physical key order.
    plugin.reset();
    const mpc::MidiEvent duplicateNotes[] = {
        mpc::MidiEvent::noteOn(5, 60, 110),
        mpc::MidiEvent::noteOn(5, 60, 100)
    };
    if (renderBlock(plugin, duplicateNotes, 2) < 1.0e-3) return 12;
    const mpc::MidiEvent duplicatePedalDown = mpc::MidiEvent::cc(5, 64, 127);
    renderBlock(plugin, &duplicatePedalDown, 1);
    const mpc::MidiEvent firstDuplicateOff = mpc::MidiEvent::noteOff(5, 60);
    renderBlock(plugin, &firstDuplicateOff, 1);
    const mpc::MidiEvent duplicatePedalUp = mpc::MidiEvent::cc(5, 64, 0);
    renderBlock(plugin, &duplicatePedalUp, 1);
    if (renderBlock(plugin, nullptr, 0) < 1.0e-3)
    {
        std::fprintf(stderr, "sustain release killed a still-held duplicate note\\n");
        return 13;
    }
    const mpc::MidiEvent secondDuplicateOff = mpc::MidiEvent::noteOff(5, 60);
    renderBlock(plugin, &secondDuplicateOff, 1);
    if (renderBlock(plugin, nullptr, 0) > 1.0e-5) return 14;

    // CC123 under sustain defers all notes until pedal-up, then releases normally.
    plugin.reset();
    const mpc::MidiEvent sustainedStart = mpc::MidiEvent::noteOn(6, 60, 110);
    renderBlock(plugin, &sustainedStart, 1);
    const mpc::MidiEvent sustainedPedalDown = mpc::MidiEvent::cc(6, 64, 127);
    renderBlock(plugin, &sustainedPedalDown, 1);
    const mpc::MidiEvent sustainedAllNotesOff = mpc::MidiEvent::cc(6, 123, 0);
    renderBlock(plugin, &sustainedAllNotesOff, 1);
    if (renderBlock(plugin, nullptr, 0) < 1.0e-3)
    {
        std::fprintf(stderr, "CC123 ignored sustain or killed the voice prematurely\\n");
        return 15;
    }
    const mpc::MidiEvent sustainedPedalUp = mpc::MidiEvent::cc(6, 64, 0);
    renderBlock(plugin, &sustainedPedalUp, 1);
    if (renderBlock(plugin, nullptr, 0) > 1.0e-5) return 16;

    // Malformed contexts must not dereference absent output or MIDI buffers.
    plugin.reset();
    mpc::ProcessContext missingOutputs;
    missingOutputs.outputs = nullptr;
    missingOutputs.numOutputs = 2;
    missingOutputs.numFrames = 128;
    missingOutputs.sampleRate = 44100.0;
    plugin.process(missingOutputs);

    float guardedLeft[128] = {};
    float guardedRight[128] = {};
    float* guardedOutputs[2] = {guardedLeft, guardedRight};
    mpc::ProcessContext missingMidi;
    missingMidi.outputs = guardedOutputs;
    missingMidi.numOutputs = 2;
    missingMidi.numFrames = 128;
    missingMidi.midi = nullptr;
    missingMidi.numMidiEvents = 1;
    missingMidi.sampleRate = 44100.0;
    plugin.process(missingMidi);
    if (rms(guardedLeft, 128) > 1.0e-8 || rms(guardedRight, 128) > 1.0e-8)
        return 17;

    // A null secondary output is tolerated; the primary channel must still render.
    plugin.reset();
    float monoLeft[128] = {};
    float* monoOutputs[2] = {monoLeft, nullptr};
    const mpc::MidiEvent monoNote = mpc::MidiEvent::noteOn(7, 60, 110);
    mpc::ProcessContext monoContext;
    monoContext.outputs = monoOutputs;
    monoContext.numOutputs = 2;
    monoContext.numFrames = 128;
    monoContext.midi = &monoNote;
    monoContext.numMidiEvents = 1;
    monoContext.sampleRate = 44100.0;
    plugin.process(monoContext);
    if (rms(monoLeft, 128) < 1.0e-3) return 18;

    // A missing primary output must return safely without writing to channel 1.
    plugin.reset();
    float unusedRight[128] = {};
    float* invalidOutputs[2] = {nullptr, unusedRight};
    mpc::ProcessContext invalidOutputContext;
    invalidOutputContext.outputs = invalidOutputs;
    invalidOutputContext.numOutputs = 2;
    invalidOutputContext.numFrames = 128;
    invalidOutputContext.sampleRate = 44100.0;
    plugin.process(invalidOutputContext);
    if (rms(unusedRight, 128) > 1.0e-8) return 19;

    // Zero-frame MIDI-only callbacks still dispatch events for the next audio block.
    plugin.reset();
    mpc::ProcessContext midiOnlyContext;
    midiOnlyContext.outputs = nullptr;
    midiOnlyContext.numOutputs = 0;
    midiOnlyContext.numFrames = 0;
    midiOnlyContext.midi = &monoNote;
    midiOnlyContext.numMidiEvents = 1;
    midiOnlyContext.sampleRate = 44100.0;
    plugin.process(midiOnlyContext);
    if (renderBlock(plugin, nullptr, 0) < 1.0e-3) return 20;

    // Negative frame counts are malformed and must not dispatch MIDI or write output.
    plugin.reset();
    float negativeFrameLeft[1] = {0.25f};
    float* negativeFrameOutputs[2] = {negativeFrameLeft, nullptr};
    mpc::ProcessContext negativeFrameContext;
    negativeFrameContext.outputs = negativeFrameOutputs;
    negativeFrameContext.numOutputs = 2;
    negativeFrameContext.numFrames = -1;
    negativeFrameContext.midi = &monoNote;
    negativeFrameContext.numMidiEvents = 1;
    negativeFrameContext.sampleRate = 44100.0;
    plugin.process(negativeFrameContext);
    if (negativeFrameLeft[0] != 0.25f) return 21;
    if (renderBlock(plugin, nullptr, 0) > 1.0e-8) return 22;

    // A negative MIDI event count is treated as an empty event list.
    plugin.reset();
    float negativeEventLeft[128] = {};
    float* negativeEventOutputs[2] = {negativeEventLeft, nullptr};
    mpc::ProcessContext negativeEventContext;
    negativeEventContext.outputs = negativeEventOutputs;
    negativeEventContext.numOutputs = 2;
    negativeEventContext.numFrames = 128;
    negativeEventContext.midi = &monoNote;
    negativeEventContext.numMidiEvents = -1;
    negativeEventContext.sampleRate = 44100.0;
    plugin.process(negativeEventContext);
    if (rms(negativeEventLeft, 128) > 1.0e-8) return 23;

    std::puts("Plugin MIDI integration: sample offsets, channel-scoped CC120, CC121 ADSR/pitch reset, velocity-zero Note On, CC123 ADSR release and channel-isolated pitch bend, duplicate-note sustain pairing and CC123-under-sustain PASS");
    return 0;
}
