#ifndef RADCORE_RADSOUNDEFFECTGCN_H
#define RADCORE_RADSOUNDEFFECTGCN_H

// radsound GameCube backend: radSoundEffectGcn, the abstract base of the GameCube aux-bus effects
// (radSoundEffectStdReverbGcn). TU radSoundEffectGcn.cpp: .text 0x801F6E24-0x801F6EE4 (tail of
// the provisional radSoundBufferAsyncClearerGcn unit), .data 0x80268CC8-0x80268DAC (vtable
// 0x80268D54).
#include "radcore/radsoundobjectgcn.h"
#include "radcore/radsoundhal.h" // IRadSoundHalEffect

typedef void (*radSoundAuxCallback)(void* data, void* context);

// Base of the GameCube aux effects (constructor inline). The HAL system attaches an effect to an
// aux bus (Attach registers its AX aux callback) and calls Update when its gain or parameters
// changed.
class radSoundEffectGcn : public IRadSoundHalEffect, public radSoundObjectGcn {
public:
    radSoundEffectGcn()
        : m_auxIndex((unsigned int)-1), m_gain(1.0f), m_auxGain(0.0f), m_enabled(true),
          m_dirty(-1) {}
    virtual void AddRef() = 0;  // 0x8 (resolves IRefCount vs radRefCount)
    virtual void Release() = 0; // 0xC
    virtual ~radSoundEffectGcn();

    virtual void Attach() = 0;                                                   // 0x30
    virtual void Update() = 0;                                                   // 0x34
    virtual void Detach() = 0;                                                   // 0x38
    virtual void GetCallback(radSoundAuxCallback* callback, void** context) = 0; // 0x3C

    // In the HAL system TU.
    void RegisterAuxCallback();   // 0x801F772C
    void UnregisterAuxCallback(); // 0x801F77A8

    void SetAuxGain(float gain) {
        if (m_auxGain != gain) {
            m_auxGain = gain;
            m_dirty |= 1;
        }
    }
    void SetParameter(float* parameter, float value, float min, float max) {
        if (value < min) {
            value = min;
        } else if (value > max) {
            value = max;
        }
        if (*parameter != value) {
            *parameter = value;
            m_dirty |= 2;
        }
    }

    // Aux-bus callback registered (AXRegisterAuxACallback / AuxB) while no effect is attached.
    static void NullAuxCallback(void* data, void* context);

    unsigned int m_auxIndex; // 0x10 (-1: not attached)
    float m_gain;            // 0x14
    float m_auxGain;         // 0x18 (the HAL system's gain of the aux bus)
    bool m_enabled;          // 0x1C
    int m_dirty;             // 0x20 (1: gain changed, 2: parameters changed)
};

#endif
