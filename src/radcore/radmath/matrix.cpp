// UNIT-NOTE: real TU = radmath matrix.cpp: .text 0x801A1EEC-0x801A2E08, .data 0x8025C698-0x8025C6D8
// (the identity matrix), .sdata2 0x802ABD20-0x802ABD38.
#define RMT_VECTOR_COPY_CTOR
#define RMT_VECTOR_ASSIGN
#include "radmath/matrix.hpp"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)

namespace rmt {

#define Sin fn_801034A4
#define Cos fn_80103310

static float s_identity[4][4] = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 1.0f},
};

// 0x801A1EEC
Matrix::Matrix(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
               float m20, float m21, float m22, float m23, float m30, float m31, float m32, float m33) {
    m[0][0] = m00;
    m[0][1] = m01;
    m[0][2] = m02;
    m[0][3] = m03;
    m[1][0] = m10;
    m[1][1] = m11;
    m[1][2] = m12;
    m[1][3] = m13;
    m[2][0] = m20;
    m[2][1] = m21;
    m[2][2] = m22;
    m[2][3] = m23;
    m[3][0] = m30;
    m[3][1] = m31;
    m[3][2] = m32;
    m[3][3] = m33;
}

// 0x801A1F58
void Matrix::Identity() {
    *this = *(Matrix*)s_identity;
}

// 0x801A1FE4
void Matrix::IdentityTranslation() {
    m[3][0] = m[3][1] = m[3][2] = 0.0f;
}

// 0x801A1FF8
void Matrix::IdentityProjection() {
    m[0][3] = m[1][3] = m[2][3] = 0.0f;
    m[3][3] = 1.0f;
}

// 0x801A2014
Matrix& Matrix::FillRotateX(float angle) {
    m[0][0] = 1.0f;
    m[0][1] = m[0][2] = m[1][0] = m[2][0] = 0.0f;
    float s = Sin(angle);
    float c = Cos(angle);
    m[1][1] = m[2][2] = c;
    m[2][1] = -s;
    m[1][2] = s;
    return *this;
}

// 0x801A2094
Matrix& Matrix::FillRotateY(float angle) {
    m[1][1] = 1.0f;
    m[0][1] = m[1][0] = m[1][2] = m[2][1] = 0.0f;
    float s = Sin(angle);
    float c = Cos(angle);
    m[0][0] = m[2][2] = c;
    m[0][2] = -s;
    m[2][0] = s;
    return *this;
}

// 0x801A2114
Matrix& Matrix::FillRotateZ(float angle) {
    m[2][2] = 1.0f;
    m[0][2] = m[1][2] = m[2][0] = m[2][1] = 0.0f;
    float s = Sin(angle);
    float c = Cos(angle);
    m[0][0] = m[1][1] = c;
    m[1][0] = -s;
    m[0][1] = s;
    return *this;
}

// 0x801A2194
// NONMATCHING: the target frame is 0x10 bigger and also saves f29 (angle kept in f29 across Normalize, y later reuses it); the float products are scheduled in a different order. Same values stored
// Rotation of `angle` radians about `axis` (through the unit quaternion).
Matrix& Matrix::FillRotation(const Vector& axis, float angle) {
    Vector a;
    a.Normalize(axis);
    float half = 0.5f * angle;
    float s = Sin(half);
    float w = Cos(half);
    float x = a.x * s;
    float y = a.y * s;
    float z = a.z * s;
    float x2 = 2.0f * x;
    float y2 = 2.0f * y;
    float z2 = 2.0f * z;
    float xx = x * x2;
    float xy = x * y2;
    float xz = x * z2;
    float yy = y * y2;
    float yz = y * z2;
    float zz = z * z2;
    float wx = w * x2;
    float wy = w * y2;
    float wz = w * z2;
    m[0][0] = 1.0f - (yy + zz);
    m[0][1] = xy - wz;
    m[0][2] = xz + wy;
    m[1][0] = xy + wz;
    m[1][1] = 1.0f - (xx + zz);
    m[1][2] = yz - wx;
    m[2][0] = xz - wy;
    m[2][1] = yz + wx;
    m[2][2] = 1.0f - (xx + yy);
    return *this;
}

// 0x801A22A4
Matrix& Matrix::FillRotateXYZ(float x, float y, float z) {
    float sx = Sin(x);
    float cx = Cos(x);
    float sy = Sin(y);
    float cy = Cos(y);
    float sz = Sin(z);
    float cz = Cos(z);
    float sxsy = sx * sy;
    float cxsy = cx * sy;
    m[0][0] = cy * cz;
    m[0][1] = cy * sz;
    m[0][2] = -sy;
    m[1][0] = sxsy * cz - cx * sz;
    m[1][1] = sxsy * sz + cx * cz;
    m[1][2] = sx * cy;
    m[2][0] = cxsy * cz + sx * sz;
    m[2][1] = cxsy * sz - sx * cz;
    m[2][2] = cx * cy;
    return *this;
}

// 0x801A23BC
Matrix& Matrix::FillRotateYZX(float x, float y, float z) {
    float sx = Sin(x);
    float cx = Cos(x);
    float sy = Sin(y);
    float cy = Cos(y);
    float sz = Sin(z);
    float cz = Cos(z);
    float cxcy = cx * cy;
    float sxsy = sx * sy;
    float sxcy = sx * cy;
    float cxsy = cx * sy;
    m[0][0] = cy * cz;
    m[0][1] = sxsy + cxcy * sz;
    m[0][2] = sxcy * sz - cxsy;
    m[1][0] = -sz;
    m[1][1] = cx * cz;
    m[1][2] = sx * cz;
    m[2][0] = sy * cz;
    m[2][1] = cxsy * sz - sxcy;
    m[2][2] = cxcy + sxsy * sz;
    return *this;
}

// 0x801A24CC
void Matrix::FillTranslate(const Vector& v) {
    m[3][0] = v.x;
    m[3][1] = v.y;
    m[3][2] = v.z;
}

// 0x801A24E8
void Matrix::FillScale(float x, float y, float z) {
    m[0][1] = m[0][2] = m[1][0] = m[1][2] = m[2][0] = m[2][1] = 0.0f;
    m[0][0] = x;
    m[1][1] = y;
    m[2][2] = z;
}

// 0x801A2514
Matrix& Matrix::FillHeadingXZ(const Vector& heading) {
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    m[0][1] = m[0][2] = m[1][0] = m[1][2] = m[2][0] = m[2][1] = 0.0f;
    Vector h(heading.x, 0.0f, heading.z);
    float scale = 1.0f / Sqrt(h.MagnitudeSqr());
    float x = h.x * scale;
    float z = h.z * scale;
    m[0][0] = z;
    m[0][2] = -x;
    m[2][0] = x;
    m[2][2] = z;
    return *this;
}

// 0x801A25BC
Matrix& Matrix::FillHeadingXY(const Vector& heading) {
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    m[0][1] = m[0][2] = m[1][0] = m[1][2] = m[2][0] = m[2][1] = 0.0f;
    Vector h(heading.x, heading.y, 0.0f);
    float scale = 1.0f / Sqrt(h.MagnitudeSqr());
    float x = h.x * scale;
    float y = h.y * scale;
    m[0][0] = x;
    m[0][1] = y;
    m[1][0] = -y;
    m[1][1] = x;
    return *this;
}

// 0x801A2664
Matrix& Matrix::FillHeading(const Vector& heading, const Vector& up) {
    Row(2) = heading;
    Row(2).Normalize();
    Row(0).CrossProduct(up, heading);
    Row(1).CrossProduct(heading, Row(0));
    Row(0).Normalize();
    Row(1).Normalize();
    return *this;
}

// 0x801A2700
void Matrix::Transpose() {
    float m01 = m[0][1];
    float m02 = m[0][2];
    float m03 = m[0][3];
    float m12 = m[1][2];
    float m13 = m[1][3];
    float m23 = m[2][3];
    m[0][1] = m[1][0];
    m[0][2] = m[2][0];
    m[0][3] = m[3][0];
    m[1][2] = m[2][1];
    m[1][3] = m[3][1];
    m[2][3] = m[3][2];
    m[1][0] = m01;
    m[2][0] = m02;
    m[3][0] = m03;
    m[2][1] = m12;
    m[3][1] = m13;
    m[3][2] = m23;
}

// 0x801A2764
// Inverse of an orthonormal transform.
Matrix& Matrix::InvertOrtho() {
    float tx = -m[3][0];
    float ty = -m[3][1];
    float tz = -m[3][2];
    Transpose();
    IdentityProjection();
    m[3][0] = tx * m[0][0] + ty * m[1][0] + tz * m[2][0];
    m[3][1] = tx * m[0][1] + ty * m[1][1] + tz * m[2][1];
    m[3][2] = tx * m[0][2] + ty * m[1][2] + tz * m[2][2];
    return *this;
}

inline bool IsNear(float x, float lo, float hi) {
    bool result = false;
    if (x >= lo && x <= hi) {
        result = true;
    }
    return result;
}

// 0x801A2848
// NONMATCHING: float scheduling/register allocation only in the cofactor block (f26-f31 assigned differently); frame and stores identical
// General affine inverse (InvertOrtho when the determinant is 1).
Matrix& Matrix::Invert() {
    float det = m[2][2] * (m[0][0] * m[1][1]);
    det += m[2][0] * (m[0][1] * m[1][2]);
    det += m[2][1] * (m[0][2] * m[1][0]);
    det += m[2][0] * (-m[0][2] * m[1][1]);
    det += m[2][2] * (-m[0][1] * m[1][0]);
    det += m[2][1] * (-m[0][0] * m[1][2]);
    if (IsNear(det, 0.999999f, 1.000001f)) {
        InvertOrtho();
        return *this;
    }
    float inv = 1.0f / det;
    Matrix t;
    t.m[0][0] = inv * (m[1][1] * m[2][2] - m[1][2] * m[2][1]);
    t.m[1][0] = -(inv * (m[1][0] * m[2][2] - m[1][2] * m[2][0]));
    t.m[2][0] = inv * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    t.m[0][1] = -(inv * (m[0][1] * m[2][2] - m[0][2] * m[2][1]));
    t.m[1][1] = inv * (m[0][0] * m[2][2] - m[0][2] * m[2][0]);
    t.m[2][1] = -(inv * (m[0][0] * m[2][1] - m[0][1] * m[2][0]));
    t.m[0][2] = inv * (m[0][1] * m[1][2] - m[0][2] * m[1][1]);
    t.m[1][2] = -(inv * (m[0][0] * m[1][2] - m[0][2] * m[1][0]));
    t.m[2][2] = inv * (m[0][0] * m[1][1] - m[0][1] * m[1][0]);
    t.m[3][0] = m[3][0];
    t.m[3][1] = m[3][1];
    t.m[3][2] = m[3][2];
    t.m[3][0] = -(m[3][0] * t.m[0][0] + m[3][1] * t.m[1][0] + m[3][2] * t.m[2][0]);
    t.m[3][1] = -(m[3][0] * t.m[0][1] + m[3][1] * t.m[1][1] + m[3][2] * t.m[2][1]);
    t.m[3][2] = -(m[3][0] * t.m[0][2] + m[3][1] * t.m[1][2] + m[3][2] * t.m[2][2]);
    t.m[3][3] = m[3][3];
    *this = t;
    IdentityProjection();
    return *this;
}

// 0x801A2BE0
// Re-orthonormalises the rotation rows from row 0 (forward) and row 1 (up).
Matrix& Matrix::OrthoNormal() {
    Vector x = Row(0);
    Vector y2;
    Vector z;
    Vector y = Row(1);
    x.Normalize();
    z.CrossProduct(x, y);
    z.Normalize();
    y2.CrossProduct(z, x);
    Row(0) = x;
    Row(1) = y2;
    Row(2) = z;
    return *this;
}

// 0x801A2CC0
Vector* Matrix::Transform(const Vector& in, Vector* out) const {
    out->x = m[0][0] * in.x + m[1][0] * in.y + m[2][0] * in.z + m[3][0];
    out->y = m[0][1] * in.x + m[1][1] * in.y + m[2][1] * in.z + m[3][1];
    out->z = m[0][2] * in.x + m[1][2] * in.y + m[2][2] * in.z + m[3][2];
    return out;
}

// 0x801A2D70
Vector* Matrix::Rotate(const Vector& in, Vector* out) const {
    out->x = m[0][0] * in.x + m[1][0] * in.y + m[2][0] * in.z;
    out->y = m[0][1] * in.x + m[1][1] * in.y + m[2][1] * in.z;
    out->z = m[0][2] * in.x + m[1][2] * in.y + m[2][2] * in.z;
    return out;
}

} // namespace rmt
