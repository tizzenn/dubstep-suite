// Dubstep Suite - an MPC instrument plugin by Dubstep Suite
// SPDX-License-Identifier: GPL-3.0-only
//
// First host-integration prototype for Akai MPC Live II.
// Uses the project's band-limited wavetable oscillator plus the pinned
// MPC Plugin Builder SDK's ADSR, state-variable filter, voice allocator
// and parameter smoother.
// This is deliberately a smoke-test instrument, not the finished Bass Engine.
// No MPE API, MPE parameters, MPE badge or MPE processing are enabled.

#include "mpc_plugin.h"
#include "dsp/oscillator.h"
#include "dsp/adsr.h"
#include "dsp/svf.h"
#include "dsp/smoother.h"
#include "dsp/voice.h"
#include "dsp/math.h"
#include "../../../dsp/WavetableOsc.h"

namespace {

enum ParamIndex
{
    kMaster = 0,       // Keep first: MPC briefly nudges parameter 0 during prepare.
    kWaveform,
    kAttack,
    kDecay,
    kSustain,
    kRelease,
    kCutoff,
    kResonance,
    kFilterMode,
    kBendRange,
    kNumParams
};

constexpr int kNumVoices = 4;

struct Voice
{
    dubstep::WavetableOsc osc;
    mpc::dsp::ADSR amp;
    mpc::dsp::SVF filter;
    float velocity = 0.0f;
};

} // namespace

class DubstepSuite : public mpc::Plugin
{
public:
    DubstepSuite() : mpc::Plugin(makeInfo())
    {
        // Parameter order and IDs are saved into MPC projects. Do not reorder
        // or rename them after the first public release.
        addParam(mpc::floatParam("master", "Master", -36.0f, 6.0f, -6.0f, "dB", 1));
        addParam(mpc::choiceParam("wave", "Waveform", {"Sine", "Triangle", "Saw", "Square"}, 2));
        addParam(mpc::logParam("attack", "Attack", 1.0f, 5000.0f, 5.0f, "ms", 0));
        addParam(mpc::logParam("decay", "Decay", 1.0f, 5000.0f, 200.0f, "ms", 0));
        addParam(mpc::floatParam("sustain", "Sustain", 0.0f, 100.0f, 70.0f, "%", 0));
        addParam(mpc::logParam("release", "Release", 1.0f, 5000.0f, 300.0f, "ms", 0));
        addParam(mpc::logParam("cutoff", "Cutoff", 40.0f, 18000.0f, 4000.0f, "Hz", 0));
        addParam(mpc::floatParam("resonance", "Resonance", 0.0f, 100.0f, 20.0f, "%", 0));
        addParam(mpc::choiceParam("filter_mode", "Filter Mode", {"LP", "BP", "HP", "Notch"}, 0));
        addParam(mpc::intParam("bend_range", "Bend Range", 0, 12, 2, "st"));

        if (numParams() != kNumParams)
            mpc::log("Dubstep Suite: parameter count mismatch (%d vs %d)", numParams(), kNumParams);

        // Factory programs are used for this prototype. Do not also add the
        // SDK's external presets/presets.json until one source is selected.
        addProgram("Init", {-6, 2, 5, 200, 70, 300, 4000, 20, 0, 2});
        addProgram("Soft", {-8, 0, 10, 500, 80, 600, 1800, 15, 0, 2});
        addProgram("Bite", {-8, 3, 1, 120, 0, 150, 6500, 35, 1, 2});
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sampleRate_ = sampleRate;
        // Build shared tables during prepare(), never from the audio callback.
        wavetableBank_.build();
        for (Voice& v : voices_)
        {
            v.osc.attach(&wavetableBank_, static_cast<float>(sampleRate_));
            v.osc.snapTablePosition(waveToTable(getInt(kWaveform)));
            v.amp.setSampleRate(sampleRate_);
            v.filter.setSampleRate(sampleRate_);
        }
        master_.setTime(10.0f, sampleRate_);
        reset();
    }

    void reset() override
    {
        for (Voice& v : voices_)
        {
            v.amp.reset();
            v.filter.reset();
            v.osc.resetPhase();
            v.osc.snapTablePosition(waveToTable(getInt(kWaveform)));
            v.velocity = 0.0f;
        }
        allocator_.reset();
        cachedBendRange_ = get(kBendRange);
        allocator_.setBendRange(cachedBendRange_);
        cachedWave_ = -1;
        cachedAttack_ = cachedDecay_ = cachedSustain_ = cachedRelease_ = -1.0f;
        cachedCutoff_ = cachedResonance_ = -1.0f;
        master_.snap(mpc::dsp::dbToGain(get(kMaster)));
    }

    void process(mpc::ProcessContext& ctx) override
    {
        // Snapshot all host parameters once per block. Coefficients are set
        // outside the per-sample loop; the audio callback never allocates.
        const int wave = getInt(kWaveform);
        const float attack = get(kAttack);
        const float decay = get(kDecay);
        const float sustain = get(kSustain) * 0.01f;
        const float release = get(kRelease);
        const float cutoff = get(kCutoff);
        const float resonance = get(kResonance) * 0.01f;
        const int filterMode = getInt(kFilterMode);
        const float bendRange = get(kBendRange);

        // Recompute expensive coefficients only when their parameters change.
        // This keeps tan()/exp() out of the steady-state audio callback blocks.
        if (bendRange != cachedBendRange_)
        {
            allocator_.setBendRange(bendRange);
            cachedBendRange_ = bendRange;
            // Bend range is automatable: update already-held voices as well.
            for (int i = 0; i < kNumVoices; ++i)
                if (allocator_.isActive(i))
                    voices_[i].osc.setFrequency(
                        allocator_.noteToHz(static_cast<float>(allocator_.slot(i).note)));
        }

        if (wave != cachedWave_)
        {
            for (Voice& v : voices_)
                v.osc.setTablePosition(waveToTable(wave));
            cachedWave_ = wave;
        }

        if (attack != cachedAttack_ || decay != cachedDecay_ ||
            sustain != cachedSustain_ || release != cachedRelease_)
        {
            for (Voice& v : voices_)
                v.amp.set(attack, decay, sustain, release);
            cachedAttack_ = attack;
            cachedDecay_ = decay;
            cachedSustain_ = sustain;
            cachedRelease_ = release;
        }

        if (cutoff != cachedCutoff_ || resonance != cachedResonance_)
        {
            for (Voice& v : voices_)
                v.filter.set(cutoff, resonance);
            cachedCutoff_ = cutoff;
            cachedResonance_ = resonance;
        }
        master_.setTarget(mpc::dsp::dbToGain(get(kMaster)));

        // Split rendering at MIDI event offsets for sample-accurate note and
        // expression changes. Events are supplied sorted by the MPC host.
        int pos = 0;
        for (int e = 0; e < ctx.numMidiEvents; ++e)
        {
            const mpc::MidiEvent& event = ctx.midi[e];
            const int offset = mpc::clamp(event.sampleOffset, pos, ctx.numFrames);
            if (offset > pos)
                render(ctx, pos, offset, filterMode);
            handleMidi(event);
            pos = offset;
        }
        if (pos < ctx.numFrames)
            render(ctx, pos, ctx.numFrames, filterMode);
    }

private:
    static float waveToTable(int choice)
    {
        // Host choice order is Sine, Triangle, Saw, Square; wavetable bank
        // order is Sine, Saw, Square, Triangle.
        switch (choice)
        {
            case 0: return static_cast<float>(dubstep::WavetableBank::Sine);
            case 1: return static_cast<float>(dubstep::WavetableBank::Triangle);
            case 2: return static_cast<float>(dubstep::WavetableBank::Saw);
            case 3: return static_cast<float>(dubstep::WavetableBank::Square);
            default: return static_cast<float>(dubstep::WavetableBank::Saw);
        }
    }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "Dubstep Suite";
        info.vendor = "Dubstep Suite"; // Must match plugin.json manufacturer.
        info.uniqueId = MPC_FOURCC('D', 'b', 'S', 't'); // Must match plugin.json uid.
        info.version = 1000;
        info.isInstrument = true;
        info.numInputs = 0;
        info.numOutputs = 2;
        info.tailSamples = 0;
        return info;
    }

    void render(mpc::ProcessContext& ctx, int start, int end, int filterMode)
    {
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        for (int i = start; i < end; ++i)
        {
            float sum = 0.0f;
            for (int v = 0; v < kNumVoices; ++v)
            {
                if (!allocator_.isActive(v))
                    continue;

                Voice& voice = voices_[v];
                const float sample = voice.filter.process(voice.osc.process(), filterMode);
                sum += sample * voice.amp.process() * voice.velocity;

                if (!voice.amp.isActive())
                    allocator_.voiceFinished(v);
            }

            // Conservative headroom for four simultaneous voices.
            const float output = sum * 0.35f * master_.process();
            outL[i] = output;
            if (outR)
                outR[i] = output;
        }
    }

    void handleMidi(const mpc::MidiEvent& event)
    {
        if (event.isNoteOn())
        {
            const int index = allocator_.noteOn(event.note(), event.velocity());
            Voice& voice = voices_[index];
            voice.osc.resetPhase();
            voice.osc.setFrequency(allocator_.noteToHz(static_cast<float>(event.note())));
            voice.amp.noteOn();
            voice.velocity = static_cast<float>(event.velocity()) / 127.0f;
        }
        else if (event.isNoteOff())
        {
            const int index = allocator_.noteOff(event.note());
            if (index >= 0)
                voices_[index].amp.noteOff();
        }
        else if (event.isAllNotesOff())
        {
            allocator_.allNotesOff([this](int index) { voices_[index].amp.noteOff(); });
        }
        else if (event.isController() && event.controller() == 64)
        {
            allocator_.setSustain(event.controllerValue() >= 64,
                [this](int index) { voices_[index].amp.noteOff(); });
        }
        else if (event.isPitchBend())
        {
            allocator_.setPitchBend(event.pitchBend());
            for (int i = 0; i < kNumVoices; ++i)
                if (allocator_.isActive(i))
                    voices_[i].osc.setFrequency(
                        allocator_.noteToHz(static_cast<float>(allocator_.slot(i).note)));
        }
        // Mod-wheel routing will be added with the first modulation engine.
    }

    double sampleRate_ = 44100.0;
    dubstep::WavetableBank wavetableBank_;
    int cachedWave_ = -1;
    float cachedAttack_ = -1.0f, cachedDecay_ = -1.0f;
    float cachedSustain_ = -1.0f, cachedRelease_ = -1.0f;
    float cachedCutoff_ = -1.0f, cachedResonance_ = -1.0f;
    float cachedBendRange_ = -1.0f;
    Voice voices_[kNumVoices];
    mpc::dsp::VoiceAllocator<kNumVoices> allocator_;
    mpc::dsp::Smoother master_;
};

MPC_PLUGIN_ENTRY(DubstepSuite)
