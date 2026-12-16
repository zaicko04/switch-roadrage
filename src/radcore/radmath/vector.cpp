// UNIT-NOTE: real TU = radmath vector.cpp: .text 0x801A3AF8-0x801A3F00, .sdata2 0x802ABD80-0x802ABD90
// (1, 0, 1e-15). Also holds the paired-single Matrix::Mult (0x801A3D30). The paired-single
// functions are hand-written asm.
#define RMT_VECTOR_ASSIGN
#include "radmath/matrix.hpp"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)

namespace rmt {

static inline bool IsNear(float a, float b, float epsilon) {
    bool result = false;
    if (a >= -epsilon + b && a <= epsilon + b) {
        result = true;
    }
    return result;
}

static inline float FAbs(float x) {
    return x >= 0.0f ? x : -x;
}

inline float ATan2f(float y, float x) { return fn_80102F38(y, x); }
inline float ASinf(float x) { return fn_80102E28(x); }

// 0x801A3AF8
// NONMATCHING: the target materialises the three bool zeros once (li r5,0; mr r6,r5; mr r0,r5), CW here emits three li; bool-local order/init variants and && forms tried
bool Vector::Equals(const Vector& v, float epsilon) const {
    bool result = false;
    bool xy = false;
    if (IsNear(x, v.x, epsilon) && IsNear(y, v.y, epsilon)) {
        xy = true;
    }
    if (xy && IsNear(z, v.z, epsilon)) {
        result = true;
    }
    return result;
}

// 0x801A3BC4
Vector& Vector::Transform(const Matrix& m) {
    Vector t;
    m.Transform(*this, &t);
    *this = t;
    return *this;
}

// 0x801A3C18
Vector& Vector::Rotate(const Matrix& m) {
    Vector t;
    m.Rotate(*this, &t);
    *this = t;
    return *this;
}

// 0x801A3C6C
Vector& Vector::ExtractEulerYZX(const Matrix& m) {
    if (FAbs(FAbs(m.m[1][0]) - 1.0f) < 1e-15f) {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    } else {
        x = ATan2f(m.m[1][2], m.m[1][1]);
        y = ATan2f(m.m[2][0], m.m[0][0]);
        z = ASinf(-m.m[1][0]);
    }
    return *this;
}

#ifdef PORT
// Portable versions of the paired-single routines below (same results; the GameCube versions
// use a reciprocal-sqrt estimate, these use an exact one).

// Affine 4x4: rows 0-2 get w = 0, row 3 adds b's translation and gets w = 1. a and b may alias
// *this.
#if (defined(__ARM_NEON) || defined(__ARM_NEON__))
} // namespace rmt
#include <arm_neon.h>
namespace rmt {
// NEON: the same products and sums in the same order (ARMv7 NEON multiply-accumulate rounds the
// product, as the scalar code does; only denormals differ, flushed to zero).
Matrix& Matrix::Mult(const Matrix& a, const Matrix& b) {
    float32x4_t b0 = vld1q_f32(b.m[0]), b1 = vld1q_f32(b.m[1]), b2 = vld1q_f32(b.m[2]), b3 = vld1q_f32(b.m[3]);
    float32x4_t a0 = vld1q_f32(a.m[0]), a1 = vld1q_f32(a.m[1]), a2 = vld1q_f32(a.m[2]), a3 = vld1q_f32(a.m[3]);
    float32x4_t r0 = vmlaq_lane_f32(vmlaq_lane_f32(vmulq_lane_f32(b0, vget_low_f32(a0), 0), b1, vget_low_f32(a0), 1), b2, vget_high_f32(a0), 0);
    float32x4_t r1 = vmlaq_lane_f32(vmlaq_lane_f32(vmulq_lane_f32(b0, vget_low_f32(a1), 0), b1, vget_low_f32(a1), 1), b2, vget_high_f32(a1), 0);
    float32x4_t r2 = vmlaq_lane_f32(vmlaq_lane_f32(vmulq_lane_f32(b0, vget_low_f32(a2), 0), b1, vget_low_f32(a2), 1), b2, vget_high_f32(a2), 0);
    float32x4_t r3 = vmlaq_lane_f32(vmlaq_lane_f32(vmulq_lane_f32(b0, vget_low_f32(a3), 0), b1, vget_low_f32(a3), 1), b2, vget_high_f32(a3), 0);
    r3 = vaddq_f32(r3, b3);
    r0 = vsetq_lane_f32(0.0f, r0, 3);
    r1 = vsetq_lane_f32(0.0f, r1, 3);
    r2 = vsetq_lane_f32(0.0f, r2, 3);
    r3 = vsetq_lane_f32(1.0f, r3, 3);
    vst1q_f32(m[0], r0);
    vst1q_f32(m[1], r1);
    vst1q_f32(m[2], r2);
    vst1q_f32(m[3], r3);
    return *this;
}
#else
Matrix& Matrix::Mult(const Matrix& a, const Matrix& b) {
    float bb[4][3], aa[4][3];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            bb[i][j] = b.m[i][j];
            aa[i][j] = a.m[i][j];
        }
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            m[i][j] = aa[i][0] * bb[0][j] + aa[i][1] * bb[1][j] + aa[i][2] * bb[2][j];
        }
        m[i][3] = 0.0f;
    }
    for (int j = 0; j < 3; j++) {
        m[3][j] += bb[3][j];
    }
    m[3][3] = 1.0f;
    return *this;
}
#endif

void Vector::CrossProduct(const Vector& v) {
    CrossProduct(Vector(*this), v);
}

void Vector::CrossProduct(const Vector& a, const Vector& b) {
    float ax = a.x, ay = a.y, az = a.z, bx = b.x, by = b.y, bz = b.z;
    x = ay * bz - az * by;
    y = az * bx - ax * bz;
    z = ax * by - ay * bx;
}

void Vector::Normalize() {
    Normalize(Vector(*this));
}

void Vector::Normalize(const Vector& v) {
    float s = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    x = v.x * s;
    y = v.y * s;
    z = v.z * s;
}
#else
// 0x801A3D30
asm Matrix& Matrix::Mult(register const Matrix& a, register const Matrix& b) {
    nofralloc
    dcbt       r0, r5
    fsub       f11, f11, f11
    dcbtst     r0, r3
    li         r6, 0x20
    psq_l      f0, 0x0(r4), 0, 0
    lfs        f1, 0x8(r4)
    psq_l      f2, 0x0(r5), 0, 0
    lfs        f3, 0x8(r5)
    psq_l      f4, 0x10(r5), 0, 0
    lfs        f5, 0x18(r5)
    dcbt       r6, r5
    ps_muls0   f12, f2, f0
    psq_l      f6, 0x20(r5), 0, 0
    ps_muls0   f13, f3, f0
    lfs        f7, 0x28(r5)
    dcbt       r6, r4
    ps_madds1  f12, f4, f0, f12
    psq_l      f8, 0x30(r5), 0, 0
    ps_madds1  f13, f5, f0, f13
    psq_l      f9, 0x38(r5), 1, 0
    ps_madds0  f12, f6, f1, f12
    psq_l      f0, 0x10(r4), 0, 0
    ps_madds0  f13, f7, f1, f13
    lfs        f1, 0x18(r4)
    psq_st     f12, 0x0(r3), 0, 0
    ps_muls0   f12, f2, f0
    psq_st     f13, 0x8(r3), 1, 0
    ps_muls0   f13, f3, f0
    stfs       f11, 0xc(r3)
    ps_madds1  f12, f4, f0, f12
    dcbtst     r6, r3
    ps_madds1  f13, f5, f0, f13
    psq_l      f0, 0x20(r4), 0, 0
    ps_madds0  f12, f6, f1, f12
    ps_madds0  f13, f7, f1, f13
    lfs        f1, 0x28(r4)
    psq_st     f12, 0x10(r3), 0, 0
    ps_muls0   f12, f2, f0
    psq_st     f13, 0x18(r3), 1, 0
    ps_muls0   f13, f3, f0
    stfs       f11, 0x1c(r3)
    ps_madds1  f12, f4, f0, f12
    ps_madds1  f13, f5, f0, f13
    psq_l      f0, 0x30(r4), 0, 0
    ps_madds0  f12, f6, f1, f12
    ps_madds0  f13, f7, f1, f13
    lfs        f1, 0x38(r4)
    psq_st     f12, 0x20(r3), 0, 0
    ps_muls0   f12, f2, f0
    psq_st     f13, 0x28(r3), 1, 0
    ps_muls0   f13, f3, f0
    ps_madds1  f12, f4, f0, f12
    ps_madds1  f13, f5, f0, f13
    stfs       f11, 0x2c(r3)
    ps_madds0  f12, f6, f1, f12
    ps_madds0  f13, f7, f1, f13
    ps_add     f12, f12, f8
    ps_add     f13, f13, f9
    ps_merge01 f13, f13, f9
    psq_st     f12, 0x30(r3), 0, 0
    psq_st     f13, 0x38(r3), 0, 0
    blr
}

// *this = *this x v
// 0x801A3E28
asm void Vector::CrossProduct(register const Vector& v) {
    nofralloc
    psq_l      f1, 0x0(r4), 0, 0
    lfs        f2, 0x8(r3)
    psq_l      f0, 0x0(r3), 0, 0
    ps_merge10 f6, f1, f1
    lfs        f3, 0x8(r4)
    ps_mul     f4, f1, f2
    ps_muls0   f7, f1, f0
    ps_msub    f5, f0, f3, f4
    ps_msub    f8, f0, f6, f7
    ps_merge11 f9, f5, f5
    ps_merge01 f10, f5, f8
    psq_st     f9, 0x0(r3), 1, 0
    ps_neg     f10, f10
    psq_st     f10, 0x4(r3), 0, 0
    blr
}

// *this = a x b
// 0x801A3E64
asm void Vector::CrossProduct(register const Vector& a, register const Vector& b) {
    nofralloc
    psq_l      f1, 0x0(r5), 0, 0
    lfs        f2, 0x8(r4)
    psq_l      f0, 0x0(r4), 0, 0
    ps_merge10 f6, f1, f1
    lfs        f3, 0x8(r5)
    ps_mul     f4, f1, f2
    ps_muls0   f7, f1, f0
    ps_msub    f5, f0, f3, f4
    ps_msub    f8, f0, f6, f7
    ps_merge11 f9, f5, f5
    ps_merge01 f10, f5, f8
    psq_st     f9, 0x0(r3), 1, 0
    ps_neg     f10, f10
    psq_st     f10, 0x4(r3), 0, 0
    blr
}

// no zero check (ps_rsqrte estimate only)
// 0x801A3EA0
asm void Vector::Normalize() {
    nofralloc
    psq_l      f2, 0x0(r3), 0, 0
    lfs        f3, 0x8(r3)
    ps_mul     f4, f2, f2
    fmuls      f5, f3, f3
    ps_sum1    f4, f4, f5, f4
    ps_sum0    f5, f4, f4, f4
    ps_rsqrte  f4, f5
    ps_muls0   f2, f2, f4
    fmuls      f3, f3, f4
    psq_st     f2, 0x0(r3), 0, 0
    stfs       f3, 0x8(r3)
    blr
}

// *this = v normalized (same estimate)
// 0x801A3ED0
asm void Vector::Normalize(register const Vector& v) {
    nofralloc
    psq_l      f2, 0x0(r4), 0, 0
    lfs        f3, 0x8(r4)
    ps_mul     f4, f2, f2
    fmuls      f5, f3, f3
    ps_sum1    f4, f4, f5, f4
    ps_sum0    f5, f4, f4, f4
    ps_rsqrte  f4, f5
    ps_muls0   f2, f2, f4
    fmuls      f3, f3, f4
    psq_st     f2, 0x0(r3), 0, 0
    stfs       f3, 0x8(r3)
    blr
}
#endif // PORT

} // namespace rmt
