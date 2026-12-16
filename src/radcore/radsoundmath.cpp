// UNIT-NOTE: radcore/radsoundmath.cpp (real name unknown: radsound math / unit conversions):
// .text 0x801EA770-0x801EA8D0, .sdata 0x802A8638 (the int 2), .sbss 0x802A9B28,
// .ctors 0x801FC5BC-0x801FC5C0. Kept on fn_ names: game code calls them so.
#include "radcore/radsoundmath.h"
#include "msl/math.h" // fn_80103708 (powf), fn_80103010 (log10f), fn_80102C0C (pow)

// 12 / log10(2): log10 ratio -> semitones (names of this TU's functions/data are unknown).
// @data 0x802A9B28 s_radSoundSemitonesPerDecade
static float s_radSoundSemitonesPerDecade = 12.0f / fn_80103010(2.0f);
// @data 0x802A8638 s_radSoundPitchBase
static int s_radSoundPitchBase = 2;

// Stand-in inline wrapper: fn_801EA80C's frame needs the extra slot it costs.
inline double radSoundPow(double x, double y) {
    return fn_80102C0C(x, y);
}

extern "C" {

// 0x801EA770
float fn_801EA770(float value) {
    float result;
    if (0.0f == value) {
        result = -3.4028235e38f;
    } else {
        result = s_radSoundSemitonesPerDecade * fn_80103010(value);
    }
    if (result < -98.0f) {
        result = -98.0f;
    }
    return result;
}

// 0x801EA7BC
float fn_801EA7BC(float value) {
    float result = fn_80103708(value, s_radSoundSemitonesPerDecade / 20.0f);
    if (result < 0.0f) {
        result = 0.0f;
    } else if (result > 1.0f) {
        result = 1.0f;
    }
    return result;
}

// 0x801EA80C
float fn_801EA80C(float value) {
    float exponent = 8.0f * value - 4.0f;
    return (float)radSoundPow(s_radSoundPitchBase, exponent);
}

// 0x801EA860
void fn_801EA860(float pan, float* left, float* right) {
    if (pan >= 0.0f) {
        *left = 1.0f - pan;
        *right = 1.0f;
    } else if (pan < 0.0f) {
        *left = 1.0f;
        *right = 1.0f + pan;
    }
}

}

// @rename 0x801EA8A0 __sinit_radsoundmath_cpp
