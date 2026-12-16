#ifndef PURE3D_TPARTICLEFORCE_H
#define PURE3D_TPARTICLEFORCE_H

// pure3d particle forces: effects that push the live particles of a particle pool.
// TU src/pure3d/tParticleForce.cpp: .text 0x801863E0-0x80188520 (__sinit 0x801884E4,
// .ctors 0x801FC574), .data 0x80257118-0x80257478 (falloff tables, vtables tParticlePlaneForce
// 0x80257368, tParticlePointForce 0x802573B0, tParticleForce 0x802573F8), .sdata 0x802A6BC0-,
// .sdata2 0x802ABB68-, .bss 0x8029BB00 (0x24), .sbss 0x802A9988.
//
// tEffect has no 0x38 slot in this TU (see tEffect.h); tParticleForce adds its own.
#ifndef PURE3D_TEFFECT_PARTICLE
#define PURE3D_TEFFECT_PARTICLE
#endif
#include "pure3d/tEffect.h"
#include "pure3d/tGenerator.h"
#include "pure3d/tParticleArray.h"
#include "pure3d/tEmitter.h" // tPlane, fn_801888D4
#include "radmath/radmath.hpp"

// vtable 0x802573F8, size 0xA8
class tParticleForce : public tEffect {
public:
    tParticleForce();                                     // 0x801863E0
    virtual ~tParticleForce();                            // 0x08 0x80186474
    virtual void Display();                               // 0x0C 0x801866F4 (updates when dirty)
    virtual void SetFrame(float frame);                   // 0x20 0x80186504
    virtual float GetFrame();                             // 0x24 0x8018650C
    virtual void Advance(float deltaTime);                // 0x28 0x8018654C (milliseconds)
    virtual void Reset();                                 // 0x2C 0x80186514
    virtual void SetVisible(bool enabled);                // 0x30 0x801884DC
    virtual bool LastFrameReached();                      // 0x34 0x80186748
    virtual void SetParameter(int index, float value);    // 0x38 0x801864F8 (none)
    virtual float GetParameter(int index);                // 0x3C 0x801864FC (0)
    virtual void Update(rmt::Matrix* parent);             // 0x40 0x80186564 (NULL: world-view matrix)
    virtual void Apply(tParticleArray* particles, float deltaTime); // 0x44 0x801866F0 (none)

    bool m_dirty;            // 0x10 displayed since the last Update
    float m_frame;           // 0x14
    float m_unk18;           // 0x18
    float m_frameTime;       // 0x1C milliseconds per frame (default 33.3)
    float m_numFrames;       // 0x20
    bool m_cycle;            // 0x24
    bool m_enabled;          // 0x25
    rmt::Matrix m_transform; // 0x28
    rmt::Matrix m_parent;    // 0x68 set by Update
};

// vtable 0x802573B0, size 0xD0. Pulls (or pushes) particles towards a point, scaled by a falloff
// table over the distance.
class tParticlePointForce : public tParticleForce {
public:
    tParticlePointForce();                                // 0x80186774
    virtual ~tParticlePointForce();                       // 0x80186858
    virtual void SetParameter(int index, float value);    // 0x80186908 0 magnitude, 1 radius (>= 0)
    virtual float GetParameter(int index);                // 0x8018693C
    virtual void Update(rmt::Matrix* parent);             // 0x80186A98
    virtual void Apply(tParticleArray* particles, float deltaTime); // 0x80186C54

    // 0 constant, 1 linear, 2 quadratic, 3 cubic, 4 quartic (static tables of 1 / 32 / 16 entries)
    void SetFalloff(int type);                            // 0x801869FC

    float m_magnitude;             // 0xA8
    float m_radius;                // 0xAC
    int m_falloff;                 // 0xB0
    float* m_falloffTable;         // 0xB4
    int m_falloffTableSize;        // 0xB8
    float m_currentRadius;         // 0xBC m_radius * radius curve
    float m_currentMagnitude;      // 0xC0 m_magnitude * magnitude curve
    tGeneratorCurve* m_radiusCurve;    // 0xC4
    tGeneratorCurve* m_magnitudeCurve; // 0xC8
    int m_unkCC;                       // 0xCC not set by the ctor
};


// vtable 0x80257368, size 0x138. Pushes particles along the plane normal, within m_currentRadius
// of the plane (negative radius: everywhere); bounded forces only act inside four edge planes.
class tParticlePlaneForce : public tParticlePointForce {
public:
    tParticlePlaneForce();                                // 0x80187050
    virtual ~tParticlePlaneForce();                       // 0x8018717C
    virtual void Update(rmt::Matrix* parent);             // 0x801879FC
    virtual void Apply(tParticleArray* particles, float deltaTime); // 0x8018849C

    void UpdateInfinite(rmt::Matrix* parent);                      // (inline) m_plane only
    void UpdateBounded(rmt::Matrix* parent);                       // 0x80187248 m_plane + edges
    void ApplyInfinite(tParticleArray* particles, float deltaTime); // 0x80187C34
    void ApplyBounded(tParticleArray* particles, float deltaTime);  // 0x8018810C

    bool m_unkD0;                       // 0xD0 (true) infinite plane: no edges (good name: m_infinite)
    float m_width;                      // 0xD4 (0.5) half extent, set from m_widthCurve
    float m_height;                     // 0xD8 (0.5) half extent, set from m_heightCurve
    tPlane m_edges[4];                  // 0xDC inward-facing edge planes
    tPlane m_plane;                     // 0x11C ((0, 1, 0), 0)
    tGeneratorCurve* m_widthCurve;      // 0x12C
    tGeneratorCurve* m_heightCurve;     // 0x130
    int m_unk134;                       // 0x134 not set by the ctor
};

#endif
