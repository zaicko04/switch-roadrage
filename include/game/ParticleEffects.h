#ifndef GAME_PARTICLEEFFECTS_H
#define GAME_PARTICLEEFFECTS_H

// The ParticleEffects TU: .text 0x80062244-0x80062D34, .data 0x8020DCE0-0x8020DD98.
// ParticleEffects (splashes spawned when the car hits world objects) and GridParticle (particle
// systems placed in the world grid by cGridLoader and drawn by cGridRenderable).
#include "game/CellObject.h"

// TODO(header): IRenderable (vtable { dtor, Display })
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

#include "pure3d/tEntity.h"

// TODO(header): world object
class tParticleSystemInstance;
struct tWorldObjectInfo {
    bool HasSystem() { return m_system != 0; }
    unsigned char m_pad0[0x10];
    tParticleSystemInstance* m_system; // 0x10 splash effect
    void* m_trigger;                   // 0x14 passed to the dynamic event trigger maker
    unsigned long long m_uid;          // 0x18
};
struct tWorldObject {
    unsigned char m_pad0[0x10];
    tWorldObjectInfo* m_info; // 0x10
};
// end TODO(header)

// A particle system placed in the world grid; registered with the grid manager through its
// CellObject (flags 0x1000000). vtable 0x8020DD1C, size 0x38
class GridParticle : public tEntity {
public:
    GridParticle();
    virtual ~GridParticle();
    void SetSystem(tParticleSystemInstance* system);
    void Display();

    CellObject* m_cellObject;           // 0x10
    bool m_inGrid;                      // 0x14
    unsigned char m_pad15[0x20 - 0x15];
    tParticleSystemInstance* m_system;  // 0x20
    tRefCounted* m_unk24;               // 0x24
    rmt::Vector m_pos;                  // 0x28
    unsigned char m_pad34[0x4];
};

// vtable 0x8020DD74, size 0x2D0
class ParticleEffects : public IRenderable {
public:
    // size 0x1C
    struct Splash {
        Splash();
        tParticleSystemInstance* m_system; // 0x0
        bool m_active;                     // 0x4
        unsigned int m_time;               // 0x8
        rmt::Vector m_pos;                 // 0xC
        float m_emission;                  // 0x18
    };

    ParticleEffects();
    virtual ~ParticleEffects();
    void Update(unsigned int elapsed);
    virtual void Display();
    void Spawn(tWorldObject* object, const rmt::Vector& pos);
    void OnHit(tWorldObject* object, const rmt::Vector& pos);
    void Load();
    void Unload();

    Splash m_splashes[15];             // 0x4
    GridParticle m_gridParticles[5];   // 0x1A8
    int m_unk2C0;                      // 0x2C0
    unsigned long long m_sprayUID;     // 0x2C8 "spray"
};

#endif
