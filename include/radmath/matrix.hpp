#ifndef RADMATH_MATRIX_HPP
#define RADMATH_MATRIX_HPP

// radmath rmt::Matrix: 4x4 row-major, rows 0-2 = orientation, row 3 = translation.
// Out-of-line code in src/radcore/radmath/matrix.cpp (0x801A1EEC-0x801A2E08; Mult 0x801A3D30 is
// in the vector TU, src/radcore/radmath/vector.cpp); names are from behaviour. The Fill*/Invert* members return *this. Matrix() is an inline user-declared ctor (weak
// copy at 0x80095094, TrafficManager).

#include "radmath/vector.hpp"

namespace rmt {

class Matrix {
public:
    Matrix() {}

    Vector& Row(int i) { return *(Vector*)m[i]; }
    const Vector& Row(int i) const { return *(const Vector*)m[i]; }

    Matrix(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
           float m20, float m21, float m22, float m23, float m30, float m31, float m32,
           float m33);                                           // 0x801A1EEC (scenegraph's static identity)
    void Identity();                                             // 0x801A1F58 (copy of a static identity)
    void IdentityTranslation();                                  // 0x801A1FE4 (row 3 xyz = 0)
    void IdentityProjection();                                   // 0x801A1FF8 (column 3 = 0,0,0,1)
    Matrix& FillRotateX(float angle);                              // 0x801A2014
    Matrix& FillRotateY(float angle);                              // 0x801A2094
    Matrix& FillRotateZ(float angle);                              // 0x801A2114
    Matrix& FillRotation(const Vector& axis, float angle);       // 0x801A2194 (via the unit quaternion)
    Matrix& FillRotateXYZ(float x, float y, float z);              // 0x801A22A4 (Rx * Ry * Rz)
    Matrix& FillRotateYZX(float x, float y, float z);              // 0x801A23BC (Ry * Rz * Rx)
    void FillTranslate(const Vector& v);                         // 0x801A24CC
    void FillScale(float x, float y, float z);                   // 0x801A24E8
    Matrix& FillHeadingXZ(const Vector& heading);                  // 0x801A2514 (yaw from x/z)
    Matrix& FillHeadingXY(const Vector& heading);                  // 0x801A25BC (roll from x/y)
    Matrix& FillHeading(const Vector& heading, const Vector& up);  // 0x801A2664
    void Transpose();                                            // 0x801A2700
    Matrix& InvertOrtho();                                         // 0x801A2764
    Matrix& Invert();                                              // 0x801A2848
    Matrix& OrthoNormal();                                       // 0x801A2BE0 (rows 0/1 -> orthonormal basis)
    Vector* Transform(const Vector& in, Vector* out) const;        // 0x801A2CC0 (rotate + translate)
    Vector* Rotate(const Vector& in, Vector* out) const;           // 0x801A2D70 (rotate only)
    Matrix& Mult(const Matrix& a, const Matrix& b);              // 0x801A3D30 (*this = a * b; returns *this)
    void Mult(const Matrix& b) {
        Matrix t;
        t.Mult(*this, b);
        *this = t;
    }

    float m[4][4];
};

} // namespace rmt

#endif
