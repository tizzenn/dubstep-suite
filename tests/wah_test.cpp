#include "../dsp/Wah.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

static bool near(float a, float b, float tolerance = 1.0e-3f)
{
    return std::fabs(a - b) <= tolerance;
}

int main()
{
    using dubstep::WahSweep;
    using dubstep::WahEnvelopeFollower;

    const float low = WahSweep::frequency(0.0f);
    const float mid = WahSweep::frequency(0.5f);
    const float high = WahSweep::frequency(1.0f);
    assert(near(low, 350.0f));
    assert(near(high, 2200.0f));
    assert(mid > low && mid < high);
    assert(near(mid * mid, low * high, 0.1f)); // logarithmic midpoint
    assert(near(WahSweep::frequency(-1.0f), low));
    assert(near(WahSweep::frequency(2.0f), high));
    assert(near(WahSweep::frequency(0.5f, 500.0f, 500.0f), 500.0f));
    assert(near(WahSweep::resonance(0.0f), 0.55f));
    assert(near(WahSweep::resonance(1.0f), 0.92f));
    assert(WahSweep::resonance(10.0f) <= 0.98f);
    assert(near(WahSweep::sensitivity(0.0f), 0.5f));
    assert(near(WahSweep::sensitivity(1.0f), 4.0f));
    assert(near(WahSweep::sensitivity(0.5f), 2.25f));
    assert(near(WahSweep::clamp01(std::numeric_limits<float>::quiet_NaN()), 0.0f));

    WahEnvelopeFollower follower;
    follower.prepare(48000.0f, 5.0f, 80.0f);
    assert(near(follower.process(0.0f), 0.0f));
    float attack = 0.0f;
    for (int i = 0; i < 2400; ++i) attack = follower.process(1.0f);
    assert(attack > 0.9f && attack <= 1.0f);
    const float held = follower.value();
    float release = held;
    for (int i = 0; i < 14400; ++i) release = follower.process(0.0f);
    assert(release < held && release < 0.1f);
    assert(std::isfinite(follower.process(std::numeric_limits<float>::infinity())));
    follower.reset();
    assert(near(follower.value(), 0.0f));

    WahEnvelopeFollower fastRelease, slowRelease;
    fastRelease.prepare(48000.0f, 5.0f, 20.0f);
    slowRelease.prepare(48000.0f, 5.0f, 500.0f);
    for (int i = 0; i < 2400; ++i)
    {
        fastRelease.process(1.0f);
        slowRelease.process(1.0f);
    }
    fastRelease.setReleaseMs(20.0f);
    slowRelease.setReleaseMs(500.0f);
    for (int i = 0; i < 480; ++i)
    {
        fastRelease.process(0.0f);
        slowRelease.process(0.0f);
    }
    assert(fastRelease.value() < slowRelease.value());
    fastRelease.reset();
    slowRelease.reset();
    for (int i = 0; i < 2400; ++i)
    {
        fastRelease.process(1.0f);
        slowRelease.process(1.0f);
    }
    fastRelease.setReleaseMs(5000.0f);
    slowRelease.setReleaseMs(-100.0f);
    for (int i = 0; i < 480; ++i)
    {
        fastRelease.process(0.0f);
        slowRelease.process(0.0f);
    }
    assert(fastRelease.value() > slowRelease.value());

    std::cout << "Wah sweep and envelope helper tests passed\n";
    return 0;
}
