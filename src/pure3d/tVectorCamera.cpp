// UNIT-NOTE: the tVectorCamera TU: .text 0x80163530-0x80163758 (ctor, dtor, the three setters,
// UpdateMatrices), vtable 0x802517A0.
#define RMT_VECTOR_ASSIGN
#include "pure3d/tVectorCamera.h"

// No pure3d TU uses fused multiply-add (no fmadds anywhere in the pure3d asm).
#pragma fp_contract off

// 0x80163530
tVectorCamera::tVectorCamera() {
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_direction.x = 0.0f;
    m_direction.y = 0.0f;
    m_direction.z = 1.0f;
    m_vup.x = 0.0f;
    m_vup.y = 1.0f;
    m_vup.z = 0.0f;
}

// 0x80163598
tVectorCamera::~tVectorCamera() {}

// 0x801635FC
void tVectorCamera::SetDirection(const rmt::Vector& direction) {
    m_direction.x = direction.x;
    m_direction.y = direction.y;
    m_direction.z = direction.z;
    m_valid = false;
}

// 0x80163620
void tVectorCamera::SetVUp(const rmt::Vector& up) {
    m_vup.x = up.x;
    m_vup.y = up.y;
    m_vup.z = up.z;
    m_valid = false;
}

// 0x80163644
void tVectorCamera::SetPosition(const rmt::Vector& position) {
    m_position.x = position.x;
    m_position.y = position.y;
    m_position.z = position.z;
    m_valid = false;
}

// Stand-ins for the radmath Matrix row accessors the original used (each inline level with a
// pointer local adds a frame slot: the target frame is 0x28).
inline rmt::Vector* GetRow3(rmt::Matrix& m) {
    rmt::Vector* r = (rmt::Vector*)m.m[3];
    return r;
}
inline void SetRow(rmt::Matrix& m, const rmt::Vector& v) {
    rmt::Vector* r = GetRow3(m);
    *r = v;
}

// 0x80163668
void tVectorCamera::UpdateMatrices() {
    m_direction.Normalize();
    m_vup.Normalize();
    m_cameraToWorld.FillHeading(m_direction, m_vup);
    SetRow(m_cameraToWorld, m_position);
    m_worldToCamera = m_cameraToWorld;
    m_worldToCamera.InvertOrtho();
    m_valid = true;
}
