#ifndef PURE3D_TPARTICLEPLANECOLLISION_H
#define PURE3D_TPARTICLEPLANECOLLISION_H

// pure3d particle collisions (round 17, worker C).
// TU src/pure3d/tParticleCollision.cpp, .text 0x8018E1B0-0x8018FC1C (tParticleCollision ctor first; __sinit 0x8018FBE0,
// .ctors 0x801FC580), .data ~0x80257780-0x80257908, .sdata2 ~0x802ABBE8-.
//
// tEffect has no 0x38 slot in this TU (see tEffect.h); tParticleCollision adds its own.
#ifndef PURE3D_TEFFECT_PARTICLE
#define PURE3D_TEFFECT_PARTICLE
#endif
#include "pure3d/tEffect.h"
#include "pure3d/tParticleArray.h"
#include "pure3d/tEmitter.h" // tPlane, fn_801888D4
#include "radmath/radmath.hpp"

// vtable 0x80257890, size 0x98
class tParticleCollision : public tEffect {
public:
    tParticleCollision();                                   // 0x8018E1B0
    virtual ~tParticleCollision();                          // 0x08 0x8018E230
    virtual void Display();                                 // 0x0C 0x8018E400 (updates when dirty)
    virtual void SetFrame(float frame);                     // 0x20 0x8018FBC4
    virtual float GetFrame();                               // 0x24 0x8018FBC8 (0)
    virtual void Advance(float deltaTime);                  // 0x28 0x8018FBD0
    virtual void Reset();                                   // 0x2C 0x8018FBD4
    virtual void SetVisible(bool enabled);                  // 0x30 0x8018FBBC
    virtual bool LastFrameReached();                        // 0x34 0x8018FBD8 (true)
    virtual void Update(rmt::Matrix* parent);               // 0x38 0x8018E2B4 (NULL: world-view matrix)
    virtual void Collide(tParticleArray* particles, float dt); // 0x3C 0x8018E3FC (none)

    bool m_dirty;            // 0x10 displayed since the last Update
    bool m_enabled;          // 0x11 (true)
    int m_type;              // 0x14 collision mode (0 / 1; loaded with GetUWord)
    rmt::Matrix m_transform; // 0x18
    rmt::Matrix m_parent;    // 0x58 set by Update
};

// vtable 0x80257850, size 0x100. Collides particles with a rectangle (width x height) in the
// local xz plane, bounded by four edge planes.
class tParticlePlaneCollision : public tParticleCollision {
public:
    tParticlePlaneCollision();                              // 0x8018E454
    virtual ~tParticlePlaneCollision();                     // 0x8018E594
    virtual void Update(rmt::Matrix* parent);               // 0x8018EEA8
    virtual void Collide(tParticleArray* particles, float dt); // 0x8018FB7C

    void UpdateBounded(rmt::Matrix* parent);                // 0x8018E628 (rebuilds all planes)
    void CollideInfinite(tParticleArray* particles);        // 0x8018F1C8
    void CollideBounded(tParticleArray* particles);         // 0x8018F5A8

    bool m_infinite;         // 0x98 (true) no edge planes
    float m_width;           // 0x9C (0.5)
    float m_height;          // 0xA0 (0.5)
    float m_unkA4;           // 0xA4 (1.0) tangential factor
    float m_unkA8;           // 0xA8 (0.0) normal factor (bounce)
    tPlane m_edges[4];       // 0xAC
    tPlane m_plane;          // 0xEC (0, 1, 0, 0)
    int m_unkFC;             // 0xFC not set by the ctor
};

#endif
