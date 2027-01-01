#include "../dsp/Bitcrush.h"

#include <cassert>
#include <cmath>
#include <limits>

int main()
{
    using dubstep::BitcrushVoice;

    BitcrushVoice voice;
    const float guarded = voice.process(std::numeric_limits<float>::quiet_NaN(),
                                        std::numeric_limits<float>::quiet_NaN(),
                                        48000.0f, 12,
                                        std::numeric_limits<float>::quiet_NaN());
    assert(std::isfinite(guarded));

    // At full sample rate the first sample is quantized immediately.
    BitcrushVoice lowBits, eightBits, twelveBits, highBits;
    const float fourBit = lowBits.process(0.13f, 8000.0f, 8000.0f, 4, 1.0f);
    const float eightBit = eightBits.process(0.13f, 8000.0f, 8000.0f, 8, 1.0f);
    const float twelveBit = twelveBits.process(0.13f, 8000.0f, 8000.0f, 12, 1.0f);
    const float sixteenBit = highBits.process(0.13f, 8000.0f, 8000.0f, 16, 1.0f);
    assert(std::fabs(fourBit - 0.125f) < 0.001f);
    assert(std::fabs(eightBit - 0.1328125f) < 0.001f);
    assert(std::fabs(twelveBit - 0.1298828f) < 0.001f);
    assert(std::fabs(sixteenBit - 0.13f) < 0.001f);
    assert(std::fabs(fourBit - sixteenBit) > 0.001f);

    BitcrushVoice rails;
    assert(rails.process(-1.0f, 8000.0f, 8000.0f, 4, 1.0f) == -1.0f);
    rails.reset();
    assert(rails.process(1.0f, 8000.0f, 8000.0f, 4, 1.0f) == 0.875f);

    // Sample-and-hold at one quarter of the input rate holds each value for four samples.
    BitcrushVoice reducedRate;
    const float held0 = reducedRate.process(0.5f, 2000.0f, 8000.0f, 16, 1.0f);
    const float held1 = reducedRate.process(-0.5f, 2000.0f, 8000.0f, 16, 1.0f);
    const float held2 = reducedRate.process(0.25f, 2000.0f, 8000.0f, 16, 1.0f);
    const float held3 = reducedRate.process(-0.25f, 2000.0f, 8000.0f, 16, 1.0f);
    const float held4 = reducedRate.process(0.0f, 2000.0f, 8000.0f, 16, 1.0f);
    assert(std::fabs(held0 - 0.5f) < 0.001f);
    assert(held1 == held0 && held2 == held0 && held3 == held0);
    assert(std::fabs(held4) < 0.001f);

    // Half-rate sample-and-hold updates once every two host samples.
    BitcrushVoice halfRate;
    const float half0 = halfRate.process(0.5f, 4000.0f, 8000.0f, 16, 1.0f);
    const float half1 = halfRate.process(-0.5f, 4000.0f, 8000.0f, 16, 1.0f);
    const float half2 = halfRate.process(0.25f, 4000.0f, 8000.0f, 16, 1.0f);
    const float half3 = halfRate.process(-0.25f, 4000.0f, 8000.0f, 16, 1.0f);
    assert(half0 == half1);
    assert(half2 == half3);
    assert(std::fabs(half2 - 0.25f) < 0.001f);

    // Mix zero is an exact output bypass while the sample-hold clock keeps running.
    voice.reset();
    for (int i = 0; i < 128; ++i)
    {
        const float input = 0.3f * std::sin(static_cast<float>(i) * 0.13f);
        assert(voice.process(input, 1000.0f, 48000.0f, 4, 0.0f) == input);
    }

    // Rate clamps to the host sample rate; full-rate mode updates every sample.
    BitcrushVoice fullRate;
    const float a = fullRate.process(0.5f, 96000.0f, 48000.0f, 16, 1.0f);
    const float b = fullRate.process(-0.5f, 96000.0f, 48000.0f, 16, 1.0f);
    assert(std::fabs(a - 0.5f) < 0.001f);
    assert(std::fabs(b + 0.5f) < 0.001f);

    // Reset must not leak the held sample from the previous note.
    fullRate.process(1.0f, 48000.0f, 48000.0f, 4, 1.0f);
    fullRate.reset();
    assert(fullRate.process(0.0f, 1000.0f, 48000.0f, 16, 1.0f) == 0.0f);

    // Four independent voice instances remain finite through aggressive settings.
    BitcrushVoice voices[4];
    for (int i = 0; i < 48000; ++i)
    {
        const float input = 0.7f * std::sin(static_cast<float>(i) * 0.03f);
        for (auto& processor : voices)
        {
            const float output = processor.process(input, 500.0f, 48000.0f, 4, 1.0f);
            assert(std::isfinite(output));
            assert(std::fabs(output) <= 1.0f);
        }
    }
    return 0;
}
