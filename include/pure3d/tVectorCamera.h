#ifndef PURE3D_TVECTORCAMERA_H
#define PURE3D_TVECTORCAMERA_H

// pure3d tVectorCamera: a camera given by a position, a view direction and an up vector.
// TU .text 0x80163530-0x80163758 (ctor, dtor, the three setters, UpdateMatrices);
// vtable 0x802517A0 (tCamera's slots, UpdateMatrices overridden). size 0x118. The setters only
// store the vector and clear m_valid; the matrices are rebuilt lazily by UpdateMatrices().
#include "pure3d/tCamera.h"

class tVectorCamera : public tCamera {
public:
    tVectorCamera();
    virtual ~tVectorCamera();
    virtual void UpdateMatrices(); // 0x5C

    void SetDirection(const rmt::Vector& direction); // 0x801635FC
    void SetVUp(const rmt::Vector& up);              // 0x80163620
    void SetPosition(const rmt::Vector& position);   // 0x80163644

    unsigned int m_unkEC;    // 0xEC
    rmt::Vector m_position;  // 0xF0
    rmt::Vector m_direction; // 0xFC
    rmt::Vector m_vup;       // 0x108
    unsigned int m_unk114;   // 0x114
};

#endif
