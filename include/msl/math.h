#ifndef MSL_MATH_H
#define MSL_MATH_H

// MSL C math.h (the MSL C library stays linked from asm). The float functions have no names in
// symbols.txt yet, so they keep their fn_ names with the MSL name in a comment.
// sqrtf is not declared here: game and radmath TUs expand the MSL inline sqrtf body themselves
// (see radmath/vector.hpp and the "Codegen lessons" in docs/DECOMP.md).

#ifdef __cplusplus
extern "C" {
#endif

double fn_80102C0C(double x, double y); // pow
float fn_80102C34(float x);          // atanf
float fn_80102E28(float x);          // asinf
float fn_80102EF4(float x);          // acosf
float fn_80102F38(float y, float x); // atan2f
float fn_80103010(float x);          // log10f
float fn_8010328C(float x);          // tanf
float fn_80103310(float x);          // cosf
float fn_801034A4(float x);          // sinf
float fn_80103708(float x, float y); // powf
double fn_801031E4(double x);        // floor

#ifdef __cplusplus
}
#endif

#endif
