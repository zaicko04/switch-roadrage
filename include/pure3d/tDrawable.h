#ifndef PURE3D_TDRAWABLE_H
#define PURE3D_TDRAWABLE_H

// pure3d tDrawable: the abstract displayable entity. vtable 0x8024E124 (6 slots), size 0x10.
// The tDrawable TU is .text 0x801457E4-0x80146390 (provisional unit pure3d/tDrawable_2.cpp):
// GetBoundingBox 0x801457E4, GetBoundingSphere 0x8014586C, DisplayBoundingBox 0x801458DC,
// ProcessShaders 0x80146388. The inline dtor is emitted weak (first copy 0x800BD5E4).
//
// pure3d/tGeometry.h and game/SimpsonGeometry.h carry an older TODO(header) copy of tDrawable /
// tBox3D / tSphere under the guard PURE3D_TGEOMETRY_SGEO_TODO (same layout, slots 0x10/0x14 named
// vf10/vf14). When that copy came first this header adds nothing; include tGeometry.h BEFORE
// this header when a file needs both.
#include "pure3d/tEntity.h"

struct tColour;

#ifndef PURE3D_TGEOMETRY_SGEO_TODO
#define PURE3D_TDRAWABLE_OWN

struct tBox3D {
    float m_low[3];  // 0x0
    float m_high[3]; // 0xC
};

struct tSphere {
    float m_centre[3]; // 0x0
    float m_radius;    // 0xC
};

// vtable 0x8024E124, size 0x10
class tDrawable : public tEntity {
public:
    tDrawable() {}
    virtual ~tDrawable() {}                             // 0x08 (weak)
    virtual void Display() = 0;                         // 0x0C
    virtual void DisplayBoundingBox(tColour colour);    // 0x10 0x801458DC
    virtual void ProcessShaders(void* callback);        // 0x14 0x80146388
    virtual void GetBoundingBox(tBox3D* box);           // 0x18 0x801457E4
    virtual void GetBoundingSphere(tSphere* sphere);    // 0x1C 0x8014586C
};
#endif

#endif
