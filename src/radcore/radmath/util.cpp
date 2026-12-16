// UNIT-NOTE: real TU = radmath util.cpp: .text 0x801A3770-0x801A3AF8, .sdata2 0x802ABD60-0x802ABD80
// (0, pi, 2 pi, then the MSL inline sqrtf constants 0.5 / 3.0). Unlike matrix.cpp, this TU expands
// sqrtf inline.

// TODO(header): MSL math.h sqrtf body
extern "C" {
inline float sqrtf(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}
}
// end TODO(header)

#include "radmath/vector.hpp"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)

namespace rmt {

inline float ACos(float x) { return fn_80102EF4(x); }
inline float ASin(float x) { return fn_80102E28(x); }

static const float kPi = 3.1415927f;
static const float kTwoPi = 6.2831855f;

// 0x801A3770
float ATan2(float x, float y) {
    int quadrant = 0;
    if (x == 0.0f) {
        return 0.0f;
    }
    if (x < 0.0f) {
        quadrant = 1;
        x = -x;
    }
    if (y < 0.0f) {
        quadrant ^= 3;
        y = -y;
    }
    float t = y / x;
    switch (quadrant) {
    case 0:
        return fn_80102C34(t);
    case 1:
        return kPi - fn_80102C34(t);
    case 2:
        return kPi + fn_80102C34(t);
    case 3:
        return kTwoPi - fn_80102C34(t);
    }
    return 0.0f;
}

// 0x801A3830
void CartesianToPolar(float x, float y, float* r, float* theta) {
    *r = Sqrt(x * x + y * y);
    *theta = ATan2(x, y);
}

// 0x801A38D4
void CartesianToSpherical(float x, float y, float z, float* r, float* theta, float* phi) {
    *r = Sqrt(z * z + (x * x + y * y));
    *phi = ACos(z / *r);
    *theta = 0.0f;
    float d = Sqrt(x * x + y * y);
    if (d > 0.0f) {
        *theta = fn_80102E28(y / d);
        if (x < 0.0f) {
            *theta = kPi - *theta;
        }
    }
}

// 0x801A3A50
void SphericalToCartesian(float r, float theta, float phi, float* x, float* y, float* z) {
    float s = r * fn_801034A4(phi);
    *x = s * fn_80103310(theta);
    *y = s * fn_801034A4(theta);
    *z = r * fn_80103310(phi);
}

} // namespace rmt
