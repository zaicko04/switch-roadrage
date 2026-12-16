// UNIT-NOTE: the tPointCamera TU: .text 0x80155774-0x80155ADC (ctor, dtor, the vector setters and
// getters, UpdateMatrices).
#define RMT_VECTOR_ASSIGN
#include "pure3d/tPointCamera.h"

// No pure3d TU uses fused multiply-add (no fmadds anywhere in the pure3d asm).
#pragma fp_contract off

// 0x80155774
tPointCamera::tPointCamera() {
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_target.x = 0.0f;
    m_target.y = 0.0f;
    m_target.z = 0.0f;
    m_vup.x = 0.0f;
    m_vup.y = 1.0f;
    m_vup.z = 0.0f;
    m_twist = 0.0f;
}

// 0x801557E0
tPointCamera::~tPointCamera() {}

// 0x80155844
void tPointCamera::SetTarget(const rmt::Vector& target) {
    m_target.x = target.x;
    m_target.y = target.y;
    m_target.z = target.z;
    m_valid = false;
}

// 0x80155868
void tPointCamera::SetPosition(const rmt::Vector& position) {
    m_position.x = position.x;
    m_position.y = position.y;
    m_position.z = position.z;
    m_valid = false;
}

// 0x8015588C
void tPointCamera::SetVUp(const rmt::Vector& up) {
    m_vup.x = up.x;
    m_vup.y = up.y;
    m_vup.z = up.z;
    m_valid = false;
}

// 0x801558B0
void tPointCamera::GetTarget(rmt::Vector* target) {
    target->x = m_target.x;
    target->y = m_target.y;
    target->z = m_target.z;
}

// 0x801558CC
void tPointCamera::GetPosition(rmt::Vector* position) {
    position->x = m_position.x;
    position->y = m_position.y;
    position->z = m_position.z;
}

// 0x801558E8
void tPointCamera::GetVUp(rmt::Vector* up) {
    up->x = m_vup.x;
    up->y = m_vup.y;
    up->z = m_vup.z;
}

// 0x80155904
void tPointCamera::UpdateMatrices() {
    rmt::Vector dir;
    rmt::Matrix heading;
    heading.Identity();
    dir.Sub(m_target, m_position);
    dir.Normalize();
    if (dir.DotProduct(m_vup) == 1.0f) {
        if (dir.y != 0.0f || dir.z != 0.0f) {
            heading.FillHeading(dir, rmt::Vector(1.0f, 0.0f, 0.0f));
        } else {
            heading.FillHeading(dir, rmt::Vector(0.0f, 1.0f, 0.0f));
        }
    } else {
        heading.FillHeading(dir, m_vup);
    }
    rmt::Matrix twist;
    twist.Identity();
    twist.FillRotateZ(m_twist);
    m_cameraToWorld.Mult(twist, heading);
    m_cameraToWorld.Row(3) = m_position;
    m_worldToCamera = m_cameraToWorld;
    m_worldToCamera.InvertOrtho();
    m_valid = true;
}
