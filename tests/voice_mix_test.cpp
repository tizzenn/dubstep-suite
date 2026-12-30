#include "../dsp/VoiceMix.h"
#include <cmath>
#include <cstdio>

int main()
{
    const float one = dubstep::VoiceMix::polyphonyGain(1);
    const float two = dubstep::VoiceMix::polyphonyGain(2);
    const float four = dubstep::VoiceMix::polyphonyGain(4);
    if (std::fabs(one - 0.5f) > 1.0e-6f) return 1;
    if (std::fabs(two - 0.5f / std::sqrt(2.0f)) > 1.0e-6f) return 2;
    if (std::fabs(four - 0.25f) > 1.0e-6f) return 3;
    if (dubstep::VoiceMix::polyphonyGain(0) != one ||
        dubstep::VoiceMix::polyphonyGain(99) != four) return 4;
    for (int n = 1; n <= 4; ++n)
    {
        const float gain = dubstep::VoiceMix::polyphonyGain(n);
        const float aggregatePower = static_cast<float>(n) * gain * gain;
        if (std::fabs(aggregatePower - 0.25f) > 1.0e-6f) return 5;
    }
    std::puts("Voice mix tests: bounded constant-power polyphony compensation PASS");
    return 0;
}
