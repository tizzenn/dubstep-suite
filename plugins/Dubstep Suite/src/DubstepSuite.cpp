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
#include "../../../dsp/LFO.h"
#include "../../../dsp/PhaseMod.h"
#include "../../../dsp/VoiceMix.h"
#include "../../../dsp/HarmonicLab.h"
#include "../../../dsp/ChannelBend.h"
#include "../../../dsp/MidiVoiceLifecycle.h"
#include "../../../dsp/MacroMapping.h"
#include "../../../dsp/SpaceSide.h"
#include "../../../dsp/Wah.h"
#include "../../../dsp/Formant.h"
#include "../../../dsp/Phaser.h"
#include "../../../dsp/Flanger.h"
#include "../../../dsp/Bitcrush.h"
#include "../../../dsp/RingMod.h"
#include "../../../dsp/BeatRepeat.h"
#include "../../../dsp/TeacherController.h"

namespace {

enum ParamIndex
{
    kMaster = 0,       // Keep first: MPC briefly nudges parameter 0 during prepare.
    kOscAWave,
    kOscAOct,
    kOscALevel,
    kOscBWave,
    kOscBOct,
    kOscBLevel,
    kSubWave,
    kSubOct,
    kSubLevel,
    kLfoRate,
    kLfoDepth,
    kLfoShape,
    kLfoTarget,
    kLfoSync,
    kLfoDivision,
    kLfo2Rate,
    kLfo2Depth,
    kLfo2Shape,
    kLfo2Target,
    kLfo2Sync,
    kLfo2Division,
    kFmAmount,
    kFmRatio,
    kAttack,
    kDecay,
    kSustain,
    kRelease,
    kFilterAMode,
    kFilterACutoff,
    kFilterAResonance,
    kFilterBMode,
    kFilterBCutoff,
    kFilterBResonance,
    kBendRange,
    kDrive,
    kDriveCharacter,
    kMacroWeight,
    kMacroBite,
    kMacroMotion,
    kMacroGrowl,
    kMacroSpace,
    kMacroGrit,
    kMacroSub,
    kMacroShape,
    kWahMode,
    kWahPedal,
    kWahSensitivity,
    kWahRelease,
    kFormantMode,
    kFormantVowel,
    kFormantMorph,
    kFormantMix,
    kPhaserMode,
    kPhaserDepth,
    kPhaserFeedback,
    kPhaserMix,
    kFlangerMode,
    kFlangerDepth,
    kFlangerFeedback,
    kFlangerMix,
    kBitcrushMode,
    kBitcrushBits,
    kBitcrushRate,
    kBitcrushMix,
    kRingModMode,
    kRingModFrequency,
    kRingModBias,
    kRingModMix,
    kStutterMode,
    kStutterDivision,
    kStutterMix,
    kNumParams
};

constexpr int kNumVoices = 4;

struct Voice
{
    dubstep::WavetableOsc oscA;
    dubstep::WavetableOsc oscB;
    dubstep::WavetableOsc subOsc;
    dubstep::WavetableOsc fmOsc;
    float fmIndexMaxRad = 0.0f;
    mpc::dsp::ADSR amp;
    mpc::dsp::SVF filterA;
    mpc::dsp::SVF filterB;
    mpc::dsp::SVF wahFilter;
    dubstep::WahEnvelopeFollower wahEnvelope;
    mpc::dsp::SVF formantLow;
    mpc::dsp::SVF formantHigh;
    dubstep::PhaserVoice phaser;
    dubstep::FlangerVoice flanger;
    dubstep::BitcrushVoice bitcrush;
    dubstep::RingModVoice ringMod;
    float velocity = 0.0f;
    dubstep::HarmonicLab harmonics;
};

} // namespace

class DubstepSuite : public mpc::Plugin
{
public:
    DubstepSuite() : mpc::Plugin(makeInfo()), teacherParameters_(*this), teacherController_(teacherParameters_)
    {
        // Parameter order and IDs are saved into MPC projects. Do not reorder
        // or rename them after the first public release.
        addParam(mpc::floatParam("master", "Master", -36.0f, 6.0f, -6.0f, "dB", 1));
        addParam(mpc::choiceParam("osc_a_wave", "A Wave", {"Sine", "Triangle", "Saw", "Square"}, 2));
        addParam(mpc::intParam("osc_a_oct", "A Oct", -2, 2, 0, "st"));
        addParam(mpc::floatParam("osc_a_level", "A Level", 0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::choiceParam("osc_b_wave", "B Wave", {"Sine", "Triangle", "Saw", "Square"}, 1));
        addParam(mpc::intParam("osc_b_oct", "B Oct", -2, 2, 0, "st"));
        addParam(mpc::floatParam("osc_b_level", "B Level", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::choiceParam("sub_wave", "Sub Wave", {"Sine", "Triangle"}, 0));
        addParam(mpc::intParam("sub_oct", "Sub Oct", -2, 0, -1, "st"));
        addParam(mpc::floatParam("sub_level", "Sub Level", 0.0f, 100.0f, 35.0f, "%", 0));
        addParam(mpc::logParam("lfo_rate", "LFO Rate", 0.05f, 20.0f, 1.0f, "Hz", 2));
        addParam(mpc::floatParam("lfo_depth", "LFO Depth", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::choiceParam("lfo_shape", "LFO Shape", {"Sine", "Triangle", "Saw", "Square"}, 0));
        addParam(mpc::choiceParam("lfo_target", "LFO Target", {"Off", "Filter A", "Filter B", "A Morph", "B Morph"}, 0));
        addParam(mpc::boolParam("lfo_sync", "LFO Sync", false));
        addParam(mpc::choiceParam("lfo_division", "LFO Division", {"1/1", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T", "1/4D", "1/8D"}, 2));
        addParam(mpc::logParam("lfo2_rate", "LFO 2 Rate", 0.05f, 20.0f, 1.0f, "Hz", 2));
        addParam(mpc::floatParam("lfo2_depth", "LFO 2 Depth", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::choiceParam("lfo2_shape", "LFO 2 Shape", {"Sine", "Triangle", "Saw", "Square"}, 0));
        addParam(mpc::choiceParam("lfo2_target", "LFO 2 Target", {"Off", "Pitch", "Filter B", "B Morph"}, 0));
        addParam(mpc::boolParam("lfo2_sync", "LFO 2 Sync", false));
        addParam(mpc::choiceParam("lfo2_division", "LFO2 Div", {"1/1", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T", "1/4D", "1/8D"}, 2));
        addParam(mpc::floatParam("fm_amount", "FM Amount", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::logParam("fm_ratio", "FM Ratio", 0.25f, 8.0f, 1.0f, "x", 2));
        addParam(mpc::logParam("attack", "Attack", 1.0f, 5000.0f, 5.0f, "ms", 0));
        addParam(mpc::logParam("decay", "Decay", 1.0f, 5000.0f, 200.0f, "ms", 0));
        addParam(mpc::floatParam("sustain", "Sustain", 0.0f, 100.0f, 70.0f, "%", 0));
        addParam(mpc::logParam("release", "Release", 1.0f, 5000.0f, 300.0f, "ms", 0));
        addParam(mpc::choiceParam("filter_a_mode", "A Mode", {"LP", "BP", "HP", "Notch"}, 0));
        addParam(mpc::logParam("filter_a_cutoff", "A Cutoff", 20.0f, 18000.0f, 4000.0f, "Hz", 0));
        addParam(mpc::floatParam("filter_a_res", "A Res", 0.0f, 100.0f, 20.0f, "%", 0));
        addParam(mpc::choiceParam("filter_b_mode", "B Mode", {"Off", "LP", "BP", "HP", "Notch"}, 0));
        addParam(mpc::logParam("filter_b_cutoff", "B Cutoff", 20.0f, 18000.0f, 8000.0f, "Hz", 0));
        addParam(mpc::floatParam("filter_b_res", "B Res", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::intParam("bend_range", "Bend Range", 0, 12, 2, "st"));
        addParam(mpc::floatParam("drive", "Drive", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::choiceParam("drive_character", "Drive Char",
                                  {"Smooth", "Tube", "Round", "Hard"}, 0));
        addParam(mpc::floatParam("macro_weight", "Weight", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_bite", "Bite", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_motion", "Motion", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_growl", "Growl", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_space", "Space", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_grit", "Grit", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_sub", "Sub", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_shape", "Shape", 0.0f, 100.0f, 50.0f, "%", 0));
        addParam(mpc::choiceParam("wah_mode", "Wah Mode", {"Off", "Manual", "Auto", "LFO"}, 0));
        addParam(mpc::floatParam("wah_pedal", "Wah Pedal", 0.0f, 100.0f, 50.0f, "%", 0));
        addParam(mpc::floatParam("wah_sensitivity", "Wah Sens", 0.0f, 100.0f, 45.0f, "%", 0));
        addParam(mpc::logParam("wah_release", "Wah Rel", 20.0f, 500.0f, 140.0f, "ms", 0));
        addParam(mpc::choiceParam("formant_mode", "Formant", {"Off", "On"}, 0));
        addParam(mpc::choiceParam("formant_vowel", "Vowel", {"A", "E", "I", "O", "U"}, 0));
        addParam(mpc::floatParam("formant_morph", "Morph", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("formant_mix", "Fmnt Mix", 0.0f, 100.0f, 70.0f, "%", 0));
        addParam(mpc::choiceParam("phaser_mode", "Phaser", {"Off", "On"}, 0));
        addParam(mpc::floatParam("phaser_depth", "Phs Depth", 0.0f, 100.0f, 65.0f, "%", 0));
        addParam(mpc::floatParam("phaser_feedback", "Phs Fdbk", 0.0f, 95.0f, 35.0f, "%", 0));
        addParam(mpc::floatParam("phaser_mix", "Phs Mix", 0.0f, 100.0f, 55.0f, "%", 0));
        addParam(mpc::choiceParam("flanger_mode", "Flanger", {"Off", "On"}, 0));
        addParam(mpc::floatParam("flanger_depth", "Flng Depth", 0.0f, 100.0f, 65.0f, "%", 0));
        addParam(mpc::floatParam("flanger_feedback", "Flng Fdbk", 0.0f, 85.0f, 25.0f, "%", 0));
        addParam(mpc::floatParam("flanger_mix", "Flng Mix", 0.0f, 100.0f, 50.0f, "%", 0));
        addParam(mpc::choiceParam("bitcrush_mode", "Bitcrush", {"Off", "On"}, 0));
        addParam(mpc::intParam("bitcrush_bits", "Crush Bits", 4, 16, 12));
        addParam(mpc::logParam("bitcrush_rate", "Crush Rate", 500.0f, 48000.0f, 24000.0f, "Hz", 0));
        addParam(mpc::floatParam("bitcrush_mix", "Crush Mix", 0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::choiceParam("ring_mod_mode", "Ring Mod", {"Off", "On"}, 0));
        addParam(mpc::logParam("ring_mod_frequency", "Ring Freq", 20.0f, 2000.0f, 110.0f, "Hz", 0));
        addParam(mpc::floatParam("ring_mod_bias", "Ring Bias", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("ring_mod_mix", "Ring Mix", 0.0f, 100.0f, 50.0f, "%", 0));
        addParam(mpc::choiceParam("stutter_mode", "Stutter", {"Off", "On"}, 0));
        addParam(mpc::choiceParam("stutter_division", "Stut Div", {"1/16", "1/8", "1/4"}, 1));
        addParam(mpc::floatParam("stutter_mix", "Stut Mix", 0.0f, 100.0f, 100.0f, "%", 0));

        if (numParams() != kNumParams)
            mpc::log("Dubstep Suite: parameter count mismatch (%d vs %d)", numParams(), kNumParams);

        // Factory sounds are supplied as MPC-native .xpl files from presets/presets.json.
        // Do not add built-in VST programs alongside the external preset library.
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sampleRate_ = sampleRate;
        // Build shared tables during prepare(), never from the audio callback.
        wavetableBank_.build();
        lfo_.attach(&wavetableBank_, static_cast<float>(sampleRate_));
        lfo2_.attach(&wavetableBank_, static_cast<float>(sampleRate_));
        for (Voice& v : voices_)
        {
            v.oscA.attach(&wavetableBank_, static_cast<float>(sampleRate_));
            v.oscB.attach(&wavetableBank_, static_cast<float>(sampleRate_));
            v.subOsc.attach(&wavetableBank_, static_cast<float>(sampleRate_));
            v.fmOsc.attach(&wavetableBank_, static_cast<float>(sampleRate_));
            v.oscA.snapTablePosition(waveToTable(getInt(kOscAWave)));
            v.oscB.snapTablePosition(waveToTable(getInt(kOscBWave)));
            v.subOsc.snapTablePosition(subWaveToTable(getInt(kSubWave)));
            v.fmOsc.snapTablePosition(static_cast<float>(dubstep::WavetableBank::Sine));
            v.amp.setSampleRate(sampleRate_);
            v.filterA.setSampleRate(sampleRate_);
            v.filterB.setSampleRate(sampleRate_);
            v.wahFilter.setSampleRate(sampleRate_);
            v.wahEnvelope.prepare(static_cast<float>(sampleRate_), 5.0f, 140.0f);
            v.formantLow.setSampleRate(sampleRate_);
            v.formantHigh.setSampleRate(sampleRate_);
            v.phaser.reset();
            v.flanger.reset();
            v.bitcrush.reset();
            v.ringMod.reset();
            v.harmonics.prepare(static_cast<float>(sampleRate_));
        }
        master_.setTime(10.0f, sampleRate_);
        oscALevel_.setTime(5.0f, sampleRate_);
        oscBLevel_.setTime(5.0f, sampleRate_);
        subLevel_.setTime(5.0f, sampleRate_);
        lfoDepth_.setTime(5.0f, sampleRate_);
        lfo2Depth_.setTime(5.0f, sampleRate_);
        fmAmount_.setTime(5.0f, sampleRate_);
        drive_.setTime(10.0f, sampleRate_);
        wahCutoff_.setTime(5.0f, sampleRate_);
        formantMorph_.setTime(10.0f, sampleRate_);
        formantMix_.setTime(5.0f, sampleRate_);
        phaserDepth_.setTime(8.0f, sampleRate_);
        phaserFeedback_.setTime(8.0f, sampleRate_);
        phaserMix_.setTime(8.0f, sampleRate_);
        flangerDepth_.setTime(8.0f, sampleRate_);
        flangerFeedback_.setTime(8.0f, sampleRate_);
        flangerMix_.setTime(8.0f, sampleRate_);
        bitcrushRate_.setTime(8.0f, sampleRate_);
        bitcrushMix_.setTime(5.0f, sampleRate_);
        ringModFrequency_.setTime(8.0f, sampleRate_);
        ringModBias_.setTime(8.0f, sampleRate_);
        ringModMix_.setTime(5.0f, sampleRate_);
        macroWeight_.setTime(10.0f, sampleRate_);
        macroBite_.setTime(10.0f, sampleRate_);
        macroMotion_.setTime(10.0f, sampleRate_);
        macroGrowl_.setTime(10.0f, sampleRate_);
        macroSpace_.setTime(10.0f, sampleRate_);
        macroGrit_.setTime(10.0f, sampleRate_);
        macroSub_.setTime(10.0f, sampleRate_);
        macroShape_.setTime(10.0f, sampleRate_);
        spaceSide_.prepare(static_cast<float>(sampleRate_));
        beatRepeat_.prepare(sampleRate_, get(kStutterMix) * 0.01f);
        polyGain_.setTime(10.0f, sampleRate_);
        reset();
    }

    void reset() override
    {
        beatRepeat_.reset();
        for (Voice& v : voices_)
        {
            v.amp.reset();
            v.filterA.reset();
            v.filterB.reset();
            v.wahFilter.reset();
            v.wahEnvelope.reset();
            v.formantLow.reset();
            v.formantHigh.reset();
            v.phaser.reset();
            v.flanger.reset();
            v.bitcrush.reset();
            v.ringMod.reset();
            v.harmonics.reset();
            v.oscA.resetPhase();
            v.oscB.resetPhase();
            v.subOsc.resetPhase();
            v.fmOsc.resetPhase();
            v.fmIndexMaxRad = 0.0f;
            v.oscA.snapTablePosition(waveToTable(getInt(kOscAWave)));
            v.oscB.snapTablePosition(waveToTable(getInt(kOscBWave)));
            v.subOsc.snapTablePosition(subWaveToTable(getInt(kSubWave)));
            v.velocity = 0.0f;
        }
        allocator_.reset();
        midiLifecycle_.reset();
        for (int& bend : channelPitchBend_) bend = 0;
        lfo_.resetPhase();
        lfo2_.resetPhase();
        spaceSide_.reset();
        lfoAdvance_ = lfo2Advance_ = true;
        pitchLfoOffset_ = 0.0f;
        lfoControlCounter_ = 0;
        cachedBendRange_ = get(kBendRange);
        allocator_.setBendRange(cachedBendRange_);
        cachedWaveA_ = cachedWaveB_ = cachedSubWave_ = -1;
        cachedLfoRate_ = -1.0f;
        cachedLfo2Rate_ = -1.0f;
        cachedFmRatio_ = cachedFmSafetyAmount_ = -1.0f;
        cachedLfoShape_ = cachedLfoTarget_ = -1;
        cachedLfo2Shape_ = cachedLfo2Target_ = -1;
        cachedOctaveA_ = cachedOctaveB_ = cachedOctaveSub_ = 999;
        previousPitchBendRange_ = -1.0f;
        cachedAttack_ = cachedDecay_ = cachedSustain_ = cachedRelease_ = -1.0f;
        cachedFilterACutoff_ = cachedFilterAResonance_ = -1.0f;
        cachedFilterBCutoff_ = cachedFilterBResonance_ = -1.0f;
        cachedFilterBMode_ = -1;
        cachedWahMode_ = -1;
        cachedFormantMode_ = -1;
        cachedPhaserMode_ = -1;
        cachedFlangerMode_ = -1;
        cachedBitcrushMode_ = -1;
        cachedRingModMode_ = -1;
        phaserCoefficient_ = dubstep::PhaserSweep::coefficientFromPosition(0.5f, static_cast<float>(sampleRate_));
        cachedWahPedal_ = -1.0f;
        cachedWahRelease_ = -1.0f;
        cachedWahCutoff_ = 1100.0f;
        master_.snap(mpc::dsp::dbToGain(get(kMaster)));
        oscALevel_.snap(get(kOscALevel) * 0.01f);
        oscBLevel_.snap(get(kOscBLevel) * 0.01f);
        subLevel_.snap(get(kSubLevel) * 0.01f);
        lfoDepth_.snap(get(kLfoDepth) * 0.01f);
        lfo2Depth_.snap(get(kLfo2Depth) * 0.01f);
        fmAmount_.snap(get(kFmAmount) * 0.01f);
        drive_.snap(get(kDrive) * 0.01f);
        macroWeight_.snap(get(kMacroWeight) * 0.01f);
        macroBite_.snap(get(kMacroBite) * 0.01f);
        macroMotion_.snap(get(kMacroMotion) * 0.01f);
        macroGrowl_.snap(get(kMacroGrowl) * 0.01f);
        macroSpace_.snap(get(kMacroSpace) * 0.01f);
        macroGrit_.snap(get(kMacroGrit) * 0.01f);
        macroSub_.snap(get(kMacroSub) * 0.01f);
        macroShape_.snap(get(kMacroShape));
        wahCutoff_.snap(dubstep::WahSweep::frequency(get(kWahPedal) * 0.01f));
        formantMorph_.snap(get(kFormantMorph) * 0.01f);
        formantMix_.snap(get(kFormantMix) * 0.01f);
        phaserDepth_.snap(get(kPhaserDepth) * 0.01f);
        phaserFeedback_.snap(get(kPhaserFeedback) * 0.01f);
        phaserMix_.snap(get(kPhaserMix) * 0.01f);
        flangerDepth_.snap(get(kFlangerDepth) * 0.01f);
        flangerFeedback_.snap(get(kFlangerFeedback) * 0.01f);
        flangerMix_.snap(get(kFlangerMix) * 0.01f);
        bitcrushRate_.snap(get(kBitcrushRate));
        bitcrushMix_.snap(get(kBitcrushMix) * 0.01f);
        ringModFrequency_.snap(get(kRingModFrequency));
        ringModBias_.snap(get(kRingModBias) * 0.01f);
        ringModMix_.snap(get(kRingModMix) * 0.01f);
        polyGain_.snap(dubstep::VoiceMix::polyphonyGain(1));
        fmAmountCurrent_ = fmSafetyAmount_ = get(kFmAmount) * 0.01f;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        // Reject malformed host contexts before dereferencing output buffers.
        // Zero-frame MIDI-only callbacks remain valid for event dispatch.
        if (ctx.numFrames < 0)
            return;
        if (ctx.numFrames > 0 &&
            (ctx.outputs == nullptr || ctx.numOutputs <= 0 || ctx.outputs[0] == nullptr))
            return;
        if (ctx.numMidiEvents < 0 || (ctx.numMidiEvents > 0 && ctx.midi == nullptr))
            ctx.numMidiEvents = 0;

        // Snapshot host parameters once per block. Static filter coefficients
        // are cached; LFO-driven cutoff updates run at 1/16 sample control rate.
        // The audio callback never allocates.
        const int waveA = getInt(kOscAWave);
        const int waveB = getInt(kOscBWave);
        const int subWave = getInt(kSubWave);
        const int octaveA = getInt(kOscAOct);
        const int octaveB = getInt(kOscBOct);
        const int octaveSub = getInt(kSubOct);
        const float levelA = get(kOscALevel) * 0.01f;
        const float levelB = get(kOscBLevel) * 0.01f;
        const float levelSub = get(kSubLevel) * 0.01f;
        const int driveCharacter = getInt(kDriveCharacter);
        const float lfoRate = get(kLfoRate);
        const float lfoDepth = get(kLfoDepth) * 0.01f;
        const int lfoShape = getInt(kLfoShape);
        const int lfoTarget = getInt(kLfoTarget);
        const bool lfoSync = getInt(kLfoSync) != 0;
        const int lfoDivision = getInt(kLfoDivision);
        const float lfo2Rate = get(kLfo2Rate);
        const float lfo2Depth = get(kLfo2Depth) * 0.01f;
        const int lfo2Shape = getInt(kLfo2Shape);
        const int lfo2Target = getInt(kLfo2Target);
        const bool lfo2Sync = getInt(kLfo2Sync) != 0;
        const int lfo2Division = getInt(kLfo2Division);
        const float fmAmountTarget = get(kFmAmount) * 0.01f;
        const float macroBiteTarget = get(kMacroBite) * 0.01f;
        const float fmRatio = get(kFmRatio);
        const float attack = get(kAttack);
        const float decay = get(kDecay);
        const float sustain = get(kSustain) * 0.01f;
        const float release = get(kRelease);
        const int filterAMode = getInt(kFilterAMode);
        const float filterACutoff = get(kFilterACutoff);
        const float filterAResonance = get(kFilterAResonance) * 0.01f;
        const int filterBMode = getInt(kFilterBMode);
        const float filterBCutoff = get(kFilterBCutoff);
        const float filterBResonance = get(kFilterBResonance) * 0.01f;
        const int wahMode = getInt(kWahMode);
        const float wahPedal = get(kWahPedal);
        const float wahSensitivity = get(kWahSensitivity) * 0.01f;
        const float wahRelease = get(kWahRelease);
        const int formantMode = getInt(kFormantMode);
        const int formantVowel = getInt(kFormantVowel);
        const float formantMorph = get(kFormantMorph) * 0.01f;
        const float formantMix = get(kFormantMix) * 0.01f;
        const int phaserMode = getInt(kPhaserMode);
        const float phaserDepth = get(kPhaserDepth) * 0.01f;
        const float phaserFeedback = get(kPhaserFeedback) * 0.01f;
        const float phaserMix = get(kPhaserMix) * 0.01f;
        const int flangerMode = getInt(kFlangerMode);
        const float flangerDepth = get(kFlangerDepth) * 0.01f;
        const float flangerFeedback = get(kFlangerFeedback) * 0.01f;
        const float flangerMix = get(kFlangerMix) * 0.01f;
        const int bitcrushMode = getInt(kBitcrushMode);
        const int bitcrushBits = getInt(kBitcrushBits);
        const float bitcrushRate = get(kBitcrushRate);
        const float bitcrushMix = get(kBitcrushMix) * 0.01f;
        const int ringModMode = getInt(kRingModMode);
        const float ringModFrequency = get(kRingModFrequency);
        const float ringModBias = get(kRingModBias) * 0.01f;
        const float ringModMix = get(kRingModMix) * 0.01f;
        const int stutterMode = getInt(kStutterMode);
        const int stutterDivision = getInt(kStutterDivision);
        const float stutterMix = get(kStutterMix) * 0.01f;
        const float bendRange = get(kBendRange);
        macroWeight_.setTarget(get(kMacroWeight) * 0.01f);
        macroBite_.setTarget(macroBiteTarget);
        macroMotion_.setTarget(get(kMacroMotion) * 0.01f);
        macroGrowl_.setTarget(get(kMacroGrowl) * 0.01f);
        macroSpace_.setTarget(get(kMacroSpace) * 0.01f);
        macroGrit_.setTarget(get(kMacroGrit) * 0.01f);
        macroSub_.setTarget(get(kMacroSub) * 0.01f);
        macroShape_.setTarget(get(kMacroShape));

        // Recompute expensive coefficients only when their parameters change.
        // This keeps tan()/exp() out of the steady-state audio callback blocks.
        if (bendRange != cachedBendRange_)
        {
            allocator_.setBendRange(bendRange);
            cachedBendRange_ = bendRange;
        }

        // A tempo-synced LFO follows song position while playing and holds
        // its phase during stop. Free-running LFOs continue independently.
        lfoAdvance_ = dubstep::LFO::shouldAdvanceWithTransport(
            lfoSync, ctx.transport.valid, ctx.transport.playing);
        lfo2Advance_ = dubstep::LFO::shouldAdvanceWithTransport(
            lfo2Sync, ctx.transport.valid, ctx.transport.playing);
        float effectiveLfoRate = lfoRate;
        if (lfoSync && ctx.transport.valid && ctx.transport.tempoValid && ctx.transport.bpm > 0.0)
        {
            effectiveLfoRate = dubstep::LFO::tempoSyncedRate(static_cast<float>(ctx.transport.bpm), lfoDivision);
            lfo_.syncToTransport(lfoSync, ctx.transport.valid, ctx.transport.tempoValid,
                                 ctx.transport.playing, ctx.transport.ppqValid,
                                 ctx.transport.ppqPos, lfoDivision);
        }
        if (effectiveLfoRate != cachedLfoRate_)
        {
            lfo_.setRate(effectiveLfoRate);
            cachedLfoRate_ = effectiveLfoRate;
        }
        if (lfoShape != cachedLfoShape_)
        {
            lfo_.setShape(lfoShape);
            cachedLfoShape_ = lfoShape;
        }
        float effectiveLfo2Rate = lfo2Rate;
        if (lfo2Sync && ctx.transport.valid && ctx.transport.tempoValid && ctx.transport.bpm > 0.0)
        {
            effectiveLfo2Rate = dubstep::LFO::tempoSyncedRate(static_cast<float>(ctx.transport.bpm), lfo2Division);
            lfo2_.syncToTransport(lfo2Sync, ctx.transport.valid, ctx.transport.tempoValid,
                                  ctx.transport.playing, ctx.transport.ppqValid,
                                  ctx.transport.ppqPos, lfo2Division);
        }
        if (effectiveLfo2Rate != cachedLfo2Rate_)
        {
            lfo2_.setRate(effectiveLfo2Rate);
            cachedLfo2Rate_ = effectiveLfo2Rate;
        }
        if (lfo2Shape != cachedLfo2Shape_)
        {
            lfo2_.setShape(lfo2Shape);
            cachedLfo2Shape_ = lfo2Shape;
        }

        if (waveA != cachedWaveA_)
        {
            for (Voice& v : voices_) v.oscA.setTablePosition(waveToTable(waveA));
            cachedWaveA_ = waveA;
        }
        if (waveB != cachedWaveB_)
        {
            for (Voice& v : voices_) v.oscB.setTablePosition(waveToTable(waveB));
            cachedWaveB_ = waveB;
        }
        if (subWave != cachedSubWave_)
        {
            for (Voice& v : voices_) v.subOsc.setTablePosition(subWaveToTable(subWave));
            cachedSubWave_ = subWave;
        }

        const float fmSafetyAmount = std::max(fmAmountCurrent_ + 0.30f * macroBiteCurrent_,
                                               fmAmountTarget + 0.30f * macroBiteTarget);
        if (octaveA != cachedOctaveA_ || octaveB != cachedOctaveB_ ||
            octaveSub != cachedOctaveSub_ || bendRange != previousPitchBendRange_ ||
            fmRatio != cachedFmRatio_ || fmSafetyAmount != cachedFmSafetyAmount_)
        {
            fmSafetyAmount_ = fmSafetyAmount;
            updateVoiceFrequencies();
            cachedOctaveA_ = octaveA;
            cachedOctaveB_ = octaveB;
            cachedOctaveSub_ = octaveSub;
            previousPitchBendRange_ = bendRange;
            cachedFmRatio_ = fmRatio;
            cachedFmSafetyAmount_ = fmSafetyAmount;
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

        if (filterACutoff != cachedFilterACutoff_ ||
            filterAResonance != cachedFilterAResonance_)
        {
            for (Voice& v : voices_) v.filterA.set(filterACutoff, filterAResonance);
            cachedFilterACutoff_ = filterACutoff;
            cachedFilterAResonance_ = filterAResonance;
        }
        if (filterBCutoff != cachedFilterBCutoff_ ||
            filterBResonance != cachedFilterBResonance_)
        {
            for (Voice& v : voices_) v.filterB.set(filterBCutoff, filterBResonance);
            cachedFilterBCutoff_ = filterBCutoff;
            cachedFilterBResonance_ = filterBResonance;
        }
        if (wahPedal != cachedWahPedal_)
        {
            cachedWahCutoff_ = dubstep::WahSweep::frequency(wahPedal * 0.01f);
            cachedWahPedal_ = wahPedal;
        }
        if (wahRelease != cachedWahRelease_)
        {
            for (Voice& v : voices_) v.wahEnvelope.setReleaseMs(wahRelease);
            cachedWahRelease_ = wahRelease;
        }
        const float wahSensitivityGain = dubstep::WahSweep::sensitivity(wahSensitivity);
        wahCutoff_.setTarget(cachedWahCutoff_);
        formantMorph_.setTarget(formantMorph);
        formantMix_.setTarget(formantMix);
        phaserDepth_.setTarget(phaserDepth);
        phaserFeedback_.setTarget(phaserFeedback);
        phaserMix_.setTarget(phaserMix);
        flangerDepth_.setTarget(flangerDepth);
        flangerFeedback_.setTarget(flangerFeedback);
        flangerMix_.setTarget(flangerMix);
        bitcrushRate_.setTarget(bitcrushRate);
        bitcrushMix_.setTarget(bitcrushMix);
        ringModFrequency_.setTarget(ringModFrequency);
        ringModBias_.setTarget(ringModBias);
        ringModMix_.setTarget(ringModMix);
        if (filterBMode != cachedFilterBMode_)
        {
            if (filterBMode == 0)
                for (Voice& v : voices_) v.filterB.reset();
            cachedFilterBMode_ = filterBMode;
        }
        if (lfo2Target != cachedLfo2Target_)
        {
            if (cachedLfo2Target_ == 1)
            {
                pitchLfoOffset_ = 0.0f;
                updateVoiceFrequencies();
            }
            else if (cachedLfo2Target_ == 2)
                for (Voice& v : voices_) v.filterB.set(filterBCutoff, filterBResonance);
            else if (cachedLfo2Target_ == 3)
                for (Voice& v : voices_) v.oscB.setTablePosition(waveToTable(waveB));
            cachedLfo2Target_ = lfo2Target;
        }
        if (lfoTarget != cachedLfoTarget_)
        {
            if (cachedLfoTarget_ == 1)
                for (Voice& v : voices_) v.filterA.set(filterACutoff, filterAResonance);
            else if (cachedLfoTarget_ == 2)
                for (Voice& v : voices_) v.filterB.set(filterBCutoff, filterBResonance);
            else if (cachedLfoTarget_ == 3)
                for (Voice& v : voices_) v.oscA.setTablePosition(waveToTable(waveA));
            else if (cachedLfoTarget_ == 4)
                for (Voice& v : voices_) v.oscB.setTablePosition(waveToTable(waveB));
            cachedLfoTarget_ = lfoTarget;
        }
        master_.setTarget(mpc::dsp::dbToGain(get(kMaster)));
        oscALevel_.setTarget(levelA);
        oscBLevel_.setTarget(levelB);
        subLevel_.setTarget(levelSub);
        lfoDepth_.setTarget(lfoDepth);
        lfo2Depth_.setTarget(lfo2Depth);
        fmAmount_.setTarget(fmAmountTarget);
        drive_.setTarget(get(kDrive) * 0.01f);

        // Split rendering at MIDI event offsets for sample-accurate note and
        // expression changes. Events are supplied sorted by the MPC host.
        int pos = 0;
        for (int e = 0; e < ctx.numMidiEvents; ++e)
        {
            const mpc::MidiEvent& event = ctx.midi[e];
            const int offset = mpc::clamp(event.sampleOffset, pos, ctx.numFrames);
            if (offset > pos)
                render(ctx, pos, offset, filterAMode, filterBMode, driveCharacter, lfoTarget, lfo2Target, wahMode, wahSensitivityGain, formantMode, formantVowel, phaserMode, flangerMode, bitcrushMode, bitcrushBits, ringModMode, waveToTable(waveA), waveToTable(waveB), filterACutoff, filterAResonance, filterBCutoff, filterBResonance);
            handleMidi(event);
            pos = offset;
        }
        if (pos < ctx.numFrames)
            render(ctx, pos, ctx.numFrames, filterAMode, filterBMode, driveCharacter, lfoTarget, lfo2Target, wahMode, wahSensitivityGain, formantMode, formantVowel, phaserMode, flangerMode, bitcrushMode, bitcrushBits, ringModMode, waveToTable(waveA), waveToTable(waveB), filterACutoff, filterAResonance, filterBCutoff, filterBResonance);

        if (ctx.numFrames > 0)
        {
            const float divisionBeats = stutterDivision == 0 ? 0.25f :
                                        stutterDivision == 1 ? 0.5f : 1.0f;
            float* outputRight = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
            beatRepeat_.process(ctx.outputs[0], outputRight, ctx.numFrames, ctx.sampleRate,
                                stutterMode != 0, ctx.transport.valid, ctx.transport.playing,
                                ctx.transport.tempoValid, ctx.transport.ppqValid,
                                ctx.transport.bpm, ctx.transport.ppqPos,
                                divisionBeats, stutterMix);
        }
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

    static float subWaveToTable(int choice)
    {
        return choice == 1
            ? static_cast<float>(dubstep::WavetableBank::Triangle)
            : static_cast<float>(dubstep::WavetableBank::Sine);
    }

    void updateVoiceFrequency(int index)
    {
        if (index < 0 || index >= kNumVoices || !allocator_.isActive(index))
            return;
        const auto& slot = allocator_.slot(index);
        const float note = static_cast<float>(slot.note);
        const int channel = std::max(0, std::min(15, slot.channel));
        const float bend = dubstep::ChannelBend::semitoneOffset(
            channelPitchBend_[channel], get(kBendRange));
        const float frequencyA = allocator_.noteToHz(note + 12.0f * getInt(kOscAOct) + pitchLfoOffset_ + bend);
        const float frequencyB = allocator_.noteToHz(note + 12.0f * getInt(kOscBOct) + pitchLfoOffset_ + bend);
        const float frequencySub = allocator_.noteToHz(note + 12.0f * getInt(kSubOct) + pitchLfoOffset_ + bend);
        const float modulatorHz = std::min(static_cast<float>(sampleRate_ * 0.49),
                                           frequencyA * get(kFmRatio));
        const float safeIndex = dubstep::PhaseMod::safeIndexRad(
            8.0f, frequencyA, modulatorHz, static_cast<float>(sampleRate_));
        const float deviation = dubstep::PhaseMod::maxDeviationHz(
            safeIndex * fmSafetyAmount_, modulatorHz);
        voices_[index].oscA.setFrequency(frequencyA, deviation);
        voices_[index].oscB.setFrequency(frequencyB);
        voices_[index].subOsc.setFrequency(frequencySub);
        voices_[index].fmOsc.setFrequency(modulatorHz);
        voices_[index].fmIndexMaxRad = safeIndex;
    }

    void updateVoiceFrequencies()
    {
        for (int i = 0; i < kNumVoices; ++i)
            updateVoiceFrequency(i);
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

    void render(mpc::ProcessContext& ctx, int start, int end, int filterAMode, int filterBMode,
                int driveCharacter, int lfoTarget, int lfo2Target, int wahMode, float wahSensitivityGain,
                int formantMode, int formantVowel, int phaserMode, int flangerMode, int bitcrushMode, int bitcrushBits, int ringModMode, float baseWaveA, float baseWaveB,
                float baseCutoffA, float baseResA, float baseCutoffB, float baseResB)
    {
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        const int activeVoices = std::max(1, allocator_.numActive());
        polyGain_.setTarget(dubstep::VoiceMix::polyphonyGain(activeVoices));
        for (int i = start; i < end; ++i)
        {
            const float levelA = oscALevel_.process();
            const float levelB = oscBLevel_.process();
            const float levelSub = subLevel_.process();
            const float wahCutoffCurrent = wahCutoff_.process();
            const float formantMorphCurrent = formantMorph_.process();
            const float formantMixCurrent = formantMix_.process();
            const float phaserDepthCurrent = phaserDepth_.process();
            const float phaserFeedbackCurrent = phaserFeedback_.process();
            const float phaserMixCurrent = phaserMix_.process();
            const float flangerDepthCurrent = flangerDepth_.process();
            const float flangerFeedbackCurrent = flangerFeedback_.process();
            const float flangerMixCurrent = flangerMix_.process();
            const float bitcrushRateCurrent = bitcrushRate_.process();
            const float bitcrushMixCurrent = bitcrushMix_.process();
            const float ringModFrequencyCurrent = ringModFrequency_.process();
            const float ringModBiasCurrent = ringModBias_.process();
            const float ringModMixCurrent = ringModMix_.process();
            const float lfoValue = lfo_.process(lfoAdvance_);
            const float lfoDepth = lfoDepth_.process();
            const float lfo2Value = lfo2_.process(lfo2Advance_);
            const float lfo2Depth = lfo2Depth_.process();
            const float fmAmountBase = fmAmount_.process();
            const float driveBase = drive_.process();
            const float weight = macroWeight_.process();
            const float bite = macroBite_.process();
            const float motion = macroMotion_.process();
            const float growl = macroGrowl_.process();
            const float space = macroSpace_.process();
            const float grit = macroGrit_.process();
            const float subMacro = macroSub_.process();
            const float shape = macroShape_.process();
            dubstep::macros::Input macroInput;
            macroInput.weight = weight * 100.0f;
            macroInput.bite = bite * 100.0f;
            macroInput.motion = motion * 100.0f;
            macroInput.growl = growl * 100.0f;
            macroInput.space = space * 100.0f;
            macroInput.grit = grit * 100.0f;
            macroInput.sub = subMacro * 100.0f;
            macroInput.shape = shape;
            const dubstep::macros::Mapping macro = dubstep::macros::map(macroInput);
            const float fmAmount = std::min(1.0f, fmAmountBase + macro.fmAmountAdd);
            const float drive = std::min(1.0f, driveBase + macro.driveAdd);
            const float effectiveLfoDepth = std::min(1.0f, lfoDepth + macro.lfoDepthAdd);
            const float effectiveLfo2Depth = std::min(1.0f, lfo2Depth + macro.lfoDepthAdd);
            const float effectiveSubLevel = std::min(1.0f, levelSub + macro.subLevelAdd);
            const float effectiveA = levelA * (1.0f - macro.oscillatorBalance) * macro.oscillatorGain;
            const float effectiveB = levelB * (1.0f + macro.oscillatorBalance) * macro.oscillatorGain;
            fmAmountCurrent_ = fmAmountBase;
            macroBiteCurrent_ = bite;
            if ((lfoControlCounter_++ & 15u) == 0u)
            {
                if (phaserMode != cachedPhaserMode_)
                {
                    for (Voice& v : voices_) v.phaser.reset();
                    cachedPhaserMode_ = phaserMode;
                }
                if (flangerMode != cachedFlangerMode_)
                {
                    for (Voice& v : voices_) v.flanger.reset();
                    cachedFlangerMode_ = flangerMode;
                }
                if (bitcrushMode != cachedBitcrushMode_)
                {
                    for (Voice& v : voices_) v.bitcrush.reset();
                    cachedBitcrushMode_ = bitcrushMode;
                }
                if (ringModMode != cachedRingModMode_)
                {
                    for (Voice& v : voices_) v.ringMod.reset();
                    cachedRingModMode_ = ringModMode;
                }
                if (phaserMode == 1)
                {
                    const float position = 0.5f + 0.5f * lfo2Value * phaserDepthCurrent;
                    phaserCoefficient_ = dubstep::PhaserSweep::coefficientFromPosition(
                        position, static_cast<float>(sampleRate_));
                }
                if (formantMode != cachedFormantMode_)
                {
                    for (Voice& v : voices_)
                    {
                        v.formantLow.reset();
                        v.formantHigh.reset();
                    }
                    cachedFormantMode_ = formantMode;
                }
                if (formantMode == 1)
                {
                    float firstHz = 0.0f, secondHz = 0.0f;
                    dubstep::FormantSweep::frequencies(formantVowel, formantMorphCurrent, firstHz, secondHz);
                    for (Voice& v : voices_)
                    {
                        v.formantLow.set(firstHz, 0.82f);
                        v.formantHigh.set(secondHz, 0.82f);
                    }
                }
                if (wahMode != cachedWahMode_)
                {
                    for (Voice& v : voices_) v.wahFilter.reset();
                    cachedWahMode_ = wahMode;
                }
                if (wahMode == 1)
                    for (Voice& v : voices_)
                        v.wahFilter.set(wahCutoffCurrent, dubstep::WahSweep::resonance(0.8f));
                else if (wahMode == 2)
                    for (Voice& v : voices_)
                        v.wahFilter.set(dubstep::WahSweep::frequency(v.wahEnvelope.value()),
                                        dubstep::WahSweep::resonance(0.8f));
                else if (wahMode == 3)
                {
                    const float lfoPosition = 0.5f + 0.5f *
                        std::max(-1.0f, std::min(1.0f, lfoValue)) * effectiveLfoDepth;
                    const float lfoCutoff = dubstep::WahSweep::frequency(lfoPosition);
                    for (Voice& v : voices_)
                        v.wahFilter.set(lfoCutoff, dubstep::WahSweep::resonance(0.8f));
                }
                if (lfoTarget == 1)
                {
                    const float cutoff = std::max(20.0f, std::min(18000.0f,
                        baseCutoffA * std::exp2(macro.filterCutoffOctaves + lfoValue * effectiveLfoDepth * 4.0f)));
                    for (Voice& v : voices_) v.filterA.set(cutoff, std::min(0.98f, baseResA + macro.filterResonanceAdd));
                }
                else if (lfoTarget == 3)
                    for (Voice& v : voices_) v.oscA.setTablePosition(baseWaveA + lfoValue * effectiveLfoDepth * 1.5f);
                float filterBMod = 0.0f;
                if (lfoTarget == 2) filterBMod += lfoValue * effectiveLfoDepth;
                if (lfo2Target == 2) filterBMod += lfo2Value * effectiveLfo2Depth;
                if (lfoTarget == 2 || lfo2Target == 2)
                {
                    filterBMod = std::max(-1.0f, std::min(1.0f, filterBMod));
                    const float cutoff = std::max(20.0f, std::min(18000.0f,
                        baseCutoffB * std::exp2(filterBMod * 4.0f)));
                    for (Voice& v : voices_) v.filterB.set(cutoff, std::min(0.98f, baseResB + macro.filterResonanceAdd));
                }
                float morphBMod = 0.0f;
                if (lfoTarget == 4) morphBMod += lfoValue * effectiveLfoDepth;
                if (lfo2Target == 3) morphBMod += lfo2Value * effectiveLfo2Depth;
                if (lfoTarget == 4 || lfo2Target == 3)
                {
                    morphBMod = std::max(-1.0f, std::min(1.0f, morphBMod));
                    for (Voice& v : voices_) v.oscB.setTablePosition(baseWaveB + morphBMod * 1.5f);
                }
                if (lfo2Target == 1)
                {
                    pitchLfoOffset_ = lfo2Value * effectiveLfo2Depth * 2.0f;
                    updateVoiceFrequencies();
                }
                if (lfoTarget != 1)
                {
                    const float cutoffA = std::max(20.0f, std::min(18000.0f,
                        baseCutoffA * std::exp2(macro.filterCutoffOctaves)));
                    for (Voice& v : voices_) v.filterA.set(cutoffA, std::min(0.98f, baseResA + 0.20f * growl));
                }
                if (lfoTarget != 2 && lfo2Target != 2)
                {
                    const float cutoffB = std::max(20.0f, std::min(18000.0f, baseCutoffB));
                    for (Voice& v : voices_) v.filterB.set(cutoffB, std::min(0.98f, baseResB + 0.20f * growl));
                }
            }

            float sum = 0.0f;
            for (int v = 0; v < kNumVoices; ++v)
            {
                if (!allocator_.isActive(v))
                    continue;

                Voice& voice = voices_[v];
                const float modulator = voice.fmOsc.process();
                const float phaseModCycles = dubstep::PhaseMod::phaseCycles(
                    modulator, voice.fmIndexMaxRad * fmAmount);
                const float oscillatorAB =
                    voice.oscA.process(phaseModCycles) * effectiveA +
                    voice.oscB.process() * effectiveB;
                // Harmonic Lab shapes only the mid/high oscillator layer.
                // The dedicated sub is added afterwards and stays undistorted.
                const float upperLayer = voice.harmonics.process(oscillatorAB, drive, driveCharacter);
                const float ampEnvelope = voice.amp.process();
                float formantLayer = upperLayer;
                if (formantMode == 1)
                {
                    const float firstFormant = voice.formantLow.process(upperLayer, 1);
                    const float secondFormant = voice.formantHigh.process(upperLayer, 1);
                    const float vowelSignal = 0.55f * firstFormant + 0.45f * secondFormant;
                    formantLayer += (vowelSignal - formantLayer) * formantMixCurrent;
                }
                if (wahMode == 2)
                    voice.wahEnvelope.process(upperLayer * ampEnvelope * voice.velocity * wahSensitivityGain);
                // Every Wah mode processes only the upper layer; the dedicated sub bypasses all Wah stages.
                const float wahLayer = wahMode > 0 ? voice.wahFilter.process(formantLayer, 1) : formantLayer;
                const float phaserLayer = phaserMode == 1
                    ? voice.phaser.process(wahLayer, phaserCoefficient_, phaserFeedbackCurrent, phaserMixCurrent)
                    : wahLayer;
                const float flangerLayer = flangerMode == 1
                    ? voice.flanger.process(phaserLayer,
                        dubstep::FlangerSweep::delaySamples(lfo2Value, flangerDepthCurrent, static_cast<float>(sampleRate_)),
                        flangerFeedbackCurrent, flangerMixCurrent)
                    : phaserLayer;
                const float bitcrushLayer = bitcrushMode == 1
                    ? voice.bitcrush.process(flangerLayer, bitcrushRateCurrent,
                        static_cast<float>(sampleRate_), bitcrushBits, bitcrushMixCurrent)
                    : flangerLayer;
                const float ringModLayer = ringModMode == 1
                    ? voice.ringMod.process(bitcrushLayer, wavetableBank_, ringModFrequencyCurrent,
                        static_cast<float>(sampleRate_), ringModBiasCurrent, ringModMixCurrent)
                    : bitcrushLayer;
                // Phaser, Flanger, Bitcrush and Ring Mod touch only the upper layer; clean sub is summed afterwards.
                const float oscillatorMix = ringModLayer + voice.subOsc.process() * effectiveSubLevel;
                float sample = voice.filterA.process(oscillatorMix, filterAMode);
                if (filterBMode > 0)
                    sample = voice.filterB.process(sample, filterBMode - 1);
                sum += sample * ampEnvelope * voice.velocity;

                if (!voice.amp.isActive())
                    allocator_.voiceFinished(v);
            }

            // Normalise polyphony and keep a final smooth safety stage for
            // resonant filters and the three-source oscillator mix.
            const float output = mpc::dsp::fastTanh(sum * polyGain_.process() * master_.process());
            float spacedLeft = output, spacedRight = output;
            spaceSide_.process(output, macro.spaceWidth, spacedLeft, spacedRight);
            outL[i] = outR ? spacedLeft : output;
            if (outR)
                outR[i] = spacedRight;
        }
    }


public:
    // Teacher actions are control-thread entry points for a future supported UI.
    // Never call these from process() or an audio callback.
    bool teacherBegin(std::size_t lessonIndex) noexcept { return teacherController_.begin(lessonIndex); }
    bool teacherMarkListened() noexcept { return teacherController_.markListened(); }
    bool teacherMarkExplained() noexcept { return teacherController_.markExplained(); }
    bool teacherMarkTried() noexcept { return teacherController_.markTried(); }
    bool teacherMarkCompared() noexcept { return teacherController_.markCompared(); }
    bool teacherCheck(bool listeningConfirmed) noexcept { return teacherController_.check(listeningConfirmed); }
    dubstep::TeacherSession::Result teacherContinue() noexcept { return teacherController_.continueStep(); }
    bool teacherResetStep() noexcept { return teacherController_.resetStepStart(); }
    void teacherEnd() noexcept { teacherController_.end(); }

private:
    void handleMidi(const mpc::MidiEvent& event)
    {
        const int channel = event.channel();

        // The lifecycle helper preserves channel-local sustain and controller
        // semantics without invoking the SDK allocator's global sustain.
        if (event.isController() && (event.controller() == 120 ||
                                     event.controller() == 123 ||
                                     event.controller() == 121 ||
                                     event.controller() == 64))
        {
            if (event.controller() == 121)
            {
                // Reset All Controllers centres pitch bend on this channel.
                channelPitchBend_[channel] = 0;
                updateVoiceFrequencies();
            }
            midiLifecycle_.controller(
                allocator_, channel, event.controller(), event.controllerValue(),
                [this](int index) { voices_[index].amp.noteOff(); },
                [this](int index) {
                    voices_[index].amp.reset();
                    voices_[index].filterA.reset();
                    voices_[index].filterB.reset();
                    voices_[index].wahFilter.reset();
                    voices_[index].wahEnvelope.reset();
                    voices_[index].formantLow.reset();
                    voices_[index].formantHigh.reset();
                    voices_[index].phaser.reset();
                    voices_[index].flanger.reset();
                    voices_[index].bitcrush.reset();
                    voices_[index].ringMod.reset();
                    voices_[index].harmonics.reset();
                    voices_[index].velocity = 0.0f;
                });
            return;
        }

        if (event.isNoteOn())
        {
            bool stolen = false;
            const int index = midiLifecycle_.noteOn(
                allocator_, event.note(), event.velocity(), channel, &stolen);
            Voice& voice = voices_[index];
            voice.wahFilter.reset();
            voice.wahEnvelope.reset();
            voice.formantLow.reset();
            voice.formantHigh.reset();
            voice.phaser.reset();
            voice.flanger.reset();
            voice.bitcrush.reset();
            voice.ringMod.reset();
            if (!stolen)
            {
                voice.oscA.resetPhase();
                voice.oscB.resetPhase();
                voice.subOsc.resetPhase();
                voice.fmOsc.resetPhase();
            }
            updateVoiceFrequency(index);
            voice.amp.noteOn();
            voice.velocity = static_cast<float>(event.velocity()) / 127.0f;
        }
        else if (event.isNoteOff())
        {
            midiLifecycle_.noteOff(
                allocator_, event.note(), channel,
                [this](int index) { voices_[index].amp.noteOff(); });
        }
        else if (event.isPitchBend())
        {
            // Keep standard MIDI pitch bend isolated to the event channel.
            channelPitchBend_[channel] = event.pitchBend();
            updateVoiceFrequencies();
        }
    }

    double sampleRate_ = 44100.0;
    dubstep::WavetableBank wavetableBank_;
    int cachedWaveA_ = -1, cachedWaveB_ = -1, cachedSubWave_ = -1;
    int cachedOctaveA_ = 999, cachedOctaveB_ = 999, cachedOctaveSub_ = 999;
    float previousPitchBendRange_ = -1.0f;
    float cachedAttack_ = -1.0f, cachedDecay_ = -1.0f;
    float cachedSustain_ = -1.0f, cachedRelease_ = -1.0f;
    float cachedFilterACutoff_ = -1.0f, cachedFilterAResonance_ = -1.0f;
    float cachedFilterBCutoff_ = -1.0f, cachedFilterBResonance_ = -1.0f;
    int cachedFilterBMode_ = -1;
    int cachedWahMode_ = -1;
    int cachedFormantMode_ = -1;
    int cachedPhaserMode_ = -1;
    int cachedFlangerMode_ = -1;
    int cachedBitcrushMode_ = -1;
    int cachedRingModMode_ = -1;
    float phaserCoefficient_ = 0.0f;
    float cachedWahPedal_ = -1.0f;
    float cachedWahRelease_ = -1.0f;
    float cachedWahCutoff_ = 1100.0f;
    float cachedBendRange_ = -1.0f;
    dubstep::MidiVoiceLifecycle<mpc::dsp::VoiceAllocator<kNumVoices>, kNumVoices> midiLifecycle_;
    int channelPitchBend_[16] = {};
    Voice voices_[kNumVoices];
    mpc::dsp::VoiceAllocator<kNumVoices> allocator_;
    mpc::dsp::Smoother master_;
    mpc::dsp::Smoother wahCutoff_;
    mpc::dsp::Smoother formantMorph_, formantMix_;
    mpc::dsp::Smoother phaserDepth_, phaserFeedback_, phaserMix_;
    mpc::dsp::Smoother flangerDepth_, flangerFeedback_, flangerMix_;
    mpc::dsp::Smoother bitcrushRate_, bitcrushMix_;
    mpc::dsp::Smoother ringModFrequency_, ringModBias_, ringModMix_;
    mpc::dsp::Smoother oscALevel_, oscBLevel_, subLevel_, lfoDepth_, lfo2Depth_, fmAmount_, drive_, polyGain_;
    mpc::dsp::Smoother macroWeight_, macroBite_, macroMotion_, macroGrowl_;
    mpc::dsp::Smoother macroSpace_, macroGrit_, macroSub_, macroShape_;
    dubstep::SpaceSide spaceSide_;
    dubstep::BeatRepeat beatRepeat_;
    dubstep::LFO lfo_;
    dubstep::LFO lfo2_;
    bool lfoAdvance_ = true, lfo2Advance_ = true;
    float pitchLfoOffset_ = 0.0f;
    float cachedLfo2Rate_ = -1.0f;
    float cachedLfoRate_ = -1.0f;
    float cachedFmRatio_ = -1.0f, cachedFmSafetyAmount_ = -1.0f;
    float fmAmountCurrent_ = 0.0f, fmSafetyAmount_ = 0.0f;
    float macroBiteCurrent_ = 0.0f;
    int cachedLfoShape_ = -1, cachedLfoTarget_ = -1;
    int cachedLfo2Shape_ = -1, cachedLfo2Target_ = -1;
    unsigned int lfoControlCounter_ = 0;
    dubstep::TeacherParameterAdapter teacherParameters_;
    dubstep::TeacherController<> teacherController_;
};

#ifndef DUBSTEP_SUITE_NO_ENTRY
MPC_PLUGIN_ENTRY(DubstepSuite)
#endif
