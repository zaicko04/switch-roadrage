#ifndef PURE3D_TOPTICEFFECT_H
#define PURE3D_TOPTICEFFECT_H

// pure3d tOpticEffect: the base of the screen-space optical effects (tCorona, tLensFlare). It
// fades its intensity in while its world position is visible (in front of the near plane and its
// bounding sphere in the view) and out while not, then calls DisplayEffect.
// TU .text 0x8017BDB0-0x8017C3F0 (src/pure3d/tOpticEffect.cpp; also the weak tEffect dtor
// 0x8017BE50 and the tEffect vtable 0x8025602C), .data 0x80255F68-0x80256068 (vtable 0x80255FF0),
// .sdata2 0x802ABAA0-0x802ABAC0. size 0x40.
#include "pure3d/tEffect.h"
#include "radmath/radmath.hpp"

// vtable 0x80255FF0, size 0x40
class tOpticEffect : public tEffect {
public:
    tOpticEffect();                          // 0x8017BDB0
    virtual ~tOpticEffect();                 // 0x8017BEC4
    virtual void Display();                  // 0x8017BFC4
    virtual void SetFrame(float frame);      // 0x8017BF48 (frame 0 resets)
    virtual float GetFrame();                // 0x8017BF88
    virtual void Advance(float deltaTime);   // 0x8017BF90 (milliseconds)
    virtual void Reset();                    // 0x8017BFB4
    virtual void SetVisible(bool hidden);    // 0x8017C3E0 (stores m_hidden as given)
    virtual bool LastFrameReached();         // 0x8017C3E8
    // Draws the effect at the given view-space position. 0x38
    virtual void DisplayEffect(const rmt::Vector& position, float intensity) = 0;

    // fade time in seconds (0 = instant)
    void SetFadeTime(float time) { m_fadeRate = (time > 0.0f) ? 1.0f / time : 0.0f; }
    void SetMaxDistance(float distance) { m_maxDistanceSqr = distance * distance; }
    void SetFrameRate(float fps) { m_frameTime = 1000.0f / fps; }
    void SetPosition(float x, float y, float z) {
        m_position.x = x;
        m_position.y = y;
        m_position.z = z;
    }

    float m_intensity;      // 0x10 0..1, faded towards visibility
    float m_fadeRate;       // 0x14 per frame
    float m_maxDistanceSqr; // 0x18 (squared, view plane distance from the centre; 0 = no limit)
    float m_radius;         // 0x1C visibility sphere
    rmt::Vector m_position; // 0x20
    bool m_hidden;          // 0x2C
    float m_frame;          // 0x30
    float m_frameTime;      // 0x34 milliseconds per frame
    float m_elapsed;        // 0x38 frames advanced since the last Display
    bool m_zBuffer;         // 0x3C z-buffer test while drawing (pddi EnableZBuffer)
    bool m_zWrite;          // 0x3D z write while drawing
    bool m_fog;             // 0x3E fog while drawing (ANDed with the current fog state)
#ifdef PORT
    // 0x3F-0x40 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail3F[1];
#endif
};

#endif
