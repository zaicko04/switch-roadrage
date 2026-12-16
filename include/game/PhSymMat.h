#ifndef GAME_PHSYMMAT_H
#define GAME_PHSYMMAT_H
#define GAME_PHSYMMAT_TODO // the stand-ins in other headers

// PhSymMat: symmetric 3x3 matrix (inertia tensors). TU: game/PhSTreeObj.cpp, second TU
// (.text 0x8013BE24-0x8013C65C, .data 0x8024D3A8-0x8024D3C0, vtable 0x8024D3B4). size 0x1C.
// The ctor/dtor are not inline (other TUs call them out of line); they are inlined only inside
// the PhSymMat TU itself.

#include "radmath/radmath.hpp"

class PhSymMat {
public:
    PhSymMat();                                           // 0x8013BE24
    virtual ~PhSymMat();                                  // 0x8013BE34
    void Add(const PhSymMat& m);                          // 0x8013BE80 (this += m)
    void Add(const PhSymMat& a, const PhSymMat& b);       // 0x8013BEE4 (this = a + b)
    void Scale(float s);                                  // 0x8013BF48 (this *= s)
    void Scale(const PhSymMat& m, float s);               // 0x8013BF94 (this = m * s)
    void Rotate(const rmt::Matrix& r);                    // 0x8013BFE0 (this = r^T this r)
    void CrossMult(const rmt::Vector& v);                 // 0x8013C1E8
    void Transform(const rmt::Vector* in, rmt::Vector* out) const; // 0x8013C35C (out = this * in)
    void Invert(const PhSymMat& m);                       // 0x8013C3F0 (this = m^-1)
    void Identity();                                      // 0x8013C618
    void Zero();                                          // 0x8013C63C

    float m_xx; // 0x04
    float m_xy; // 0x08
    float m_xz; // 0x0C
    float m_yy; // 0x10
    float m_yz; // 0x14
    float m_zz; // 0x18
};

#endif
