#include "../dsp/RingMod.h"

#include <cassert>
#include <cmath>
#include <limits>

int main()
{
    using dubstep::RingModVoice;
    using dubstep::WavetableBank;

    WavetableBank bank;
    bank.build();
    assert(bank.ready());

    RingModVoice voice;
    const float guarded = voice.process(std::numeric_limits<float>::quiet_NaN(), bank,
                                        std::numeric_limits<float>::quiet_NaN(), 48000.0f,
                                        std::numeric_limits<float>::quiet_NaN(), 0.5f);
    assert(std::isfinite(guarded));

    // Mix zero is an exact dry bypass.
    voice.reset();
    for (int i = 0; i < 256; ++i)
    {
        const float input = 0.4f * std::sin(static_cast<float>(i) * 0.07f);
        assert(voice.process(input, bank, 440.0f, 48000.0f, 0.0f, 0.0f) == input);
    }

    // Classic ring modulation suppresses the DC component of a constant input.
    voice.reset();
    double ringMean = 0.0;
    double ringDifference = 0.0;
    constexpr int kFrames = 48000;
    for (int i = 0; i < kFrames; ++i)
    {
        const float output = voice.process(0.5f, bank, 110.0f, 48000.0f, 0.0f, 1.0f);
        assert(std::isfinite(output));
        ringMean += output;
        ringDifference += static_cast<double>(output - 0.5f) * (output - 0.5f);
    }
    ringMean /= kFrames;
    assert(std::fabs(ringMean) < 0.01);
    assert(ringDifference > 100.0);

    // Bias 100 moves the modulator to unipolar amplitude modulation (tremolo).
    voice.reset();
    double amMean = 0.0;
    for (int i = 0; i < kFrames; ++i)
    {
        const float output = voice.process(0.5f, bank, 110.0f, 48000.0f, 1.0f, 1.0f);
        assert(std::isfinite(output));
        amMean += output;
        assert(output >= -0.001f && output <= 1.001f);
    }
    amMean /= kFrames;
    assert(std::fabs(amMean - 0.5) < 0.01);

    // Frequency and bias changes must produce measurable differences.
    voice.reset();
    float lowFrequency[2048] = {};
    for (int i = 0; i < 2048; ++i)
        lowFrequency[i] = voice.process(0.5f, bank, 20.0f, 48000.0f, 0.0f, 1.0f);
    voice.reset();
    double frequencyDifference = 0.0;
    for (int i = 0; i < 2048; ++i)
    {
        const float high = voice.process(0.5f, bank, 2000.0f, 48000.0f, 0.0f, 1.0f);
        frequencyDifference += static_cast<double>(high - lowFrequency[i]) * (high - lowFrequency[i]);
    }
    assert(frequencyDifference > 1.0);

    voice.reset();
    float ringValues[2048] = {};
    for (int i = 0; i < 2048; ++i)
        ringValues[i] = voice.process(0.5f, bank, 440.0f, 48000.0f, 0.0f, 1.0f);
    voice.reset();
    double biasDifference = 0.0;
    for (int i = 0; i < 2048; ++i)
    {
        const float am = voice.process(0.5f, bank, 440.0f, 48000.0f, 1.0f, 1.0f);
        biasDifference += static_cast<double>(am - ringValues[i]) * (am - ringValues[i]);
    }
    assert(biasDifference > 1.0);

    // Reset returns the phase to the same first sample for a fresh note.
    RingModVoice a, b;
    const float firstA = a.process(0.25f, bank, 330.0f, 48000.0f, 0.2f, 1.0f);
    a.process(0.25f, bank, 330.0f, 48000.0f, 0.2f, 1.0f);
    a.reset();
    const float resetA = a.process(0.25f, bank, 330.0f, 48000.0f, 0.2f, 1.0f);
    const float firstB = b.process(0.25f, bank, 330.0f, 48000.0f, 0.2f, 1.0f);
    assert(firstA == firstB && resetA == firstB);

    // Four independent voice instances remain finite at the maximum frequency.
    RingModVoice voices[4];
    for (int i = 0; i < 48000; ++i)
    {
        const float input = 0.7f * std::sin(static_cast<float>(i) * 0.03f);
        for (auto& processor : voices)
        {
            const float output = processor.process(input, bank, 2000.0f, 48000.0f, 0.5f, 1.0f);
            assert(std::isfinite(output));
            assert(std::fabs(output) < 2.0f);
        }
    }
    return 0;
}
