#ifndef RADCORE_RADSOUNDMATH_H
#define RADCORE_RADSOUNDMATH_H

// radsound unit conversions (src/radcore/radsoundmath.cpp, .text 0x801EA770-0x801EA8A0). The real
// names are unknown; they keep their fn_ names (extern "C") like their callers.

#ifdef __cplusplus
extern "C" {
#endif

float fn_801EA770(float value);                     // linear volume -> semitone-scaled log (>= -98)
float fn_801EA7BC(float value);                     // inverse of fn_801EA770, clamped to [0, 1]
float fn_801EA80C(float value);                     // pitch: 2^(8 * value - 4)
void fn_801EA860(float pan, float* left, float* right); // pan (-1..1) -> left / right gains

#ifdef __cplusplus
}
#endif

#endif
