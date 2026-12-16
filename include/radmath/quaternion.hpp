#ifndef RADMATH_QUATERNION_HPP
#define RADMATH_QUATERNION_HPP

// radmath rmt::Quaternion (w first). Out-of-line code in src/radcore/radmath/quaternion.cpp
// (0x801A2E08-0x801A35A8); names are from behaviour. The real class has an empty inline default
// ctor (a weak copy is emitted in pure3d/tPoseExpressionMixer).
//
// RMT_QUATERNION_TODO is the old stand-in guard; any remaining stand-in must not precede this header.
#ifdef RMT_QUATERNION_TODO
#error "radmath/quaternion.hpp must be included before any rmt::Quaternion stand-in"
#endif
#define RMT_QUATERNION_TODO

#include "radmath/matrix.hpp"

namespace rmt {

class Quaternion {
public:
    Quaternion() {}

    void Identity();                                    // 0x801A2E08 (1, 0, 0, 0)
    void Mult(const Quaternion& q);                     // 0x801A2E24 (*this = *this * q)
    Quaternion& Normalize();                            // 0x801A2EE0 (returns *this)
    Quaternion& BuildFromAngleXYZ(float x, float y, float z); // 0x801A2F74 (same order as Matrix::FillRotateXYZ)
    Matrix* ConvertToMatrix(Matrix* m) const;           // 0x801A3084 (rotation rows only; returns m)
    Quaternion& BuildFromMatrix(const Matrix& m);       // 0x801A3134
    void MakeClosest(const Quaternion& q);              // 0x801A3374 (negate *this if it is nearer to -q)
    Quaternion& Slerp(const Quaternion& a, const Quaternion& b, float t); // 0x801A3430

    float w, x, y, z;
};

} // namespace rmt

#endif
