// SPDX-License-Identifier: GPL-3.0-only
#include "../dsp/MacroMapping.h"

#include <cmath>
#include <cstdio>

namespace {

bool near(float a, float b, float tolerance = 1.0e-6f)
{
    return std::fabs(a - b) <= tolerance;
}

bool check(bool condition, const char* message)
{
    if (!condition)
        std::fprintf(stderr, "macro mapping test failed: %s\n", message);
    return condition;
}

} // namespace

int main()
{
    using dubstep::macros::Input;
    using dubstep::macros::map;

    bool ok = true;
    const auto neutral = map(Input{});
    ok &= check(near(neutral.oscillatorGain, 1.0f), "default oscillator gain is neutral");
    ok &= check(near(neutral.filterCutoffOctaves, 0.0f), "default cutoff offset is neutral");
    ok &= check(near(neutral.fmAmountAdd, 0.0f), "default FM offset is neutral");
    ok &= check(near(neutral.lfoDepthAdd, 0.0f), "default LFO offset is neutral");
    ok &= check(near(neutral.filterResonanceAdd, 0.0f), "default resonance offset is neutral");
    ok &= check(near(neutral.spaceWidth, 0.0f), "default width is neutral");
    ok &= check(near(neutral.driveAdd, 0.0f), "default drive offset is neutral");
    ok &= check(near(neutral.subLevelAdd, 0.0f), "default sub offset is neutral");
    ok &= check(near(neutral.oscillatorBalance, 0.0f), "shape midpoint is neutral");

    Input maximum{100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f};
    const auto high = map(maximum);
    ok &= check(near(high.oscillatorGain, 1.20f), "weight endpoint");
    ok &= check(near(high.filterCutoffOctaves, 0.25f), "combined cutoff endpoint");
    ok &= check(near(high.fmAmountAdd, 0.30f), "bite endpoint");
    ok &= check(near(high.lfoDepthAdd, 0.35f), "motion endpoint");
    ok &= check(near(high.filterResonanceAdd, 0.20f), "growl endpoint");
    ok &= check(near(high.spaceWidth, 0.15f), "space endpoint");
    ok &= check(near(high.driveAdd, 0.35f), "grit endpoint");
    ok &= check(near(high.subLevelAdd, 0.35f), "sub endpoint");
    ok &= check(near(high.oscillatorBalance, 0.25f), "shape positive endpoint");

    Input minimumShape{};
    minimumShape.shape = 0.0f;
    ok &= check(near(map(minimumShape).oscillatorBalance, -0.25f), "shape negative endpoint");

    Input outOfRange{150.0f, -10.0f, 200.0f, -1.0f, 120.0f, 101.0f, -20.0f, 150.0f};
    const auto clamped = map(outOfRange);
    ok &= check(near(clamped.oscillatorGain, 1.20f), "weight clamps high");
    ok &= check(near(clamped.fmAmountAdd, 0.0f), "bite clamps low");
    ok &= check(near(clamped.lfoDepthAdd, 0.35f), "motion clamps high");
    ok &= check(near(clamped.filterResonanceAdd, 0.0f), "growl clamps low");
    ok &= check(near(clamped.spaceWidth, 0.15f), "space clamps high");
    ok &= check(near(clamped.driveAdd, 0.35f), "grit clamps high");
    ok &= check(near(clamped.subLevelAdd, 0.0f), "sub clamps low");
    ok &= check(near(clamped.oscillatorBalance, 0.25f), "shape clamps high");

    Input low{};
    Input highWeight{};
    highWeight.weight = 100.0f;
    ok &= check(map(highWeight).oscillatorGain > map(low).oscillatorGain, "weight is monotonic");
    Input highBite{};
    highBite.bite = 100.0f;
    ok &= check(map(highBite).fmAmountAdd > map(low).fmAmountAdd, "bite is monotonic");
    Input highMotion{};
    highMotion.motion = 100.0f;
    ok &= check(map(highMotion).lfoDepthAdd > map(low).lfoDepthAdd, "motion is monotonic");
    Input highGrowl{};
    highGrowl.growl = 100.0f;
    ok &= check(map(highGrowl).filterResonanceAdd > map(low).filterResonanceAdd, "growl is monotonic");
    Input highSpace{};
    highSpace.space = 100.0f;
    ok &= check(map(highSpace).spaceWidth > map(low).spaceWidth, "space is monotonic");
    Input highGrit{};
    highGrit.grit = 100.0f;
    ok &= check(map(highGrit).driveAdd > map(low).driveAdd, "grit is monotonic");
    Input highSub{};
    highSub.sub = 100.0f;
    ok &= check(map(highSub).subLevelAdd > map(low).subLevelAdd, "sub is monotonic");

    if (!ok)
        return 1;
    std::puts("macro mapping contract: neutral, bounds, clamping and monotonicity passed");
    return 0;
}
