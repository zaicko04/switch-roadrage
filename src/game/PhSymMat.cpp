// UNIT-NOTE: the PhSymMat TU: .text 0x8013BE24-0x8013C65C, .data 0x8024D3A8-0x8024D3C0,
// .sdata2 0x802AB798-0x802AB7A8. Built -O4,p, no fused multiply-add, with GC/1.2.5n.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhSymMat.h"

// 0x8013BE24
PhSymMat::PhSymMat() {}

// 0x8013BE34
PhSymMat::~PhSymMat() {}

// 0x8013BE80
void PhSymMat::Add(const PhSymMat& m) {
    m_xx += m.m_xx;
    m_xy += m.m_xy;
    m_xz += m.m_xz;
    m_yy += m.m_yy;
    m_yz += m.m_yz;
    m_zz += m.m_zz;
}

// 0x8013BEE4
void PhSymMat::Add(const PhSymMat& a, const PhSymMat& b) {
    m_xx = a.m_xx + b.m_xx;
    m_xy = a.m_xy + b.m_xy;
    m_xz = a.m_xz + b.m_xz;
    m_yy = a.m_yy + b.m_yy;
    m_yz = a.m_yz + b.m_yz;
    m_zz = a.m_zz + b.m_zz;
}

// 0x8013BF48
void PhSymMat::Scale(float s) {
    m_xx *= s;
    m_xy *= s;
    m_xz *= s;
    m_yy *= s;
    m_yz *= s;
    m_zz *= s;
}

// 0x8013BF94
void PhSymMat::Scale(const PhSymMat& m, float s) {
    m_xx = m.m_xx * s;
    m_xy = m.m_xy * s;
    m_xz = m.m_xz * s;
    m_yy = m.m_yy * s;
    m_yz = m.m_yz * s;
    m_zz = m.m_zz * s;
}

// 0x8013BFE0
// NONMATCHING: float register allocation
void PhSymMat::Rotate(const rmt::Matrix& r) {
    PhSymMat t;
    float cx = r.m[0][0];
    float cy = r.m[1][0];
    float cz = r.m[2][0];
    float a0 = m_xx * cx + m_xy * cy + m_xz * cz;
    float a1 = m_xy * cx + m_yy * cy + m_yz * cz;
    float a2 = m_xz * cx + m_yz * cy + m_zz * cz;
    t.m_xx = a0 * cx + a1 * cy + a2 * cz;
    t.m_xz = a0 * r.m[0][2] + a1 * r.m[1][2] + a2 * r.m[2][2];
    cx = r.m[0][1];
    cy = r.m[1][1];
    cz = r.m[2][1];
    t.m_xy = a0 * cx + a1 * cy + a2 * cz;
    a0 = m_xx * cx + m_xy * cy + m_xz * cz;
    a1 = m_xy * cx + m_yy * cy + m_yz * cz;
    a2 = m_xz * cx + m_yz * cy + m_zz * cz;
    t.m_yy = a0 * cx + a1 * cy + a2 * cz;
    cx = r.m[0][2];
    cy = r.m[1][2];
    cz = r.m[2][2];
    t.m_yz = a0 * cx + a1 * cy + a2 * cz;
    a0 = m_xx * cx + m_xy * cy + m_xz * cz;
    a1 = m_xy * cx + m_yy * cy + m_yz * cz;
    a2 = m_xz * cx + m_yz * cy + m_zz * cz;
    t.m_zz = a0 * cx + a1 * cy + a2 * cz;
    *this = t;
}

// 0x8013C1E8
// NONMATCHING: 93.9%: first block only: our scheduler hoists the m_xy load, so v.z/v.y land in f8/f7 (target f6/f5)
void PhSymMat::CrossMult(const rmt::Vector& v) {
    PhSymMat t;
    float a = -m_yy * v.z + m_yz * v.y;
    float b = -m_yz * v.z + m_zz * v.y;
    float c = -m_xy * v.z + m_xz * v.y;
    t.m_xx = -a * v.z + b * v.y;
    t.m_xz = -c * v.y + a * v.x;
    t.m_xy = c * v.z - b * v.x;
    a = m_xx * v.z - m_xz * v.x;
    b = m_xz * v.z - m_zz * v.x;
    t.m_yy = a * v.z - b * v.x;
    t.m_yz = -a * v.y;
    a = -m_xx * v.y + m_xy * v.x;
    b = -m_xy * v.y + m_yy * v.x;
    t.m_zz = -a * v.y + b * v.x;
    *this = t;
}

// 0x8013C35C
void PhSymMat::Transform(const rmt::Vector* in, rmt::Vector* out) const {
    out->x = m_xx * in->x + m_xy * in->y + m_xz * in->z;
    out->y = m_xy * in->x + m_yy * in->y + m_yz * in->z;
    out->z = m_xz * in->x + m_yz * in->y + m_zz * in->z;
}

// 0x8013C3F0
// NONMATCHING: float register allocation
void PhSymMat::Invert(const PhSymMat& m) {
    float s = 1.0f / m.m_xx;
    PhSymMat t;
    t.m_xx = m.m_xx * s;
    t.m_xy = m.m_xy * s;
    t.m_xz = m.m_xz * s;
    t.m_yy = m.m_yy * s;
    t.m_yz = m.m_yz * s;
    t.m_zz = m.m_zz * s;
    float p = t.m_zz * (t.m_xx * t.m_yy);
    if (0.0f == p) {
        Zero();
        return;
    }
    *this = t;
    float det = p + m_xz * (2.0f * m_xy * m_yz) - m_yy * (m_xz * m_xz) - m_zz * (m_xy * m_xy) -
                m_xx * (m_yz * m_yz);
    float inv = s / det;
    t.m_xx = inv * (m_yy * m_zz - m_yz * m_yz);
    t.m_xy = inv * -(m_xy * m_zz - m_yz * m_xz);
    t.m_xz = inv * (m_xy * m_yz - m_yy * m_xz);
    t.m_yy = inv * (m_xx * m_zz - m_xz * m_xz);
    t.m_yz = inv * -(m_xx * m_yz - m_xy * m_xz);
    t.m_zz = inv * (m_xx * m_yy - m_xy * m_xy);
    *this = t;
}

// 0x8013C618
void PhSymMat::Identity() {
    m_xx = m_yy = m_zz = 1.0f;
    m_xy = m_xz = m_yz = 0.0f;
}

// 0x8013C63C
void PhSymMat::Zero() {
    m_xy = m_xz = m_yz = m_xx = m_yy = m_zz = 0.0f;
}
