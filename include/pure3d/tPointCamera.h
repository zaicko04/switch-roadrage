#ifndef PURE3D_TPOINTCAMERA_H
#define PURE3D_TPOINTCAMERA_H

// pure3d tPointCamera: a camera given by a position, a target, an up vector and a twist (roll)
// angle. TU .text 0x80155774-0x80155ADC; vtable 0x8024F9D8 (tCamera's slots, UpdateMatrices
// overridden). size 0x118. The setters only store the vector and clear m_valid; the matrices are
// rebuilt lazily by UpdateMatrices().
#include "pure3d/tCamera.h"

class tPointCamera : public tCamera {
public:
    tPointCamera();
    virtual ~tPointCamera();
    virtual void UpdateMatrices(); // 0x5C

    void SetTarget(const rmt::Vector& target);     // 0x80155844
    void SetPosition(const rmt::Vector& position); // 0x80155868
    void SetVUp(const rmt::Vector& up);            // 0x8015588C
    void GetTarget(rmt::Vector* target);           // 0x801558B0
    void GetPosition(rmt::Vector* position);       // 0x801558CC
    void GetVUp(rmt::Vector* up);                  // 0x801558E8

    unsigned int m_unkEC;   // 0xEC
    rmt::Vector m_position; // 0xF0
    rmt::Vector m_target;   // 0xFC
    rmt::Vector m_vup;      // 0x108
    float m_twist;          // 0x114
};

#endif
