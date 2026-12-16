#ifndef GAME_DIRECTIONALSPLINE_H
#define GAME_DIRECTIONALSPLINE_H

#include "game/tMoveableObject.h"

class Lane;
class DirectionalSpline;

// TODO(header): SplineCVLocator (game/Locator_2.cpp: ctor 0x800A67D0, SetSpline 0x800A6CF4).
// Its vtable and inline virtuals are emitted in the Lane TU (vtable 0x80213A64). size 0x18
#ifndef GAME_SPLINECVLOCATOR_TODO
#define GAME_SPLINECVLOCATOR_TODO
class SplineCVLocator;
extern "C" void fn_800A6CF4(SplineCVLocator* locator, DirectionalSpline* spline); // SetSpline
class SplineCVLocator {
public:
    SplineCVLocator(); // 0x800A67D0
    virtual ~SplineCVLocator() {}
    virtual unsigned int GetType() { return 0x8000; }

    void SetPosition(rmt::Vector pos) {
        m_position.x = pos.x;
        m_position.y = pos.y;
        m_position.z = pos.z;
    }
#ifdef PORT
    void SetSpline(DirectionalSpline* spline); // game/Locator_2.cpp
#else
    void SetSpline(DirectionalSpline* spline) { fn_800A6CF4(this, spline); }
#endif
    void SetIndex(unsigned int index) { m_index = index; }

    rmt::Vector m_position;      // 0x4
    unsigned int m_index;        // 0x10
    DirectionalSpline* m_spline; // 0x14
};
#endif
// end TODO(header)

// Per-child-lane data of a spline (lateral offset, traffic density and speed).
struct LaneChildInfo {
    float m_offset;  // 0x0
    float m_density; // 0x4
    float m_speed;   // 0x8
    float m_unkC;    // 0xC
};

// A lane path loaded from the "Splines" inventory section: an array of control vertices
// (SplineCVLocators) evaluated four at a time by the subclass's basis. Every spline is one lane
// plus m_numChildren child lanes; s_laneCount counts them all. vtable 0x8021390C. size 0x34
class DirectionalSpline : public tEntity {
public:
    DirectionalSpline();
    virtual ~DirectionalSpline();
    virtual bool GetPoint(float t, rmt::Vector* out) = 0; // 0xC
    virtual void Evaluate(float t, rmt::Vector* out, unsigned int i0, unsigned int i1,
                          unsigned int i2, unsigned int i3) = 0; // 0x10

    unsigned int GetCount() const { return m_count; }
    void Allocate(unsigned int count);
    void AddCV(const rmt::Vector& pos);
    void SetChildren(const LaneChildInfo* children, unsigned int count);
    void SetNumChildren(unsigned int count);
    void Free();
    void AddToGrid();

    SplineCVLocator* m_cvs;        // 0x10
    unsigned int m_capacity;       // 0x14
    unsigned int m_count;          // 0x18
    Lane* m_lane;                  // 0x1C
    float m_density;               // 0x20
    float m_speed;                 // 0x24
    bool m_closed;                 // 0x28
    unsigned int m_numChildren;    // 0x2C
    LaneChildInfo* m_children;     // 0x30

    static unsigned int s_laneCount; // lbl_802A9224
};

// vtable 0x8021399C
class UniformNonRationalBSpline : public DirectionalSpline {
public:
    virtual bool GetPoint(float t, rmt::Vector* out);
    virtual void Evaluate(float t, rmt::Vector* out, unsigned int i0, unsigned int i1,
                          unsigned int i2, unsigned int i3);
};

// vtable 0x80213950
class CatmullRomSpline : public DirectionalSpline {
public:
    virtual bool GetPoint(float t, rmt::Vector* out);
    virtual void Evaluate(float t, rmt::Vector* out, unsigned int i0, unsigned int i1,
                          unsigned int i2, unsigned int i3);
};

#endif
