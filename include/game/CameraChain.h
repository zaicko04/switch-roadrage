#ifndef GAME_CAMERACHAIN_H
#define GAME_CAMERACHAIN_H

// The CameraChain TU: .text 0x800BF0DC-0x800C0370 (__sinit 0x800C031C).
// A camera chain is a scripted camera move made of links, each following a CameraLocator or a
// CameraSpline for a time (loaded by CameraChainLoader, chunk 0x1011, into the "CameraChains"
// inventory section; picked and driven by SuperCam).

#include "game/CameraSpline.h"
#include "game/Locator.h"

// One link of a camera chain. Size 0x40 (allocated with new[] by CameraChainLoader).
class CameraChainLink {
public:
    CameraChainLink();
    ~CameraChainLink();
    void SetTargetType(int type);
    void UpdateTarget(float dt, rmt::Vector* target, int player);
    bool Update(float dt, rmt::Vector* position, rmt::Vector* target, int player);
    void ApplyCarOffset(rmt::Vector* v, int player);
    void ResetVelocity() {
        m_targetVel = rmt::Vector(0.0f, 0.0f, 0.0f);
        rmt::Vector* v = &m_targetVel;
        m_posVel = *v;
    }
    void Reset() {
        m_time = 0.0f;
        m_done = false;
        ResetVelocity();
        m_targetType = m_defaultTargetType;
    }

    CameraLocator* m_locator; // 0x0 (loader type 0)
    CameraSpline* m_spline;   // 0x4 (loader type 1)
    bool m_done;              // 0x8 arrived at the start; following the path
    float m_duration;         // 0xC
    float m_time;             // 0x10
    rmt::Vector m_posVel;     // 0x14 position spring velocity
    int m_targetType;         // 0x20 0: fixed, 2: passenger, 3: AI car, 4/5: player car
    int m_defaultTargetType;  // 0x24
    float m_springK;          // 0x28 target spring constant
    rmt::Vector m_targetVel;  // 0x2C target spring velocity
    bool m_carRelative;       // 0x38 positions are relative to the player car
    float m_transition;       // 0x3C time to move the camera to the start of the link
};

// vtable 0x802172B0, size 0x38
class CameraChain : public tEntity {
public:
    CameraChain();
    virtual ~CameraChain();
    void SetLinks(CameraChainLink* links, unsigned int count);
    bool Update(float dt, rmt::Vector* position, rmt::Vector* target, int player);
    void Reset();
    float GetTotalTime();
    void SetTargetType(int type, bool next);
    void Next() {
        if (m_current < m_count - 1) {
            m_current++;
        }
    }

    unsigned int m_flags;     // 0x10 event types
    unsigned int m_unk14;     // 0x14
    unsigned int m_carMask;   // 0x18
    unsigned int m_worldMask; // 0x1C
    unsigned int m_count;     // 0x20
    CameraChainLink* m_links; // 0x24
    unsigned int m_current;   // 0x28
    bool m_unk2C;             // 0x2C running
    int m_targetType;         // 0x30 target type override (0: none)
};

#endif
