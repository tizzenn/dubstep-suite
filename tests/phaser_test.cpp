#include "../dsp/Phaser.h"

#include <array>
#include <cassert>
#include <cmath>
#include <limits>

int main()
{
    using dubstep::PhaserSweep;
    using dubstep::PhaserVoice;

    const float low = PhaserSweep::frequency(0.0f);
    const float middle = PhaserSweep::frequency(0.5f);
    const float high = PhaserSweep::frequency(1.0f);
    assert(std::fabs(low - 150.0f) < 0.01f);
    assert(std::fabs(high - 4500.0f) < 0.1f);
    assert(middle > low && middle < high);
    assert(PhaserSweep::frequency(-1.0f) == low);
    assert(PhaserSweep::frequency(2.0f) == high);
    assert(PhaserSweep::frequency(std::numeric_limits<float>::quiet_NaN()) == middle);

    const float coefficientLow = PhaserSweep::coefficientFromPosition(0.0f, 44100.0f);
    const float coefficientHigh = PhaserSweep::coefficientFromPosition(1.0f, 44100.0f);
    assert(std::isfinite(coefficientLow) && std::isfinite(coefficientHigh));
    assert(coefficientLow >= -0.999f && coefficientLow <= 0.999f);
    assert(coefficientHigh >= -0.999f && coefficientHigh <= 0.999f);
    assert(std::fabs(coefficientLow - coefficientHigh) > 0.1f);
    assert(PhaserSweep::coefficient(1000.0f, 0.0f) == 0.0f);
    assert(PhaserSweep::coefficient(std::numeric_limits<float>::quiet_NaN(), 44100.0f) == 0.0f);

    PhaserVoice voice;
    const float impulse = voice.process(1.0f, coefficientLow, 0.0f, 1.0f);
    assert(std::isfinite(impulse));
    voice.reset();

    // Wet/dry zero is an exact bypass even though the state continues to update.
    for (int i = 0; i < 128; ++i)
    {
        const float input = std::sin(static_cast<float>(i) * 0.071f);
        const float output = voice.process(input, coefficientHigh, 0.5f, 0.0f);
        assert(output == input);
    }

    // A modulated wet path must be audible and remain finite at maximum feedback.
    voice.reset();
    double differenceEnergy = 0.0;
    double outputEnergy = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float lfo = std::sin(2.0f * 3.14159265f * 0.7f * static_cast<float>(i) / 48000.0f);
        const float position = 0.5f + 0.5f * lfo;
        const float coefficient = PhaserSweep::coefficientFromPosition(position, 48000.0f);
        const float input = 0.25f * std::sin(2.0f * 3.14159265f * 110.0f * static_cast<float>(i) / 48000.0f);
        const float output = voice.process(input, coefficient, PhaserVoice::kMaxFeedback, 0.65f);
        assert(std::isfinite(output));
        assert(std::fabs(output) < 4.0f);
        differenceEnergy += static_cast<double>(output - input) * (output - input);
        outputEnergy += static_cast<double>(output) * output;
    }
    assert(differenceEnergy > 1.0);
    assert(outputEnergy > 1.0);

    // Independent voice instances must not share feedback or delay state.
    PhaserVoice a, b;
    const float firstA = a.process(0.5f, coefficientLow, 0.7f, 1.0f);
    const float firstB = b.process(0.0f, coefficientLow, 0.7f, 1.0f);
    assert(firstA != firstB);
    b.reset();
    const float resetB = b.process(0.0f, coefficientLow, 0.7f, 1.0f);
    assert(resetB == 0.0f);
    return 0;
}
