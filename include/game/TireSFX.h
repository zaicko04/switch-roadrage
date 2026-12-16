#ifndef GAME_TIRESFX_H
#define GAME_TIRESFX_H

// The TireSFX TU: .text 0x8005ECE0-0x80061D60 (SkidMark, TireSFX, __sinit, and the weak
// tSafeEntityCaster<tParticleSystem>/<tShader>::Cast at 0x80061CF8/0x80061D2C).
#include "game/SkidMark.h"

// TODO(header): rmt::Matrix (radmath)
#include "radmath/radmath.hpp"
class tEffectController;
class tParticleSystemInstance;
// end TODO(header)

// Tyre particle effects (smoke, water spray, dirt and grass sprays) per wheel.
// vtable 0x8020DA00, size 0xE4
class TireSFX : public IRenderable {
public:
    // size 0x48
    struct Effect {
        rmt::Matrix m_transform;              // 0x0
        tEffectController* m_system;          // 0x40 controller of a new instance of the shared system
        tParticleSystemInstance* m_instance;  // 0x44
    };

    TireSFX();
    virtual ~TireSFX();
    void Load();
    void Unload();
    void Update(unsigned int elapsed);
    void UpdateSmoke(const rmt::Matrix& transform, unsigned int index, float amount);
    void UpdateWater(const rmt::Matrix& transform, unsigned int index, float amount);
    void UpdateGrass(const rmt::Matrix& transform, unsigned int index, float amount);
    void UpdateDirt(const rmt::Matrix& transform, unsigned int index, float amount);
    void Update(const rmt::Matrix& transform, unsigned int wheel, int surface, float amount);
    virtual void Display();

    Effect* m_smoke;             // 0x4 "simpsonscar_smokeShape"
    Effect* m_water;             // 0x8 "watersprayShape"
    Effect* m_dirt;              // 0xC "Dirtspray_smoke1Shape"
    Effect* m_grass;             // 0x10 "Grass_smoke1Shape"
    rmt::Vector m_lastPos[16];   // 0x14 last water-spray position per wheel
    int m_numSmoke;              // 0xD4
    int m_numWater;              // 0xD8
    int m_numDirt;               // 0xDC
    int m_numGrass;              // 0xE0
    unsigned char m_padE4[0x8];  // 0xE4 (unused)
};

#endif
