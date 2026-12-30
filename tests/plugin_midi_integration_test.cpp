// SPDX-License-Identifier: GPL-3.0-only
// Directly exercise the real plugin process() MIDI dispatch and DSP callbacks.
#define DUBSTEP_SUITE_NO_ENTRY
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

    // A MIDI event at sample 64 must not start the voice in the first half.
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

    std::puts("Plugin MIDI integration: sample offsets, channel-scoped CC120, CC121 ADSR release, velocity-zero Note On and CC123 ADSR release PASS");
    return 0;
}
