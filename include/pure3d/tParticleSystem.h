#ifndef PURE3D_TPARTICLESYSTEM_H
#define PURE3D_TPARTICLESYSTEM_H

// pure3d particle systems. A tParticleSystem is the loaded template (a list of emitters plus
// timing / render flags); tParticleSystemInstance is the playable tEffect created from it, with
// one tEmitterInstance per emitter.
//
// TU src/pure3d/tParticleSystem.cpp: .text 0x80184EF0-0x801861A0 (__sinit 0x80186164,
// .ctors 0x801FC56C), .data 0x80256FF0?-0x80257118 (RTTI records, vtables
// tParticleSystemInstance 0x80257068, tParticleSystem 0x80257104), .sdata2 0x802ABB48-0x802ABB58,
// .bss 0x8029BAB0 (0x24), .sbss 0x802A9978.
//
// tEffect has no 0x38 slot here; Update(rmt::Matrix*) is a new virtual (see tEffect.h).
#ifndef PURE3D_TEFFECT_PARTICLE
#define PURE3D_TEFFECT_PARTICLE
#endif
#include "pure3d/tEffect.h"
#include "radmath/radmath.hpp"

class tEmitter;
class tEmitterInstance;
class tEffectController;

// Object attached to a particle system that brackets its display (vf0C before the emitters are
// drawn, vf10 after). Class unknown.
class tParticleSystemDisplayHook : public tRefCounted {
public:
    virtual void BeginDisplay() = 0; // 0x0C
    virtual void EndDisplay() = 0;   // 0x10
};

// vtable 0x80257104, size 0x78
class tParticleSystem : public tEntity {
public:
    tParticleSystem();          // 0x80184EF0
    virtual ~tParticleSystem(); // 0x08 0x80184F7C
    // Creates an instance plus the tEffectController that plays it (named `name`, else after
    // this system). 0x0C
    virtual tEffectController* CreateController(const char* name); // 0x80185038
    // Copies the system (emitters cloned through tEmitter slot 0x10). 0x10
    virtual tParticleSystem* Clone(const char* name); // 0x801850EC

    bool GetZWrite() { return m_zWrite; }
    bool GetUnk71() { return m_unk71; }
    bool GetUnk70() { return m_unk70; }
    tParticleSystemDisplayHook* GetDisplayHook() { return m_displayHook; }

    int m_numEmitters;      // 0x10
    tEmitter** m_emitters;  // 0x14 (referenced)
    float m_frameTime;      // 0x18 milliseconds per frame (default 33.3)
    float m_numFrames;      // 0x1C
    float m_unk20;          // 0x20
    float m_startFrame;     // 0x24 instances pre-run to this frame on reset
    bool m_cycle;           // 0x28 loop the frame counter
    bool m_sortEmitters;    // 0x29 draw emitters back to front
    rmt::Matrix m_transform; // 0x2C
    tParticleSystemDisplayHook* m_displayHook; // 0x6C (referenced)
    bool m_unk70;           // 0x70 pddi render state E0 while drawing
    bool m_unk71;           // 0x71 pddi render state F0 while drawing
    bool m_zWrite;          // 0x72 (ANDed with the current z write)
    int m_unk74;            // 0x74 never set here
};

// vtable 0x80257068, size 0x80
class tParticleSystemInstance : public tEffect {
public:
    tParticleSystemInstance(tParticleSystem* system, const char* name); // 0x80185250
    virtual ~tParticleSystemInstance();                                 // 0x08 0x80185454
    virtual void Display();                                             // 0x0C 0x80185B88
    virtual void SetFrame(float frame);                                 // 0x20 0x8018575C
    virtual float GetFrame();                                           // 0x24 0x801857E0
    virtual void Advance(float deltaTime);                              // 0x28 0x801857E8 (milliseconds)
    virtual void Reset();                                               // 0x2C 0x801860E8
    virtual void SetVisible(bool visible);                              // 0x30 0x801860E0
    virtual bool LastFrameReached();                                    // 0x34 0x80186060
    virtual void Update(rmt::Matrix* parent);                           // 0x38 0x80185818
    virtual void SortEmitters();                                        // 0x3C 0x80185DB0 back to front

    void SetParameter(int index, float value); // 0x80185558 forwards to every emitter
    int GetNumParticles();                    // 0x801855E8 live particles of all emitters
    void fn_801856F4();                       // 0x801856F4 (empty)
    void ResetParticles();                    // 0x801856F8 empties every emitter's particle pool

    bool m_dirty;                 // 0x10 displayed since the last Update (Display updates first)
    bool m_visible;               // 0x11
    tParticleSystem* m_system;    // 0x14 (referenced)
    int m_numEmitters;            // 0x18
    tEmitterInstance** m_emitters; // 0x1C
    int* m_order;                 // 0x20 emitter draw order (SortEmitters)
    rmt::Matrix m_transform;      // 0x24
    float m_frameTime;            // 0x64
    float m_numFrames;            // 0x68
    float m_unk6C;                // 0x6C
    float m_startFrame;           // 0x70
    bool m_cycle;                 // 0x74
    bool m_sortEmitters;          // 0x75
    float m_deltaFrames;          // 0x78 frames advanced since the last Update
    float m_frame;                // 0x7C
};

#endif
