// UNIT-NOTE: a small physics maths TU: .text 0x80122020-0x801224EC, .sdata2
// 0x802AB570-0x802AB590 (its own 1.0f and 0.0f; the next TU repeats both), .sbss 0x802A9838-0x802A9840 (one guarded function-local static).
// No .data.
// Callers: PhOneDOFData, PhParticle, PhSubSTreeObj, PhRgdBody, tWorldObject.
#include "radmath/radmath.hpp"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)

#include "radmath/quaternion.hpp"

// TODO(header): radmath out-of-line helpers (game/pddiObject.cpp)
extern "C" void fn_801A2BE0(rmt::Matrix* m); // re-orthonormalise the rotation rows
// end TODO(header)

// 0x80122020
// NONMATCHING: frame is 0x68 instead of 0xA0 (the target has 0x40 more bytes of locals below
// the Abs temporaries, likely an unused rmt::Matrix that this compiler drops); code is identical.
// Integrates the rotation vector w into the orientation rows of m, in as many small steps as
// needed to keep each step's angle below maxStep, then re-orthonormalises m.
void fn_80122020(const rmt::Vector* w, rmt::Matrix* m, float maxStep) {
    int steps = (int)((rmt::Abs(w->x) + rmt::Abs(w->y) + rmt::Abs(w->z)) / maxStep) + 1;
    float scale = 1.0f / steps;
    rmt::Vector d = *w;
    d.Scale(scale);
    float wx = d.x;
    float wy = d.y;
    float wz = d.z;
    for (int i = 0; i < steps; i++) {
        for (int j = 0; j < 3; j++) {
            m->m[j][0] = m->m[j][0] - wz * m->m[j][1] + wy * m->m[j][2];
            m->m[j][1] = m->m[j][1] + wz * m->m[j][0] - wx * m->m[j][2];
            m->m[j][2] = m->m[j][2] - wy * m->m[j][0] + wx * m->m[j][1];
        }
    }
    fn_801A2BE0(m);
}

// 0x80122210
// Angular velocity that turns orientation a into b over dt.
void fn_80122210(rmt::Vector* out, const rmt::Matrix* a, const rmt::Matrix* b, float dt) {
    out->z = a->m[0][0] * b->m[0][1] + a->m[1][0] * b->m[1][1] + a->m[2][0] * b->m[2][1];
    out->y = a->m[0][0] * b->m[0][2] + a->m[1][0] * b->m[1][2] + a->m[2][0] * b->m[2][2];
    out->x = a->m[0][1] * b->m[0][2] + a->m[1][1] * b->m[1][2] + a->m[2][1] * b->m[2][2];
    out->Scale(1.0f / dt);
}

// 0x801222D0
// out = s * a (rotation part only)
void fn_801222D0(const rmt::Matrix* a, float s, rmt::Matrix* out) {
    out->m[0][0] = s * a->m[0][0];
    out->m[0][1] = s * a->m[0][1];
    out->m[0][2] = s * a->m[0][2];
    out->m[1][0] = s * a->m[1][0];
    out->m[1][1] = s * a->m[1][1];
    out->m[1][2] = s * a->m[1][2];
    out->m[2][0] = s * a->m[2][0];
    out->m[2][1] = s * a->m[2][1];
    out->m[2][2] = s * a->m[2][2];
}

void fn_80122438(const rmt::Vector* axis, rmt::Quaternion* q, float angle);

static inline float MinRotation() { return 0.0001f; }

static inline float NormalizeLength(rmt::Vector& v) {
    float len = v.MagnitudeSqr();
    if (len > 1e-7f) {
        len = rmt::Sqrt(len);
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    } else {
        len = 0.0f;
        v.x = v.y = v.z = len;
    }
    return len;
}

// 0x80122340
// Rotation vector -> quaternion; false (q untouched) for a negligible rotation.
int fn_80122340(const rmt::Vector* w, rmt::Quaternion* q) {
    static float s_minRotation = MinRotation();
    int result = 0;
    rmt::Vector axis;
    axis.x = w->x;
    axis.y = w->y;
    axis.z = w->z;
    float angle = NormalizeLength(axis);
    if (angle > s_minRotation) {
        fn_80122438(&axis, q, angle);
        result = 1;
    }
    return result;
}

// 0x80122438
void fn_80122438(const rmt::Vector* axis, rmt::Quaternion* q, float angle) {
    float half = 0.5f * angle;
    q->w = fn_80103310(half);
    float s = fn_801034A4(half);
    q->x = axis->x * s;
    q->y = axis->y * s;
    q->z = axis->z * s;
}

// 0x801224B4
// Debug check on a float; the release build keeps only the computation, not the report.
static inline bool IsFinite(const float& x) {
    return (*(int*)&x & 0x7F800000) != 0x7F800000;
}

// NONMATCHING: the target's Abs temporaries sit at 0x14/0x18 of a 0x28 frame with an extra
// reload of x; the reference-taking IsFinite gives 0xC/0x10 of 0x18.
void fn_801224B4(float x) {
    if (IsFinite(x)) {
        rmt::Abs(x);
    }
}
