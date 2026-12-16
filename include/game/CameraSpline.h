#ifndef GAME_CAMERASPLINE_H
#define GAME_CAMERASPLINE_H

// TODO(header): pure3d tRefCounted / tEntity (tEntity ctor 0x80146E40, dtor 0x80146E88)
#ifndef PURE3D_TREFCOUNTED_TODO
#define PURE3D_TREFCOUNTED_TODO
class tRefCounted {
public:
    tRefCounted();
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
extern "C" void fn_8015A4C0(tRefCounted* obj); // tRefCounted::Release
#endif
#if !defined(PURE3D_TENTITY_PE_TODO) && !defined(PURE3D_TCHUNKHANDLER_SGEO_TODO)
#define PURE3D_TENTITY_PE_TODO
class tEntity : public tRefCounted {
public:
    tEntity();
    virtual ~tEntity();
    unsigned long long m_uid; // 0x8
};
#endif
// end TODO(header)

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// A closed uniform cubic B-spline through a ring of control points (used by the NIS camera
// chains, see game/CameraChain.cpp). Loaded by CameraSplineLoader (chunk 0x1007).
// vtable 0x80210C64, size 0x2C
class CameraSpline : public tEntity {
public:
    CameraSpline();
    virtual ~CameraSpline();
    void SetPoints(rmt::Vector* points, unsigned int count);
    rmt::Vector* GetPoint(unsigned int i);
    bool Evaluate(rmt::Vector* out, float t);
    void Evaluate(rmt::Vector* out, float t, unsigned int i0, unsigned int i1, unsigned int i2,
                  unsigned int i3);

    rmt::Vector m_unk10;      // 0x10
    bool m_unk1C;             // 0x1C
    int m_unk20;              // 0x20
    unsigned int m_numPoints; // 0x24
    rmt::Vector* m_points;    // 0x28
};

#endif
