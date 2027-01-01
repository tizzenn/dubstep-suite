#include "../dsp/Flanger.h"

#include <cassert>
#include <cmath>
#include <initializer_list>
#include <limits>

int main()
{
    using dubstep::FlangerSweep;
    using dubstep::FlangerVoice;

    assert(std::fabs(FlangerSweep::delayMilliseconds(-1.0f, 1.0f) - 0.75f) < 0.001f);
    assert(std::fabs(FlangerSweep::delayMilliseconds(1.0f, 1.0f) - 7.75f) < 0.001f);
    assert(std::fabs(FlangerSweep::delayMilliseconds(1.0f, 0.0f) - 4.25f) < 0.001f);
    assert(std::fabs(FlangerSweep::delaySamples(0.0f, 1.0f, 48000.0f) - 204.0f) < 0.01f);
    assert(std::fabs(FlangerSweep::delayMilliseconds(std::numeric_limits<float>::quiet_NaN(), 1.0f) - 4.25f) < 0.001f);
    assert(FlangerSweep::delaySamples(0.0f, 1.0f, 0.0f) == 1.0f);

    for (const float sampleRate : {44100.0f, 48000.0f, 96000.0f, 192000.0f, 384000.0f})
    {
        const float minimum = FlangerSweep::delaySamples(-1.0f, 1.0f, sampleRate);
        const float maximum = FlangerSweep::delaySamples(1.0f, 1.0f, sampleRate);
        assert(minimum >= 1.0f);
        assert(maximum < static_cast<float>(FlangerVoice::kBufferSize - 2));
        assert(maximum > minimum);
    }

    FlangerVoice voice;
    const float guarded = voice.process(std::numeric_limits<float>::quiet_NaN(),
                                        std::numeric_limits<float>::infinity(),
                                        std::numeric_limits<float>::quiet_NaN(),
                                        std::numeric_limits<float>::infinity());
    assert(guarded == 0.0f);
    voice.reset(); // isolate the impulse history from the non-finite-input guard probe
    const float impulse = 1.0f;
    float outputAtThree = 0.0f;
    float outputAtFour = 0.0f;
    for (int i = 0; i < 8; ++i)
    {
        const float output = voice.process(i == 0 ? impulse : 0.0f, 3.5f, 0.0f, 1.0f);
        if (i == 3) outputAtThree = output;
        if (i == 4) outputAtFour = output;
        assert(std::isfinite(output));
    }
    assert(outputAtThree == 0.0f); // no negative-time history is available yet
    assert(std::fabs(outputAtFour - 0.5f) < 0.001f); // interpolation between x[0] and x[1]

    voice.reset();
    for (int i = 0; i < 128; ++i)
    {
        const float input = 0.25f * std::sin(static_cast<float>(i) * 0.071f);
        const float output = voice.process(input, 48.5f, 0.85f, 0.0f);
        assert(output == input); // exact dry bypass
    }

    voice.reset();
    double differenceEnergy = 0.0;
    double outputEnergy = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float lfo = std::sin(2.0f * 3.14159265f * 0.7f * static_cast<float>(i) / 48000.0f);
        const float delay = FlangerSweep::delaySamples(lfo, 1.0f, 48000.0f);
        const float input = 0.25f * std::sin(2.0f * 3.14159265f * 110.0f * static_cast<float>(i) / 48000.0f);
        const float output = voice.process(input, delay, FlangerVoice::kMaxFeedback, 0.65f);
        assert(std::isfinite(output));
        assert(std::fabs(output) < 4.0f);
        differenceEnergy += static_cast<double>(output - input) * (output - input);
        outputEnergy += static_cast<double>(output) * output;
    }
    assert(differenceEnergy > 1.0);
    assert(outputEnergy > 1.0);

    FlangerVoice a, b;
    a.process(0.5f, 64.0f, 0.0f, 1.0f);
    b.process(0.0f, 64.0f, 0.0f, 1.0f);
    float firstA = 0.0f, firstB = 0.0f;
    for (int i = 0; i < 64; ++i)
    {
        firstA = a.process(0.0f, 64.0f, 0.0f, 1.0f);
        firstB = b.process(0.0f, 64.0f, 0.0f, 1.0f);
    }
    assert(std::fabs(firstA - 0.5f) < 0.001f);
    assert(firstB == 0.0f);
    b.reset();
    for (int i = 0; i < 128; ++i)
        assert(b.process(0.0f, 64.0f, 0.7f, 1.0f) == 0.0f);


    // Exercise both ring-buffer wraparound and the maximum legal fractional delay.
    FlangerVoice wrap;
    for (int i = 0; i < 20000; ++i)
    {
        const float input = 0.1f * std::sin(static_cast<float>(i) * 0.017f);
        const float delay = (i & 1) == 0 ? 4094.0f : 4093.5f;
        const float output = wrap.process(input, delay, 0.85f, 0.75f);
        assert(std::isfinite(output));
        assert(std::fabs(output) < 4.0f);
    }
    wrap.reset();
    for (int i = 0; i < 4096; ++i)
        assert(wrap.process(0.0f, 4094.0f, 0.85f, 1.0f) == 0.0f);

    voice.reset();
    for (int i = 0; i < 20000; ++i)
    {
        const float output = voice.process(0.2f, 64.25f, 0.85f, 1.0f);
        assert(std::isfinite(output));
        assert(std::fabs(output) < 4.0f);
    }
    return 0;
}
