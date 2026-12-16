#ifndef RADMATH_VECTOR_HPP
#define RADMATH_VECTOR_HPP

// radmath (Radical math library) rmt::Vector and the free helpers. The out-of-line code lives in
// src/radcore/radmath/util.cpp (0x801A3770-0x801A3AF8) and vector.cpp (0x801A3AF8-0x801A3F00);
// names are from behaviour.
// Evidence for the inline members: weak out-of-line copies of Vector() (0x800579A8, cGridLoader)
// and Vector(const Vector&) (0x800BF484, CameraChain) are emitted by game TUs, so both are
// user-declared inlines; CameraChain's operator+= takes its argument by value.

extern "C" float sqrtf(float x);

namespace rmt {

class Matrix;

inline float Sqrt(float x) { return sqrtf(x); }
inline float Abs(float x) {
    int i = *(int*)&x & 0x7FFFFFFF;
    return *(float*)&i;
}
inline bool Epsilon(float x, float eps) {
    bool result = false;
    if (x >= -eps && x <= eps) {
        result = true;
    }
    return result;
}
// Small helpers the physics library uses (all inline; no out-of-line copies exist).
inline float Sqr(float x) { return x * x; }
inline float Min(float a, float b) { return a < b ? a : b; }
inline float Max(float a, float b) { return a < b ? b : a; }

// 0x801A3770: atan2 of y over x in [0, 2 pi) (0 when x is 0)
float ATan2(float x, float y);
// 0x801A3830: r = |(x, y)|, theta = ATan2(x, y)
void CartesianToPolar(float x, float y, float* r, float* theta);
// 0x801A38D4
void CartesianToSpherical(float x, float y, float z, float* r, float* theta, float* phi);
// 0x801A3A50: x = r sin(phi) cos(theta), y = r sin(phi) sin(theta), z = r cos(phi)
void SphericalToCartesian(float r, float theta, float phi, float* x, float* y, float* z);

class Vector {
public:
    Vector() {}
    Vector(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
#if defined(RMT_VECTOR_COPY_CTOR) && !defined(PORT)
    // (PORT: never declared. A user copy ctor makes Vector non-trivial for calls, which on ARM
    // changes how it is returned and passed: s0-s2 vs a hidden pointer. Opting in per TU would
    // break calls between TUs that disagree.)
    // The real Vector has this inline copy ctor (CameraChain's TU emits a weak copy, 0x800BF484),
    // but enabling it for every TU regresses ~15 units whose by-value Vector stand-ins (e.g. the
    // cGridManager::Move inlines) were tuned without it. Opt-in until those are re-tuned.
    Vector(const Vector& v) : x(v.x), y(v.y), z(v.z) {}
#endif
#ifdef RMT_VECTOR_ASSIGN
    // Float-wise assignment. With it every Vector copy in a TU becomes lfs/stfs (CW then also
    // copies float-wise in the implicit copy ctor); without it copies are lwz/stw. Most TUs match
    // only without it (TripManager, CNavManager, Passenger_2, SkidMark copy with lwz/stw), but
    // TriggerVolume, TriggerVolumeTracker and CameraChain copy float-wise. Opt-in until the
    // real declaration is settled.
    Vector& operator=(const Vector& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
#endif

    void Set(float x_, float y_, float z_) {
        x = x_;
        y = y_;
        z = z_;
    }

    Vector operator-(const Vector& v) const { return Vector(x - v.x, y - v.y, z - v.z); }
    Vector operator+(const Vector& v) const { return Vector(x + v.x, y + v.y, z + v.z); }
    Vector operator*(float s) const { return Vector(x * s, y * s, z * s); }
    Vector& operator+=(Vector v) {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }

    void Sub(const Vector& v) {
        x -= v.x;
        y -= v.y;
        z -= v.z;
    }
    void Sub(const Vector& a, const Vector& b) {
        x = a.x - b.x;
        y = a.y - b.y;
        z = a.z - b.z;
    }
    void Scale(float s) {
        x *= s;
        y *= s;
        z *= s;
    }
    // Component-wise in-place helpers (the physics library writes every component separately;
    // operator+ / operator* temporaries cost frame space and scheduling there).
    void Add(const Vector& v) {
        x += v.x;
        y += v.y;
        z += v.z;
    }
    void Add(const Vector& a, const Vector& b) {
        x = a.x + b.x;
        y = a.y + b.y;
        z = a.z + b.z;
    }
    void Scale(const Vector& v, float s) {
        x = v.x * s;
        y = v.y * s;
        z = v.z * s;
    }
    // *this = a + b * s
    void ScaleAdd(const Vector& a, float s, const Vector& b) {
        x = a.x + b.x * s;
        y = a.y + b.y * s;
        z = a.z + b.z * s;
    }
    float DotProduct(const Vector& v) const { return x * v.x + y * v.y + z * v.z; }
    float MagnitudeSqr() const { return x * x + y * y + z * z; }
    float Magnitude() const { return Sqrt(MagnitudeSqr()); }

    bool Equals(const Vector& v, float epsilon) const;           // 0x801A3AF8
    Vector& Transform(const Matrix& m);                          // 0x801A3BC4 (m.Transform(*this); returns *this)
    Vector& Rotate(const Matrix& m);                             // 0x801A3C18 (m.Rotate(*this); returns *this)
    // 0x801A3C6C: euler angles of m's rotation, inverse of Matrix::FillRotateYZX (x = atan2(m12, m11),
    // y = atan2(m20, m00), z = asin(-m10); all 0 when |m10| is 1). Returns *this.
    Vector& ExtractEulerYZX(const Matrix& m);
    void CrossProduct(const Vector& v);                          // 0x801A3E28 (*this = *this x v)
    void CrossProduct(const Vector& a, const Vector& b);         // 0x801A3E64 (*this = a x b)
    void Normalize();                                            // 0x801A3EA0
    void Normalize(const Vector& v);                             // 0x801A3ED0

    float x, y, z;
};

} // namespace rmt

#endif
