#include "../dsp/HarmonicLab.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
float referenceLogCosh(float x)
{
    const float a = std::fabs(x);
    return a + std::log1p(std::exp(-2.0f * a)) - 0.6931471805599453f;
}

float referenceTubeAntiderivative(float x)
{
    constexpr float bias = 0.35f;
    return referenceLogCosh(x + bias) - referenceLogCosh(bias) -
           x * std::tanh(bias);
}
} // namespace

int main()
{
    constexpr float sr = 48000.0f;
    dubstep::HarmonicLab shaper;
    shaper.prepare(sr);

    // Disabled processing is a true transparent bypass, including DC and startup samples.
    double bypassRms = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float x = 0.5f * std::sin(6.2831853071795864769f * 110.0f * i / sr);
        const float y = shaper.process(x, 0.0f);
        if (!std::isfinite(y)) return 1;
        if (std::fabs(y - x) > 1.0e-7f) return 9;
        if (i > 2400) bypassRms += y * y;
    }
    bypassRms = std::sqrt(bypassRms / 45600.0);
    if (std::fabs(bypassRms - 0.35355) > 0.015) return 2;

    shaper.reset();
    double cleanRms = 0.0, drivenRms = 0.0;
    double cleanPeak = 0.0, drivenPeak = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float x = 0.8f * std::sin(6.2831853071795864769f * 110.0f * i / sr);
        const float clean = x;
        const float driven = shaper.process(x, 1.0f);
        if (!std::isfinite(driven) || std::fabs(driven) > 1.1f) return 3;
        if (i > 2400)
        {
            cleanRms += clean * clean;
            drivenRms += driven * driven;
            cleanPeak = std::fmax(cleanPeak, std::fabs(clean));
            drivenPeak = std::fmax(drivenPeak, std::fabs(driven));
        }
    }
    cleanRms = std::sqrt(cleanRms / 45600.0);
    drivenRms = std::sqrt(drivenRms / 45600.0);
    if (std::fabs(drivenRms - cleanRms) < 0.02) return 4;
    if (drivenPeak > cleanPeak + 0.08) return 5;

    // A long constant input must not create an unstable DC tail.
    shaper.reset();
    float last = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        last = shaper.process(0.25f, 1.0f);
        if (!std::isfinite(last)) return 6;
    }
    if (std::fabs(last) > 0.02f) return 7;


    // All four transfer curves must remain finite, bounded and produce
    // distinct character at high drive. Reset each state between renders.
    double modeRms[4] = {};
    for (int mode = 0; mode < 4; ++mode)
    {
        shaper.reset();
        for (int i = 0; i < 48000; ++i)
        {
            const float x = 0.75f * std::sin(6.2831853071795864769f * 330.0f * i / sr);
            const float y = shaper.process(x, 0.85f, mode);
            if (!std::isfinite(y) || std::fabs(y) > 1.1f) return 10 + mode;
            if (i > 2400) modeRms[mode] += y * y;
        }
        modeRms[mode] = std::sqrt(modeRms[mode] / 45600.0);
    }
    if (std::fabs(modeRms[0] - modeRms[1]) < 0.001 ||
        std::fabs(modeRms[0] - modeRms[2]) < 0.001 ||
        std::fabs(modeRms[0] - modeRms[3]) < 0.001) return 14;

    // The saturated log-cosh fast path must remain numerically equivalent
    // to the exact antiderivative for Smooth and Tube characters.
    for (int mode = 0; mode < 2; ++mode)
    {
        dubstep::HarmonicLab fast;
        fast.prepare(sr);
        float previousDcIn = 0.0f, previousDcOut = 0.0f, previousX = 0.0f;
        bool primed = false;
        const float pole = std::exp(-6.2831853071795864769f * 10.0f / sr);
        const auto transfer = [mode](float x) {
            return mode == 0 ? std::tanh(x)
                             : std::tanh(x + 0.35f) - std::tanh(0.35f);
        };
        const auto anti = [mode](float x) {
            return mode == 0 ? referenceLogCosh(x)
                             : referenceTubeAntiderivative(x);
        };
        const float normaliser = std::fmax(std::fabs(transfer(12.0f)),
                                            std::fabs(transfer(-12.0f)));
        for (int i = 0; i < 48000; ++i)
        {
            const float raw = 0.8f * std::sin(6.2831853071795864769f * 997.0f * i / sr);
            const float clean = raw - previousDcIn + pole * previousDcOut;
            previousDcIn = raw;
            previousDcOut = clean;
            const float x = std::max(-8.0f, std::min(8.0f, clean)) * 12.0f;
            float expected = transfer(x);
            if (primed)
            {
                const float delta = x - previousX;
                if (std::fabs(delta) > 1.0e-4f)
                    expected = (anti(x) - anti(previousX)) / delta;
                else
                    expected = transfer(0.5f * (x + previousX));
            }
            previousX = x;
            primed = true;
            expected = expected / std::fmax(1.0e-4f, normaliser) * 0.85f;
            const float actual = fast.process(raw, 1.0f, mode);
            if (!std::isfinite(actual) || std::fabs(actual - expected) > 2.0e-4f)
                return 37 + mode;
        }
    }

    // Switching nonlinear characters must discard ADAA history from the
    // previous transfer curve instead of averaging unrelated antiderivatives.
    shaper.reset();
    for (int i = 0; i < 4000; ++i)
    {
        const int mode = (i / 1000) % 4;
        const float x = 0.7f * std::sin(6.2831853071795864769f * 220.0f * i / sr);
        const float y = shaper.process(x, 0.9f, mode);
        if (!std::isfinite(y) || std::fabs(y) > 1.1f) return 15;
    }

    // Compare folded upper harmonics for every character against the same
    // point-sampled transfer curve. This isolates the benefit of ADAA from
    // differences in waveshaper shape or output calibration.
    constexpr int n = 8192;
    constexpr float toneHz = 5625.0f;
    const float pole = std::exp(-6.2831853071795864769f * 10.0f / sr);
    const int aliasBins[] = {3392, 1472, 448, 2368};
    for (int mode = 0; mode < 4; ++mode)
    {
        std::vector<float> raw(n), naive(n), antialiased(n), window(n);
        float previousDcIn = 0.0f, previousDcOut = 0.0f;
        shaper.prepare(sr);
        const float gain = 12.0f;
        const auto curve = [mode](float x) {
            switch (mode)
            {
                case 1:
                    return std::tanh(x + 0.35f) - std::tanh(0.35f);
                case 2:
                    return (2.0f / 3.14159265358979323846f) * std::atan(2.0f * x);
                case 3:
                    return std::max(-1.0f, std::min(1.0f, x));
                default:
                    return std::tanh(x);
            }
        };
        const float normaliser = std::fmax(std::fabs(curve(gain)), std::fabs(curve(-gain)));
        for (int i = 0; i < n; ++i)
        {
            raw[i] = 0.8f * std::sin(6.2831853071795864769f * toneHz * i / sr);
            const float clean = raw[i] - previousDcIn + pole * previousDcOut;
            previousDcIn = raw[i];
            previousDcOut = clean;
            naive[i] = curve(gain * clean) / std::fmax(1.0e-4f, normaliser) * 0.85f;
            antialiased[i] = shaper.process(raw[i], 1.0f, mode);
            window[i] = 0.5f - 0.5f * std::cos(6.2831853071795864769f * i / (n - 1));
        }

        double naiveAliasPower = 0.0, adaaAliasPower = 0.0;
        for (int bin : aliasBins)
        {
            double naiveReal = 0.0, naiveImag = 0.0;
            double adaaReal = 0.0, adaaImag = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double angle = 6.2831853071795864769 * bin * i / n;
                naiveReal += naive[i] * window[i] * std::cos(angle);
                naiveImag -= naive[i] * window[i] * std::sin(angle);
                adaaReal += antialiased[i] * window[i] * std::cos(angle);
                adaaImag -= antialiased[i] * window[i] * std::sin(angle);
            }
            naiveAliasPower += naiveReal * naiveReal + naiveImag * naiveImag;
            adaaAliasPower += adaaReal * adaaReal + adaaImag * adaaImag;
        }
        const double maxRatio = mode == 0 ? 0.5 : 0.85;
        if (!(adaaAliasPower < naiveAliasPower * maxRatio))
            return 20 + mode;
    }

    std::puts("Harmonic Lab tests: exact bypass, four ADAA curves, bounded peaks, DC blocking, saturated log-cosh accuracy and alias reduction PASS");
    return 0;
}
