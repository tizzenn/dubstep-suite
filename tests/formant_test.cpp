#include "../dsp/Formant.h"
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
    using dubstep::FormantSweep;
    float f1 = 0.0f, f2 = 0.0f;

    FormantSweep::frequencies(0, 0.0f, f1, f2);
    assert(near(f1, 800.0f) && near(f2, 1150.0f));

    float nextF1 = 0.0f, nextF2 = 0.0f;
    FormantSweep::frequencies(1, 0.0f, nextF1, nextF2);
    float morphF1 = 0.0f, morphF2 = 0.0f;
    FormantSweep::frequencies(0, 1.0f, morphF1, morphF2);
    assert(near(morphF1, nextF1) && near(morphF2, nextF2));

    FormantSweep::frequencies(0, 0.5f, f1, f2);
    assert(near(f1 * f1, 800.0f * 400.0f, 0.1f));
    assert(near(f2 * f2, 1150.0f * 1700.0f, 0.1f));

    FormantSweep::frequencies(-1, -1.0f, f1, f2);
    assert(near(f1, 800.0f) && near(f2, 1150.0f));
    FormantSweep::frequencies(99, 0.0f, f1, f2);
    assert(near(f1, 350.0f) && near(f2, 800.0f));
    FormantSweep::frequencies(4, 2.0f, f1, f2);
    assert(near(f1, 800.0f) && near(f2, 1150.0f));
    FormantSweep::frequencies(0, std::numeric_limits<float>::quiet_NaN(), f1, f2);
    assert(near(f1, 800.0f) && near(f2, 1150.0f));

    std::cout << "Formant vowel target and morph tests passed\n";
    return 0;
}
