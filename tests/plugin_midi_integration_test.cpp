// SPDX-License-Identifier: GPL-3.0-only
// Directly exercise the real plugin process() MIDI dispatch and DSP callbacks.
#include "../plugins/Dubstep Suite/src/DubstepSuite.cpp"
#include "../dsp/LabController.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>

// Count C++ heap allocations only while the real plugin callback is running.
namespace {
bool trackHeapAllocations = false;
std::size_t callbackHeapAllocations = 0;
std::size_t callbackCAllocations = 0;
}

// Linker-wrapped C allocation entry points. The replacement C++ new operators
// call __real_malloc directly, keeping C++ and direct C allocation counts apart.
extern "C" void* __real_malloc(std::size_t);
extern "C" void* __real_calloc(std::size_t, std::size_t);
extern "C" void* __real_realloc(void*, std::size_t);
extern "C" void* __wrap_malloc(std::size_t size)
{
    if (trackHeapAllocations) ++callbackCAllocations;
    return __real_malloc(size);
}
extern "C" void* __wrap_calloc(std::size_t count, std::size_t size)
{
    if (trackHeapAllocations) ++callbackCAllocations;
    return __real_calloc(count, size);
}
extern "C" void* __wrap_realloc(void* ptr, std::size_t size)
{
    if (trackHeapAllocations) ++callbackCAllocations;
    return __real_realloc(ptr, size);
}

void* operator new(std::size_t size)
{
    if (trackHeapAllocations) ++callbackHeapAllocations;
    if (void* p = __real_malloc(size)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size)
{
    if (trackHeapAllocations) ++callbackHeapAllocations;
    if (void* p = __real_malloc(size)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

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
    plugin.set(kLfoTarget, 0.0f);
    plugin.set(kLfoDepth, 0.0f);
    plugin.set(kLfoSync, 0.0f);
    plugin.set(kLfo2Target, 0.0f);
    plugin.set(kLfo2Depth, 0.0f);
    plugin.set(kLfo2Sync, 0.0f);
    plugin.set(kWahMode, 0.0f);
    plugin.set(kFormantMode, 0.0f);
    plugin.set(kPhaserMode, 0.0f);
    plugin.set(kFlangerMode, 0.0f);
    plugin.set(kBitcrushMode, 0.0f);
    plugin.set(kRingModMode, 0.0f);
    plugin.set(kStutterMode, 0.0f);
}


bool exerciseTeacherCurriculum(DubstepSuite& plugin)
{
    float initialParameters[72] = {};
    if (plugin.numParams() != 72)
        return false;
    for (int i = 0; i < 72; ++i)
        initialParameters[i] = plugin.get(i);

    std::size_t stepsSeen = 0;
    std::size_t targetsSeen = 0;
    for (std::size_t lessonIndex = 0;
         lessonIndex < dubstep::teacher_catalog::kLessonCount; ++lessonIndex)
    {
        const auto& lesson = dubstep::teacher_catalog::kLessons[lessonIndex];
        if (!plugin.teacherBegin(lessonIndex))
            return false;
        for (std::size_t stepIndex = 0; stepIndex < lesson.stepCount; ++stepIndex)
        {
            const auto& step = lesson.steps[stepIndex];
            ++stepsSeen;
            targetsSeen += step.targetCount;
            if (!plugin.teacherMarkListened() || !plugin.teacherMarkExplained() ||
                !plugin.teacherMarkTried() || !plugin.teacherMarkCompared())
                return false;
            if (plugin.teacherCheck(false))
                return false;

            for (std::size_t targetIndex = 0; targetIndex < step.targetCount; ++targetIndex)
            {
                const auto& target = step.targets[targetIndex];
                const auto& parameter = plugin.param(target.parameterIndex);
                float value = 0.0f;
                switch (target.kind)
                {
                    case dubstep::TeacherParameterAdapter::TargetKind::Numeric:
                        value = target.numericValue;
                        break;
                    case dubstep::TeacherParameterAdapter::TargetKind::Boolean:
                        value = target.booleanValue ? 1.0f : 0.0f;
                        break;
                    case dubstep::TeacherParameterAdapter::TargetKind::Choice:
                    {
                        int choiceIndex = -1;
                        for (std::size_t choice = 0; choice < parameter.choices.size(); ++choice)
                            if (parameter.choices[choice] == target.choiceLabel)
                            {
                                choiceIndex = static_cast<int>(choice);
                                break;
                            }
                        if (choiceIndex < 0)
                            return false;
                        value = static_cast<float>(choiceIndex);
                        break;
                    }
                }
                plugin.set(target.parameterIndex, value);
                plugin.notifyHostParameterChanged(target.parameterIndex);
            }

            if (!plugin.teacherCheck(true))
                return false;
            const auto result = plugin.teacherContinue();
            if (stepIndex + 1 < lesson.stepCount)
            {
                if (result != dubstep::TeacherSession::Result::StepComplete)
                    return false;
                const float original = plugin.get(52);
                plugin.set(52, plugin.param(52).min);
                plugin.notifyHostParameterChanged(52);
                if (!plugin.teacherResetStep() || plugin.get(52) != original)
                    return false;
            }
            else if (result != dubstep::TeacherSession::Result::LessonComplete)
                return false;
        }
        plugin.teacherEnd();
    }
    // Leave the shared MIDI integration fixture exactly as it was.
    for (int i = 0; i < 72; ++i)
    {
        plugin.set(i, initialParameters[i]);
        plugin.notifyHostParameterChanged(i);
    }
    return stepsSeen == 23 && targetsSeen == 23;
}


bool exerciseLabController(DubstepSuite& plugin)
{
    constexpr std::size_t kCount = 72;
    if (plugin.numParams() != static_cast<int>(kCount))
        return false;

    dubstep::TeacherParameterAdapter adapter(plugin);
    dubstep::LabController<dubstep::TeacherParameterAdapter> lab(adapter);
    std::array<float, kCount> initial{};
    std::array<float, kCount> mutated{};
    std::array<float, kCount> restored{};
    std::array<dubstep::LabParameterSpec, dubstep::LabHistory::kMaxParameters> specs{};
    if (!adapter.capture(initial.data(), kCount) || !adapter.describeLabParameters(specs.data(), kCount))
        return false;
    if (specs[kRingModMode].kind != dubstep::LabParameterKind::Choice ||
        specs[kRingModMode].choiceCount != 2 ||
        specs[kRingModFrequency].kind != dubstep::LabParameterKind::Float ||
        specs[kRingModFrequency].minimum != 20.0f ||
        specs[kRingModFrequency].maximum != 2000.0f)
        return false;

    if (!lab.begin() || !lab.saveA())
        return false;
    const std::uint8_t selected[] = {
        static_cast<std::uint8_t>(kRingModMode),
        static_cast<std::uint8_t>(kRingModFrequency)
    };
    if (!lab.mutateSelected(selected, 2, 1.0f, 0x2468ace1u) ||
        !adapter.capture(mutated.data(), kCount))
        return false;
    if (mutated[kRingModMode] != 1.0f ||
        mutated[kRingModFrequency] < 20.0f || mutated[kRingModFrequency] > 2000.0f ||
        std::fabs(mutated[kRingModFrequency] - initial[kRingModFrequency]) < 0.01f)
        return false;
    for (std::size_t i = 0; i < kCount; ++i)
    {
        if (i == static_cast<std::size_t>(kRingModMode) ||
            i == static_cast<std::size_t>(kRingModFrequency))
            continue;
        if (std::fabs(mutated[i] - initial[i]) > 1.0e-4f * (1.0f + std::fabs(initial[i])))
            return false;
    }

    if (!lab.saveB() || !lab.undo() || !adapter.capture(restored.data(), kCount))
        return false;
    for (std::size_t i = 0; i < kCount; ++i)
        if (std::fabs(restored[i] - initial[i]) > 1.0e-4f * (1.0f + std::fabs(initial[i])))
            return false;

    if (!lab.redo() || !adapter.capture(restored.data(), kCount))
        return false;
    for (std::size_t i = 0; i < kCount; ++i)
        if (std::fabs(restored[i] - mutated[i]) > 1.0e-4f * (1.0f + std::fabs(mutated[i])))
            return false;

    if (!lab.recallA() || !lab.recallB() || !adapter.capture(restored.data(), kCount))
        return false;
    for (std::size_t i = 0; i < kCount; ++i)
        if (std::fabs(restored[i] - mutated[i]) > 1.0e-4f * (1.0f + std::fabs(mutated[i])))
            return false;

    lab.end();
    return adapter.restore(initial.data(), kCount);
}


void renderSamples(DubstepSuite& plugin, const mpc::MidiEvent* events,
                   int eventCount, float* destination, int blocks = 8)
{
    for (int block = 0; block < blocks; ++block)
    {
        float left[512] = {};
        float right[512] = {};
        float* outputs[2] = {left, right};
        mpc::ProcessContext context;
        context.outputs = outputs;
        context.numOutputs = 2;
        context.numFrames = 512;
        context.midi = block == 0 ? events : nullptr;
        context.numMidiEvents = block == 0 ? eventCount : 0;
        context.sampleRate = 44100.0;
        plugin.process(context);
        for (int i = 0; i < 512; ++i)
            destination[block * 512 + i] = left[i];
    }
}

bool exercisePhaser(DubstepSuite& plugin)
{
    constexpr int kFrames = 16384;
    constexpr int kBlocks = kFrames / 512;
    float dry[kFrames] = {};
    float wet[kFrames] = {};
    const mpc::MidiEvent note = mpc::MidiEvent::noteOn(0, 45, 115);

    plugin.set(kMaster, 0.0f);
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kOscAWave, 2.0f);
    plugin.set(kAttack, 1.0f);
    plugin.set(kDecay, 1.0f);
    plugin.set(kSustain, 100.0f);
    plugin.set(kRelease, 1.0f);
    plugin.set(kFilterAMode, 0.0f);
    plugin.set(kFilterACutoff, 18000.0f);
    plugin.set(kFilterAResonance, 0.0f);
    plugin.set(kFilterBMode, 0.0f);
    plugin.set(kFmAmount, 0.0f);
    plugin.set(kDrive, 0.0f);
    plugin.set(kWahMode, 0.0f);
    plugin.set(kFormantMode, 0.0f);
    plugin.set(kLfo2Rate, 0.7f);
    plugin.set(kLfo2Shape, 1.0f);
    plugin.set(kLfo2Target, 0.0f);
    plugin.set(kLfo2Sync, 0.0f);
    plugin.set(kPhaserDepth, 100.0f);
    plugin.set(kPhaserFeedback, 95.0f);
    plugin.set(kPhaserMix, 75.0f);

    plugin.set(kPhaserMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kPhaserMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);

    double differenceEnergy = 0.0;
    double wetEnergy = 0.0;
    float peak = 0.0f;
    double mean = 0.0;
    for (int i = 0; i < kFrames; ++i)
    {
        if (!std::isfinite(wet[i]))
            return false;
        differenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
        wetEnergy += static_cast<double>(wet[i]) * wet[i];
        peak = std::max(peak, std::fabs(wet[i]));
        if (i >= 4096)
            mean += wet[i];
    }
    const double differenceRms = std::sqrt(differenceEnergy / kFrames);
    const double wetRms = std::sqrt(wetEnergy / kFrames);
    mean /= (kFrames - 4096);
    if (differenceRms < 0.001 || wetRms < 0.0001 || peak > 0.999f || std::fabs(mean) > 0.03)
    {
        std::fprintf(stderr, "Phaser wet render metrics: diff=%g rms=%g peak=%g dc=%g\\n", differenceRms, wetRms, peak, mean);
        return false;
    }

    // Dedicated Depth must change the sweep independently of LFO 2 rate/shape.
    plugin.set(kPhaserDepth, 20.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    double depthDifferenceEnergy = 0.0;
    for (int i = 0; i < kFrames; ++i)
        depthDifferenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
    if (std::sqrt(depthDifferenceEnergy / kFrames) < 0.001)
        return false;

    // Exact sub bypass: when A/B are silent, Phaser On must not touch the sub.
    plugin.set(kOscALevel, 0.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 100.0f);
    plugin.set(kPhaserMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kPhaserMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);
    float maxSubDelta = 0.0f;
    for (int i = 0; i < kFrames; ++i)
        maxSubDelta = std::max(maxSubDelta, std::fabs(wet[i] - dry[i]));
    if (maxSubDelta > 1.0e-7f)
    {
        double dryRms = 0.0, wetRmsSub = 0.0;
        for (int i = 0; i < kFrames; ++i) { dryRms += static_cast<double>(dry[i]) * dry[i]; wetRmsSub += static_cast<double>(wet[i]) * wet[i]; }
        dryRms = std::sqrt(dryRms / kFrames); wetRmsSub = std::sqrt(wetRmsSub / kFrames);
        std::fprintf(stderr, "Phaser changed sub-only render: max delta=%g dry=%g wet=%g A=%g B=%g Sub=%g\\n", maxSubDelta, dryRms, wetRmsSub, plugin.get(kOscALevel), plugin.get(kOscBLevel), plugin.get(kSubLevel));
        std::fprintf(stderr, "Phaser params mode=%g depth=%g feedback=%g mix=%g formant=%g wah=%g LFO2 target=%g\\n", plugin.get(kPhaserMode), plugin.get(kPhaserDepth), plugin.get(kPhaserFeedback), plugin.get(kPhaserMix), plugin.get(kFormantMode), plugin.get(kWahMode), plugin.get(kLfo2Target));
        return false;
    }

    // Four simultaneous voices at maximum feedback remain finite and bounded.
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kPhaserDepth, 100.0f);
    plugin.set(kPhaserMode, 1.0f);
    plugin.reset();
    const mpc::MidiEvent chord[] = {
        mpc::MidiEvent::noteOn(0, 36, 110),
        mpc::MidiEvent::noteOn(0, 43, 110),
        mpc::MidiEvent::noteOn(0, 48, 110),
        mpc::MidiEvent::noteOn(0, 55, 110)
    };
    renderSamples(plugin, chord, 4, wet, kBlocks);
    for (int i = 0; i < kFrames; ++i)
        if (!std::isfinite(wet[i]) || std::fabs(wet[i]) > 8.0f)
        {
            std::fprintf(stderr, "Phaser four-voice render invalid at %d: %g\\n", i, wet[i]);
            return false;
        }
    return true;
}


bool exerciseFlanger(DubstepSuite& plugin)
{
    constexpr int kFrames = 16384;
    constexpr int kBlocks = kFrames / 512;
    float dry[kFrames] = {};
    float wet[kFrames] = {};
    const mpc::MidiEvent note = mpc::MidiEvent::noteOn(0, 45, 115);

    plugin.set(kMaster, 0.0f);
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kOscAWave, 2.0f);
    plugin.set(kAttack, 1.0f);
    plugin.set(kDecay, 1.0f);
    plugin.set(kSustain, 100.0f);
    plugin.set(kRelease, 1.0f);
    plugin.set(kFilterAMode, 0.0f);
    plugin.set(kFilterACutoff, 18000.0f);
    plugin.set(kFilterAResonance, 0.0f);
    plugin.set(kFilterBMode, 0.0f);
    plugin.set(kFmAmount, 0.0f);
    plugin.set(kDrive, 0.0f);
    plugin.set(kWahMode, 0.0f);
    plugin.set(kFormantMode, 0.0f);
    plugin.set(kPhaserMode, 0.0f);
    plugin.set(kLfo2Rate, 0.7f);
    plugin.set(kLfo2Shape, 1.0f);
    plugin.set(kLfo2Target, 0.0f);
    plugin.set(kLfo2Sync, 0.0f);
    plugin.set(kFlangerDepth, 100.0f);
    plugin.set(kFlangerFeedback, 85.0f);
    plugin.set(kFlangerMix, 75.0f);

    plugin.set(kFlangerMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kFlangerMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);

    double differenceEnergy = 0.0;
    double wetEnergy = 0.0;
    float peak = 0.0f;
    double mean = 0.0;
    for (int i = 0; i < kFrames; ++i)
    {
        if (!std::isfinite(wet[i]))
            return false;
        differenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
        wetEnergy += static_cast<double>(wet[i]) * wet[i];
        peak = std::max(peak, std::fabs(wet[i]));
        if (i >= 4096)
            mean += wet[i];
    }
    const double differenceRms = std::sqrt(differenceEnergy / kFrames);
    const double wetRms = std::sqrt(wetEnergy / kFrames);
    mean /= (kFrames - 4096);
    if (differenceRms < 0.001 || wetRms < 0.0001 || peak > 0.999f || std::fabs(mean) > 0.03)
    {
        std::fprintf(stderr, "Flanger wet render metrics: diff=%g rms=%g peak=%g dc=%g\n",
                     differenceRms, wetRms, peak, mean);
        return false;
    }

    // Dedicated Depth must change the delay sweep independently of LFO 2 rate/shape.
    plugin.set(kFlangerDepth, 20.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    double depthDifferenceEnergy = 0.0;
    for (int i = 0; i < kFrames; ++i)
        depthDifferenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
    if (std::sqrt(depthDifferenceEnergy / kFrames) < 0.001)
        return false;

    // Exact sub bypass: when A/B are silent, Flanger On must not touch the sub.
    plugin.set(kOscALevel, 0.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 100.0f);
    plugin.set(kFlangerMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kFlangerMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);
    float maxSubDelta = 0.0f;
    for (int i = 0; i < kFrames; ++i)
        maxSubDelta = std::max(maxSubDelta, std::fabs(wet[i] - dry[i]));
    if (maxSubDelta > 1.0e-7f)
    {
        std::fprintf(stderr, "Flanger changed sub-only render: max delta=%g\n", maxSubDelta);
        return false;
    }

    // Four simultaneous voices at maximum feedback remain finite and bounded.
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kFlangerDepth, 100.0f);
    plugin.set(kFlangerFeedback, 85.0f);
    plugin.set(kFlangerMix, 100.0f);
    plugin.set(kFlangerMode, 1.0f);
    plugin.reset();
    const mpc::MidiEvent chord[] = {
        mpc::MidiEvent::noteOn(0, 36, 110),
        mpc::MidiEvent::noteOn(0, 43, 110),
        mpc::MidiEvent::noteOn(0, 48, 110),
        mpc::MidiEvent::noteOn(0, 55, 110)
    };
    renderSamples(plugin, chord, 4, wet, kBlocks);
    for (int i = 0; i < kFrames; ++i)
        if (!std::isfinite(wet[i]) || std::fabs(wet[i]) > 8.0f)
        {
            std::fprintf(stderr, "Flanger four-voice render invalid at %d: %g\n", i, wet[i]);
            return false;
        }
    return true;
}


bool exerciseBitcrush(DubstepSuite& plugin)
{
    constexpr int kFrames = 16384;
    constexpr int kBlocks = kFrames / 512;
    float dry[kFrames] = {};
    float wet[kFrames] = {};
    const mpc::MidiEvent note = mpc::MidiEvent::noteOn(0, 45, 115);

    plugin.set(kMaster, 0.0f);
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kOscAWave, 2.0f);
    plugin.set(kAttack, 1.0f);
    plugin.set(kDecay, 1.0f);
    plugin.set(kSustain, 100.0f);
    plugin.set(kRelease, 1.0f);
    plugin.set(kFilterAMode, 0.0f);
    plugin.set(kFilterACutoff, 18000.0f);
    plugin.set(kFilterAResonance, 0.0f);
    plugin.set(kFilterBMode, 0.0f);
    plugin.set(kFmAmount, 0.0f);
    plugin.set(kDrive, 0.0f);
    plugin.set(kWahMode, 0.0f);
    plugin.set(kFormantMode, 0.0f);
    plugin.set(kPhaserMode, 0.0f);
    plugin.set(kFlangerMode, 0.0f);
    plugin.set(kBitcrushBits, 4.0f);
    plugin.set(kBitcrushRate, 4000.0f);
    plugin.set(kBitcrushMix, 100.0f);

    plugin.set(kBitcrushMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kBitcrushMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);

    double differenceEnergy = 0.0;
    double wetEnergy = 0.0;
    float peak = 0.0f;
    double mean = 0.0;
    for (int i = 0; i < kFrames; ++i)
    {
        if (!std::isfinite(wet[i]))
            return false;
        differenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
        wetEnergy += static_cast<double>(wet[i]) * wet[i];
        peak = std::max(peak, std::fabs(wet[i]));
        if (i >= 4096)
            mean += wet[i];
    }
    const double differenceRms = std::sqrt(differenceEnergy / kFrames);
    const double wetRms = std::sqrt(wetEnergy / kFrames);
    mean /= (kFrames - 4096);
    if (differenceRms < 0.001 || wetRms < 0.0001 || peak > 0.999f || std::fabs(mean) > 0.03)
    {
        std::fprintf(stderr, "Bitcrush wet render metrics: diff=%g rms=%g peak=%g dc=%g\n",
                     differenceRms, wetRms, peak, mean);
        return false;
    }

    // Bit depth and sample rate must each make a measurable, independent change.
    plugin.set(kBitcrushBits, 16.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    double bitDifferenceEnergy = 0.0;
    for (int i = 0; i < kFrames; ++i)
        bitDifferenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
    if (std::sqrt(bitDifferenceEnergy / kFrames) < 0.001)
        return false;

    plugin.set(kBitcrushBits, 8.0f);
    plugin.set(kBitcrushRate, 1000.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kBitcrushRate, 48000.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);
    double rateDifferenceEnergy = 0.0;
    for (int i = 0; i < kFrames; ++i)
        rateDifferenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
    if (std::sqrt(rateDifferenceEnergy / kFrames) < 0.001)
        return false;

    // Exact sub bypass: Bitcrush On must not touch the dedicated sub.
    plugin.set(kOscALevel, 0.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 100.0f);
    plugin.set(kBitcrushMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kBitcrushMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);
    float maxSubDelta = 0.0f;
    for (int i = 0; i < kFrames; ++i)
        maxSubDelta = std::max(maxSubDelta, std::fabs(wet[i] - dry[i]));
    if (maxSubDelta > 1.0e-7f)
    {
        std::fprintf(stderr, "Bitcrush changed sub-only render: max delta=%g\n", maxSubDelta);
        return false;
    }

    // Four simultaneous voices at the most aggressive bit/rate settings stay bounded.
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kBitcrushBits, 4.0f);
    plugin.set(kBitcrushRate, 500.0f);
    plugin.set(kBitcrushMix, 100.0f);
    plugin.set(kBitcrushMode, 1.0f);
    plugin.reset();
    const mpc::MidiEvent chord[] = {
        mpc::MidiEvent::noteOn(0, 36, 110),
        mpc::MidiEvent::noteOn(0, 43, 110),
        mpc::MidiEvent::noteOn(0, 48, 110),
        mpc::MidiEvent::noteOn(0, 55, 110)
    };
    renderSamples(plugin, chord, 4, wet, kBlocks);
    for (int i = 0; i < kFrames; ++i)
        if (!std::isfinite(wet[i]) || std::fabs(wet[i]) > 8.0f)
        {
            std::fprintf(stderr, "Bitcrush four-voice render invalid at %d: %g\n", i, wet[i]);
            return false;
        }
    return true;
}



bool exerciseBeatRepeat(DubstepSuite& plugin)
{
    constexpr int kBlock = 256;
    constexpr int kLoopSamples = 6000; // 1/16 at 120 BPM / 48 kHz.
    constexpr int kTotalSamples = kLoopSamples * 2;
    constexpr double sampleRate = 48000.0;
    constexpr double bpm = 120.0;
    std::array<float, kLoopSamples> firstLeft{};
    std::array<float, kLoopSamples> firstRight{};
    std::array<float, kBlock> outputLeft{};
    std::array<float, kBlock> outputRight{};
    const mpc::MidiEvent note = mpc::MidiEvent::noteOn(0, 48, 115);

    configure(plugin);
    plugin.set(kStutterMode, 1.0f);
    plugin.set(kStutterDivision, 0.0f);
    plugin.set(kStutterMix, 100.0f);
    plugin.reset();

    double ppq = 0.0;
    float maxRepeatDelta = 0.0f;
    for (int base = 0; base < kTotalSamples; base += kBlock)
    {
        const int frames = std::min(kBlock, kTotalSamples - base);
        float* outputs[2] = {outputLeft.data(), outputRight.data()};
        mpc::ProcessContext context;
        context.outputs = outputs;
        context.numOutputs = 2;
        context.numFrames = frames;
        context.midi = base == 0 ? &note : nullptr;
        context.numMidiEvents = base == 0 ? 1 : 0;
        context.sampleRate = sampleRate;
        context.transport.valid = true;
        context.transport.playing = true;
        context.transport.tempoValid = true;
        context.transport.ppqValid = true;
        context.transport.bpm = bpm;
        context.transport.ppqPos = ppq;
        context.transport.samplePos = static_cast<double>(base);
        plugin.process(context);

        for (int i = 0; i < frames; ++i)
        {
            const int absolute = base + i;
            if (absolute < kLoopSamples)
            {
                firstLeft[static_cast<std::size_t>(absolute)] = outputLeft[static_cast<std::size_t>(i)];
                firstRight[static_cast<std::size_t>(absolute)] = outputRight[static_cast<std::size_t>(i)];
            }
            else
            {
                const int loopIndex = absolute - kLoopSamples;
                if (loopIndex >= static_cast<int>(dubstep::BeatRepeat::kCrossfadeSamples))
                {
                    maxRepeatDelta = std::max(maxRepeatDelta,
                        std::fabs(outputLeft[static_cast<std::size_t>(i)] -
                                  firstLeft[static_cast<std::size_t>(loopIndex)]));
                    maxRepeatDelta = std::max(maxRepeatDelta,
                        std::fabs(outputRight[static_cast<std::size_t>(i)] -
                                  firstRight[static_cast<std::size_t>(loopIndex)]));
                }
            }
        }
        ppq += static_cast<double>(frames) * bpm / (60.0 * sampleRate);
    }

    plugin.set(kStutterMode, 0.0f);
    plugin.reset();
    if (maxRepeatDelta > 1.0e-5f)
    {
        std::fprintf(stderr, "Beat Repeat did not reproduce captured stereo loop: max delta=%g\n",
                     maxRepeatDelta);
        return false;
    }
    return true;
}

bool exerciseRingMod(DubstepSuite& plugin)
{
    constexpr int kFrames = 16384;
    constexpr int kBlocks = kFrames / 512;
    float dry[kFrames] = {};
    float wet[kFrames] = {};
    const mpc::MidiEvent note = mpc::MidiEvent::noteOn(0, 45, 115);

    plugin.set(kMaster, 0.0f);
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kOscAWave, 0.0f);
    plugin.set(kAttack, 1.0f);
    plugin.set(kDecay, 1.0f);
    plugin.set(kSustain, 100.0f);
    plugin.set(kRelease, 1.0f);
    plugin.set(kFilterAMode, 0.0f);
    plugin.set(kFilterACutoff, 18000.0f);
    plugin.set(kFilterAResonance, 0.0f);
    plugin.set(kFilterBMode, 0.0f);
    plugin.set(kFmAmount, 0.0f);
    plugin.set(kDrive, 0.0f);
    plugin.set(kWahMode, 0.0f);
    plugin.set(kFormantMode, 0.0f);
    plugin.set(kPhaserMode, 0.0f);
    plugin.set(kFlangerMode, 0.0f);
    plugin.set(kBitcrushMode, 0.0f);
    plugin.set(kRingModFrequency, 110.0f);
    plugin.set(kRingModBias, 0.0f);
    plugin.set(kRingModMix, 100.0f);

    plugin.set(kRingModMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kRingModMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);

    double differenceEnergy = 0.0;
    double wetEnergy = 0.0;
    float peak = 0.0f;
    for (int i = 0; i < kFrames; ++i)
    {
        if (!std::isfinite(wet[i]))
            return false;
        differenceEnergy += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
        wetEnergy += static_cast<double>(wet[i]) * wet[i];
        peak = std::max(peak, std::fabs(wet[i]));
    }
    const double differenceRms = std::sqrt(differenceEnergy / kFrames);
    const double wetRms = std::sqrt(wetEnergy / kFrames);
    if (differenceRms < 0.001 || wetRms < 0.0001 || peak > 0.999f)
    {
        std::fprintf(stderr, "Ring Mod wet render metrics: diff=%g rms=%g peak=%g\n",
                     differenceRms, wetRms, peak);
        return false;
    }

    // Frequency and bias each produce an independent audible change.
    plugin.set(kRingModFrequency, 20.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kRingModFrequency, 2000.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);
    double frequencyDifference = 0.0;
    for (int i = 0; i < kFrames; ++i)
        frequencyDifference += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
    if (std::sqrt(frequencyDifference / kFrames) < 0.001)
        return false;

    plugin.set(kRingModFrequency, 440.0f);
    plugin.set(kRingModBias, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kRingModBias, 100.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);
    double biasDifference = 0.0;
    for (int i = 0; i < kFrames; ++i)
        biasDifference += static_cast<double>(wet[i] - dry[i]) * (wet[i] - dry[i]);
    if (std::sqrt(biasDifference / kFrames) < 0.001)
        return false;

    // Exact sub bypass: Ring Mod is before clean-sub summing.
    plugin.set(kOscALevel, 0.0f);
    plugin.set(kOscBLevel, 0.0f);
    plugin.set(kSubLevel, 100.0f);
    plugin.set(kRingModMode, 0.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, dry, kBlocks);
    plugin.set(kRingModMode, 1.0f);
    plugin.reset();
    renderSamples(plugin, &note, 1, wet, kBlocks);
    float maxSubDelta = 0.0f;
    for (int i = 0; i < kFrames; ++i)
        maxSubDelta = std::max(maxSubDelta, std::fabs(wet[i] - dry[i]));
    if (maxSubDelta > 1.0e-7f)
    {
        std::fprintf(stderr, "Ring Mod changed sub-only render: max delta=%g\n", maxSubDelta);
        return false;
    }

    // Four voices at the highest carrier frequency and full unipolar bias stay bounded.
    plugin.set(kOscALevel, 100.0f);
    plugin.set(kSubLevel, 0.0f);
    plugin.set(kRingModFrequency, 2000.0f);
    plugin.set(kRingModBias, 100.0f);
    plugin.set(kRingModMix, 100.0f);
    plugin.set(kRingModMode, 1.0f);
    plugin.reset();
    const mpc::MidiEvent chord[] = {
        mpc::MidiEvent::noteOn(0, 36, 110),
        mpc::MidiEvent::noteOn(0, 43, 110),
        mpc::MidiEvent::noteOn(0, 48, 110),
        mpc::MidiEvent::noteOn(0, 55, 110)
    };
    renderSamples(plugin, chord, 4, wet, kBlocks);
    for (int i = 0; i < kFrames; ++i)
        if (!std::isfinite(wet[i]) || std::fabs(wet[i]) > 8.0f)
        {
            std::fprintf(stderr, "Ring Mod four-voice render invalid at %d: %g\n", i, wet[i]);
            return false;
        }
    return true;
}

} // namespace

int main()
{
    DubstepSuite plugin;
    plugin.prepare(44100.0, 512);
    configure(plugin);
    plugin.reset();

    // Exercise Teacher against the real 72-parameter plugin and pinned SDK adapter.
    if (!exerciseTeacherCurriculum(plugin))
    {
        std::fprintf(stderr, "Teacher runtime curriculum integration failed\n");
        return 61;
    }
    configure(plugin);
    plugin.reset();

    if (!exerciseLabController(plugin))
    {
        std::fprintf(stderr, "72-parameter Lab SDK metadata, A/B or undo/redo integration failed\n");
        return 66;
    }
    configure(plugin);
    plugin.reset();

    if (!exerciseBeatRepeat(plugin))
    {
        std::fprintf(stderr, "Beat Repeat synthetic transport integration failed\n");
        return 67;
    }
    configure(plugin);
    plugin.reset();

    if (!exercisePhaser(plugin))
    {
        std::fprintf(stderr, "Phaser render, sub bypass or four-voice stability test failed\n");
        return 62;
    }
    configure(plugin);
    plugin.reset();

    if (!exerciseFlanger(plugin))
    {
        std::fprintf(stderr, "Flanger render, sub bypass or four-voice stability test failed\n");
        return 63;
    }
    configure(plugin);
    plugin.reset();

    if (!exerciseBitcrush(plugin))
    {
        std::fprintf(stderr, "Bitcrush render, sub bypass or four-voice stability test failed\n");
        return 64;
    }
    configure(plugin);
    plugin.reset();

    if (!exerciseRingMod(plugin))
    {
        std::fprintf(stderr, "Ring Mod render, frequency/bias, sub bypass or four-voice test failed\n");
        return 65;
    }
    configure(plugin);
    plugin.reset();

    // Negative plugin-level offsets clamp to the start of the current block.
    plugin.reset();
    const mpc::MidiEvent negativeOffsetNote = mpc::MidiEvent::noteOn(0, 60, 110, -12);
    if (renderBlock(plugin, &negativeOffsetNote, 1, 128) < 1.0e-3) return 41;

    // An event beyond this block is deferred to its boundary, then rendered
    // at the start of the next callback rather than discarded.
    plugin.reset();
    const mpc::MidiEvent beyondBlockNote = mpc::MidiEvent::noteOn(0, 60, 110, 140);
    if (renderBlock(plugin, &beyondBlockNote, 1, 128) > 1.0e-8) return 42;
    if (renderBlock(plugin, nullptr, 0, 128) < 1.0e-3) return 43;

    // Keep the following sample-offset assertion independent of these voices.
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

    // Exercise the real plugin renderer with several legal host block sizes.
    // The MIDI event must leave the pre-offset samples silent in every block.
    const int blockSizes[] = {64, 128, 256, 511};
    for (int blockSize : blockSizes)
    {
        plugin.reset();
        const mpc::MidiEvent variableBlockNote = mpc::MidiEvent::noteOn(7, 62, 110, 8);
        float variableLeft[512] = {};
        float variableRight[512] = {};
        float* variableOutputs[2] = {variableLeft, variableRight};
        mpc::ProcessContext variableContext;
        variableContext.outputs = variableOutputs;
        variableContext.numOutputs = 2;
        variableContext.numFrames = blockSize;
        variableContext.midi = &variableBlockNote;
        variableContext.numMidiEvents = 1;
        variableContext.sampleRate = 44100.0;
        plugin.process(variableContext);
        if (rms(variableLeft, 8) > 1.0e-8 ||
            rms(variableLeft + 8, blockSize - 8) < 1.0e-4)
        {
            std::fprintf(stderr, "variable block MIDI offset failed: frames=%d after=%g\\n",
                         blockSize, rms(variableLeft + 8, blockSize - 8));
            return 17;
        }
    }

    // An event exactly at numFrames is handled after this block's audio and
    // must become audible at the start of the following block.
    plugin.reset();
    const mpc::MidiEvent blockEndNote = mpc::MidiEvent::noteOn(8, 60, 110, 64);
    float endLeft[64] = {};
    float endRight[64] = {};
    float* endOutputs[2] = {endLeft, endRight};
    mpc::ProcessContext endContext;
    endContext.outputs = endOutputs;
    endContext.numOutputs = 2;
    endContext.numFrames = 64;
    endContext.midi = &blockEndNote;
    endContext.numMidiEvents = 1;
    endContext.sampleRate = 44100.0;
    plugin.process(endContext);
    if (rms(endLeft, 64) > 1.0e-8 ||
        renderBlock(plugin, nullptr, 0, 64) < 1.0e-4)
    {
        std::fprintf(stderr, "block-end MIDI event was not deferred to next block\\n");
        return 18;
    }

    // Events at the same sample are processed in their supplied order.
    // Note On followed by CC120 at the same offset must end silent.
    plugin.reset();
    const mpc::MidiEvent sameSampleKill[] = {
        mpc::MidiEvent::noteOn(9, 60, 110, 16),
        mpc::MidiEvent::cc(9, 120, 0, 16)
    };
    if (renderBlock(plugin, sameSampleKill, 2, 128) > 1.0e-8)
    {
        std::fprintf(stderr, "same-sample MIDI order (Note On then CC120) failed\\n");
        return 19;
    }

    // Reversing the same-sample order must leave the newly-started note audible.
    plugin.reset();
    const mpc::MidiEvent sameSampleStart[] = {
        mpc::MidiEvent::cc(9, 120, 0, 16),
        mpc::MidiEvent::noteOn(9, 60, 110, 16)
    };
    float sameLeft[128] = {};
    float sameRight[128] = {};
    float* sameOutputs[2] = {sameLeft, sameRight};
    mpc::ProcessContext sameContext;
    sameContext.outputs = sameOutputs;
    sameContext.numOutputs = 2;
    sameContext.numFrames = 128;
    sameContext.midi = sameSampleStart;
    sameContext.numMidiEvents = 2;
    sameContext.sampleRate = 44100.0;
    plugin.process(sameContext);
    if (rms(sameLeft, 16) > 1.0e-8 || rms(sameLeft + 16, 112) < 1.0e-4)
    {
        std::fprintf(stderr, "same-sample MIDI order (CC120 then Note On) failed\\n");
        return 20;
    }

    // Stress legal parameter extremes at several sample rates and block sizes.
    // The test checks finite output and a deliberately generous peak ceiling;
    // it does not claim subjective sound quality or hardware performance.
    const double stressRates[] = {32000.0, 44100.0, 48000.0, 96000.0};
    const int stressBlocks[] = {1, 16, 64, 127, 256, 511};
    for (double rate : stressRates)
    {
        plugin.set(kMaster, 6.0f);
        plugin.set(kOscALevel, 100.0f);
        plugin.set(kOscBLevel, 100.0f);
        plugin.set(kSubLevel, 100.0f);
        plugin.set(kFmAmount, 100.0f);
        plugin.set(kFmRatio, 8.0f);
        plugin.set(kAttack, 5000.0f);
        plugin.set(kDecay, 5000.0f);
        plugin.set(kSustain, 100.0f);
        plugin.set(kRelease, 5000.0f);
        plugin.set(kFilterACutoff, static_cast<float>(std::min(18000.0, rate * 0.4)));
        plugin.set(kFilterAResonance, 100.0f);
        plugin.set(kFilterBMode, 1.0f);
        plugin.set(kFilterBCutoff, static_cast<float>(std::min(18000.0, rate * 0.4)));
        plugin.set(kFilterBResonance, 100.0f);
        plugin.set(kDrive, 100.0f);
        plugin.set(kDriveCharacter, 1.0f);
        plugin.prepare(rate, 512);
        const mpc::MidiEvent stressNote = mpc::MidiEvent::noteOn(10, 48, 127);
        for (int frames : stressBlocks)
        {
            float stressLeft[512] = {};
            float stressRight[512] = {};
            float* stressOutputs[2] = {stressLeft, stressRight};
            mpc::ProcessContext stressContext;
            stressContext.outputs = stressOutputs;
            stressContext.numOutputs = 2;
            stressContext.numFrames = frames;
            stressContext.midi = frames == 1 ? &stressNote : nullptr;
            stressContext.numMidiEvents = frames == 1 ? 1 : 0;
            stressContext.sampleRate = rate;
            plugin.process(stressContext);
            for (int n = 0; n < frames; ++n)
            {
                if (!std::isfinite(stressLeft[n]) || !std::isfinite(stressRight[n]) ||
                    std::abs(stressLeft[n]) > 8.0f || std::abs(stressRight[n]) > 8.0f)
                {
                    std::fprintf(stderr, "non-finite or unbounded output at rate=%g frames=%d sample=%d L=%g R=%g\\n",
                                 rate, frames, n, stressLeft[n], stressRight[n]);
                    return 21;
                }
            }
        }
    }

    // Exercise the pinned SDK VST adapter, not only direct ProcessContext calls.
    // The SDK contract clamps negative offsets to zero and offsets at/after the
    // block end to the final valid sample before dispatching to the plugin.
    {
        DubstepSuite adapterNegative;
        configure(adapterNegative);
        adapterNegative.internalSetSampleRate(44100.0);
        adapterNegative.internalSetBlockSize(128);
        adapterNegative.internalResume();

        VstMidiEvent negativeEvent{};
        negativeEvent.type = kVstMidiType;
        negativeEvent.byteSize = sizeof(VstMidiEvent);
        negativeEvent.deltaFrames = -16;
        negativeEvent.midiData[0] = static_cast<char>(0x90);
        negativeEvent.midiData[1] = 60;
        negativeEvent.midiData[2] = 110;
        VstEvents negativeEvents{};
        negativeEvents.numEvents = 1;
        negativeEvents.events[0] = reinterpret_cast<VstEvent*>(&negativeEvent);
        adapterNegative.internalAddMidi(&negativeEvents);

        float negativeLeft[128] = {};
        float negativeRight[128] = {};
        float* negativeOutputs[2] = {negativeLeft, negativeRight};
        adapterNegative.internalProcess(nullptr, negativeOutputs, 128);
        if (rms(negativeLeft, 128) < 1.0e-3)
        {
            std::fprintf(stderr, "SDK adapter did not clamp negative MIDI offset to block start\\n");
            return 23;
        }
    }

    {
        DubstepSuite adapterPastEnd;
        configure(adapterPastEnd);
        adapterPastEnd.internalSetSampleRate(44100.0);
        adapterPastEnd.internalSetBlockSize(128);
        adapterPastEnd.internalResume();

        VstMidiEvent lateEvent{};
        lateEvent.type = kVstMidiType;
        lateEvent.byteSize = sizeof(VstMidiEvent);
        lateEvent.deltaFrames = 128;
        lateEvent.midiData[0] = static_cast<char>(0x90);
        lateEvent.midiData[1] = 60;
        lateEvent.midiData[2] = 110;
        VstEvents lateEvents{};
        lateEvents.numEvents = 1;
        lateEvents.events[0] = reinterpret_cast<VstEvent*>(&lateEvent);
        adapterPastEnd.internalAddMidi(&lateEvents);

        float lateLeft[128] = {};
        float lateRight[128] = {};
        float* lateOutputs[2] = {lateLeft, lateRight};
        adapterPastEnd.internalProcess(nullptr, lateOutputs, 128);
        if (rms(lateLeft, 127) > 1.0e-8)
        {
            std::fprintf(stderr, "SDK adapter dispatched a block-end event before its clamped sample\\n");
            return 24;
        }

        float nextLeft[128] = {};
        float nextRight[128] = {};
        float* nextOutputs[2] = {nextLeft, nextRight};
        adapterPastEnd.internalProcess(nullptr, nextOutputs, 128);
        if (rms(nextLeft, 128) < 1.0e-3)
        {
            std::fprintf(stderr, "SDK adapter did not dispatch an out-of-range event at the final valid sample\\n");
            return 25;
        }
    }

    // Malformed host contexts must not dereference absent output or MIDI buffers.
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
    if (rms(guardedLeft, 128) > 1.0e-8 || rms(guardedRight, 128) > 1.0e-8) return 30;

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
    if (rms(monoLeft, 128) < 1.0e-3) return 31;

    // A missing primary output must not write through the valid secondary pointer.
    plugin.reset();
    float unusedRight[128] = {};
    float* invalidOutputs[2] = {nullptr, unusedRight};
    mpc::ProcessContext invalidOutputContext;
    invalidOutputContext.outputs = invalidOutputs;
    invalidOutputContext.numOutputs = 2;
    invalidOutputContext.numFrames = 128;
    invalidOutputContext.sampleRate = 44100.0;
    plugin.process(invalidOutputContext);
    if (rms(unusedRight, 128) > 1.0e-8) return 32;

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
    if (renderBlock(plugin, nullptr, 0) < 1.0e-3) return 33;

    // Negative frame counts must not dispatch MIDI or write output.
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
    if (negativeFrameLeft[0] != 0.25f) return 34;
    if (renderBlock(plugin, nullptr, 0) > 1.0e-8) return 35;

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
    if (rms(negativeEventLeft, 128) > 1.0e-8) return 36;

    // The steady-state audio callback must not allocate from the C++ heap,
    // including four-voice Phaser, Flanger, Bitcrush, Ring Mod and transport-synced Beat Repeat.
    // Preparation and parameter setup happen before tracking is enabled.
    plugin.set(kPhaserMode, 1.0f);
    plugin.set(kPhaserDepth, 100.0f);
    plugin.set(kPhaserFeedback, 95.0f);
    plugin.set(kPhaserMix, 75.0f);
    plugin.set(kFlangerMode, 1.0f);
    plugin.set(kFlangerDepth, 100.0f);
    plugin.set(kFlangerFeedback, 85.0f);
    plugin.set(kFlangerMix, 100.0f);
    plugin.set(kBitcrushMode, 1.0f);
    plugin.set(kBitcrushBits, 4.0f);
    plugin.set(kBitcrushRate, 500.0f);
    plugin.set(kBitcrushMix, 100.0f);
    plugin.set(kRingModMode, 1.0f);
    plugin.set(kRingModFrequency, 2000.0f);
    plugin.set(kRingModBias, 100.0f);
    plugin.set(kRingModMix, 100.0f);
    plugin.set(kStutterMode, 1.0f);
    plugin.set(kStutterDivision, 0.0f);
    plugin.set(kStutterMix, 100.0f);
    plugin.reset();
    const mpc::MidiEvent allocationProbe[] = {
        mpc::MidiEvent::noteOn(11, 36, 110, 0),
        mpc::MidiEvent::noteOn(11, 43, 110, 0),
        mpc::MidiEvent::noteOn(11, 48, 110, 0),
        mpc::MidiEvent::noteOn(11, 55, 110, 0)
    };
    float allocationLeft[256] = {};
    float allocationRight[256] = {};
    float* allocationOutputs[2] = {allocationLeft, allocationRight};
    mpc::ProcessContext allocationContext;
    allocationContext.outputs = allocationOutputs;
    allocationContext.numOutputs = 2;
    allocationContext.numFrames = 256;
    allocationContext.midi = allocationProbe;
    allocationContext.numMidiEvents = 4;
    allocationContext.sampleRate = 44100.0;
    allocationContext.transport.valid = true;
    allocationContext.transport.playing = true;
    allocationContext.transport.tempoValid = true;
    allocationContext.transport.ppqValid = true;
    allocationContext.transport.bpm = 120.0;
    allocationContext.transport.ppqPos = 0.0;
    callbackHeapAllocations = 0;
    callbackCAllocations = 0;
    trackHeapAllocations = true;
    plugin.process(allocationContext);
    trackHeapAllocations = false;
    plugin.set(kPhaserMode, 0.0f);
    plugin.set(kFlangerMode, 0.0f);
    plugin.set(kBitcrushMode, 0.0f);
    plugin.set(kRingModMode, 0.0f);
    plugin.set(kStutterMode, 0.0f);
    plugin.reset();
    if (callbackHeapAllocations != 0 || callbackCAllocations != 0)
    {
        std::fprintf(stderr, "plugin audio callback allocated %zu C++ and %zu direct C heap block(s)\\n",
                     callbackHeapAllocations, callbackCAllocations);
        return 22;
    }

    // Exercise the SDK's real MPCP state chunk on the actual plugin. Save
    // all 72 parameters, mutate a live value, then restore by stable ID.
    DubstepSuite statePlugin;
    float stateValues[kNumParams] = {
        -12.0f, 3.0f, -1.0f, 73.0f, 2.0f, 1.0f, 42.0f, 1.0f, -2.0f, 61.0f,
        4.2f, 37.0f, 2.0f, 4.0f, 1.0f, 5.0f, 6.1f, 44.0f, 3.0f, 2.0f,
        1.0f, 7.0f, 68.0f, 3.5f, 23.0f, 420.0f, 51.0f, 780.0f, 2.0f,
        1600.0f, 33.0f, 4.0f, 7200.0f, 62.0f, 7.0f, 81.0f, 3.0f,
        63.0f, 74.0f, 28.0f, 52.0f, 81.0f, 39.0f, 66.0f, 72.0f,
        2.0f, 35.0f, 65.0f, 180.0f,
        1.0f, 2.0f, 75.0f, 85.0f,
        1.0f, 83.0f, 91.0f, 62.0f,
        1.0f, 83.0f, 81.0f, 62.0f,
        1.0f, 8.0f, 3200.0f, 75.0f,
        0.0f, 110.0f, 0.0f, 50.0f,
        0.0f, 1.0f, 100.0f
    };
    for (int i = 0; i < kNumParams; ++i)
        statePlugin.set(i, stateValues[i]);
    float stateLeft[64] = {};
    float stateRight[64] = {};
    float* stateOutputs[2] = {stateLeft, stateRight};
    statePlugin.internalProcess(nullptr, stateOutputs, 64);
    const std::vector<uint8_t> savedState = statePlugin.internalSaveState();
    if (savedState.size() < 12 ||
        savedState[0] != 'M' || savedState[1] != 'P' ||
        savedState[2] != 'C' || savedState[3] != 'P')
    {
        std::fprintf(stderr, "SDK state save did not produce an MPCP chunk\\n");
        return 37;
    }
    statePlugin.set(kFmAmount, 12.0f); // Mutate live state; factory sounds now use MPC .xpl files.
    if (std::fabs(statePlugin.get(kFmAmount) - 12.0f) > 1.0e-5f)
        return 38;
    if (!statePlugin.internalLoadState(savedState.data(), savedState.size()))
    {
        std::fprintf(stderr, "SDK rejected the plugin's own saved MPCP chunk\\n");
        return 39;
    }
    statePlugin.internalProcess(nullptr, stateOutputs, 64);
    for (int i = 0; i < kNumParams; ++i)
    {
        if (std::fabs(statePlugin.get(i) - stateValues[i]) > 1.0e-4f * (1.0f + std::fabs(stateValues[i])))
        {
            std::fprintf(stderr, "MPCP state round-trip mismatch at parameter %d: %g != %g\\n",
                         i, statePlugin.get(i), stateValues[i]);
            return 40;
        }
    }

    std::puts("Plugin MIDI integration: C++/C allocation guard, MPCP state round-trip, sample offsets, channel-scoped CC120, CC121 ADSR/pitch reset, velocity-zero Note On, CC123 ADSR release and channel-isolated pitch bend, duplicate-note sustain pairing, CC123-under-sustain, variable block sizes, block-end events, SDK adapter offset clamping and same-sample ordering PASS");
    return 0;
}
