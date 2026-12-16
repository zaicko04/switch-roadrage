#ifndef GAME_TRIGGERVOLUME_H
#define GAME_TRIGGERVOLUME_H

// The TriggerVolume TU (src/game/TriggerVolume.cpp): .text 0x800A7B34-0x800A86E0 (the weak tail
// from 0x800A8584: TriggerVolume dtor, then the RectTriggerVolume and SphereTriggerVolume
// dtors and GetType), .data 0x80215B68-0x80215C58.

#include "pure3d/tEntity.h"

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

class TriggerLocator;

// A trigger volume placed in the world grid (loaded from "TriggerVolumes" chunks 0x1004 by
// TriggerVolumeLoader). Each one belongs to a TriggerLocator. vtable 0x80215C3C, size 0x20
class TriggerVolume : public tEntity {
public:
    TriggerVolume() : m_locator(0), m_frame(0), m_visitor(-1) {}
    virtual ~TriggerVolume();
    virtual bool Contains(rmt::Vector point, float radius) = 0;
    virtual bool IntersectsBox(rmt::Vector p0, rmt::Vector p1, rmt::Vector p2, rmt::Vector p3) = 0;
    virtual bool GetBoundingBox(rmt::Vector* low, rmt::Vector* high) = 0;
    virtual int GetType() = 0;

    bool IsActive();
    TriggerLocator* GetLocator() { return m_locator; }

    TriggerLocator* m_locator; // 0x10
    unsigned int m_frame;      // 0x14 frame of the last grid visit
    int m_visitor;             // 0x18 who visited it in that frame
    int m_unk1C;               // 0x1C
};

// vtable 0x80215C20, size 0x30
class SphereTriggerVolume : public TriggerVolume {
public:
    SphereTriggerVolume();
    SphereTriggerVolume(rmt::Vector centre, float radius);
    virtual bool Contains(rmt::Vector point, float radius);
    virtual bool IntersectsBox(rmt::Vector p0, rmt::Vector p1, rmt::Vector p2, rmt::Vector p3);
    virtual bool GetBoundingBox(rmt::Vector* low, rmt::Vector* high);
    virtual int GetType() { return 0; }

    bool IntersectsSegment(rmt::Vector start, rmt::Vector delta);

    rmt::Vector m_centre; // 0x20
    float m_radius;       // 0x2C
};

// An oriented box. vtable 0x80215BD4, size 0xDC
class RectTriggerVolume : public TriggerVolume {
public:
    RectTriggerVolume();
    RectTriggerVolume(rmt::Vector centre, rmt::Vector axisX, rmt::Vector axisY, rmt::Vector axisZ,
                      float extentX, float extentY, float extentZ);
    virtual bool Contains(rmt::Vector point, float radius);
    virtual bool IntersectsBox(rmt::Vector p0, rmt::Vector p1, rmt::Vector p2, rmt::Vector p3);
    virtual bool GetBoundingBox(rmt::Vector* low, rmt::Vector* high);
    virtual int GetType() { return 1; }

    void UpdateTransform();

    rmt::Vector m_centre;        // 0x20
    rmt::Vector m_axisX;         // 0x2C
    rmt::Vector m_axisY;         // 0x38
    rmt::Vector m_axisZ;         // 0x44
    rmt::Vector m_extents;       // 0x50 half sizes along the axes
    rmt::Matrix m_worldToLocal;  // 0x5C
    rmt::Matrix m_localToWorld;  // 0x9C
};

#endif
