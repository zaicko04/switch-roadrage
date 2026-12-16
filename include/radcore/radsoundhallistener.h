#ifndef RADCORE_RADSOUNDHALLISTENER_H
#define RADCORE_RADSOUNDHALLISTENER_H

// radsound HAL listener (GameCube software 3D): the listener's position / velocity / orientation
// and the distance, doppler and rolloff factors, plus the software positional calculation
// (volume, pan, front/back and doppler pitch of one positional source). Singleton.
//
// TU radsoundhallistener.cpp: .text 0x801EE7C0-0x801EF478 (inside provisional
// radSoundHalListener, which starts with the event sequencer's two MI thunks),
// .data 0x802675D0-0x802677B0, .sdata2 0x802ABF30-0x802ABF70, .sbss 0x802A9B30.

#include "radcore/radsoundutil.h"            // ref<T>, IRadObjectList, radObjectListCreate
#include "radcore/radweakinterfacewrapper.h" // IRadWeakInterfaceWrapper
#include "radcore/radsoundhal.h"             // radSoundVector

// Positional data of one software-positional source, filled in by the listener.
struct radSoundPositionalInfo {
    unsigned char m_pad0[0x8];
    radSoundVector m_position;  // 0x8
    radSoundVector m_velocity;  // 0x14
    unsigned char m_pad20[0xC];
    radSoundVector m_direction; // 0x2C (cone direction)
    float m_coneInsideAngle;    // 0x38 (degrees)
    float m_coneOutsideAngle;   // 0x3C (degrees)
    float m_coneOutsideVolume;  // 0x40
    float m_minDistance;        // 0x44
    float m_maxDistance;        // 0x48
    float m_volume;             // 0x4C out
    float m_pan;                // 0x50 out
    float m_frontBack;          // 0x54 out
    float m_pitch;              // 0x58 out (doppler)
};

// A software-positional source registered with the listener (held through a weak interface
// wrapper, not ref counted).
class IRadSoundSoftwarePositional {
public:
    virtual void vf08() = 0;
    virtual void vf0C() = 0;
    virtual radSoundPositionalInfo* GetPositionalInfo() = 0; // 0x10 (0: nothing to update)
    virtual void OnPositionalInfoChanged() = 0;              // 0x14
};

class IRadSoundHalListener : public IRefCount {
public:
    virtual void UpdatePositionalSources() = 0;                         // 0x10
    virtual void SetPosition(const radSoundVector& position) = 0;       // 0x14
    virtual void GetPosition(radSoundVector* position) = 0;             // 0x18
    virtual void SetVelocity(const radSoundVector& velocity) = 0;       // 0x1C
    virtual void GetVelocity(radSoundVector* velocity) = 0;             // 0x20
    virtual void SetOrientation(const radSoundVector* front,
                                const radSoundVector* top) = 0;         // 0x24 (0: keep)
    virtual void GetOrientation(radSoundVector* front, radSoundVector* top) = 0; // 0x28
    virtual void SetDistanceFactor(float factor) = 0;                   // 0x2C
    virtual float GetDistanceFactor() = 0;                              // 0x30
    virtual void SetDopplerFactor(float factor) = 0;                    // 0x34
    virtual float GetDopplerFactor() = 0;                               // 0x38
    virtual void SetRolloffFactor(float factor) = 0;                    // 0x3C
    virtual float GetRolloffFactor() = 0;                               // 0x40
};

class IRadSoundSoftwareListener : public IRadSoundHalListener {
public:
    virtual void AddPositionalSource(IRadSoundSoftwarePositional* source) = 0;    // 0x44
    virtual void RemovePositionalSource(IRadSoundSoftwarePositional* source) = 0; // 0x48
    virtual void CalculatePositionalInfo(radSoundPositionalInfo* info) = 0;       // 0x4C
};

class radSoundHalListener : public IRadSoundSoftwareListener, public radRefCount {
public:
    radSoundHalListener(radMemoryAllocator allocator);

    virtual void AddRef();
    virtual void Release();
    virtual void UpdatePositionalSources();
    virtual void SetPosition(const radSoundVector& position);
    virtual void GetPosition(radSoundVector* position);
    virtual void SetVelocity(const radSoundVector& velocity);
    virtual void GetVelocity(radSoundVector* velocity);
    virtual void SetOrientation(const radSoundVector* front, const radSoundVector* top);
    virtual void GetOrientation(radSoundVector* front, radSoundVector* top);
    virtual void SetDistanceFactor(float factor);
    virtual float GetDistanceFactor();
    virtual void SetDopplerFactor(float factor);
    virtual float GetDopplerFactor();
    virtual void SetRolloffFactor(float factor);
    virtual float GetRolloffFactor();
    virtual void AddPositionalSource(IRadSoundSoftwarePositional* source);
    virtual void RemovePositionalSource(IRadSoundSoftwarePositional* source);
    virtual void CalculatePositionalInfo(radSoundPositionalInfo* info);
    virtual ~radSoundHalListener();

    static radSoundHalListener* s_pInstance; // .sbss 0x802A9B30

    ref<IRadObjectList> m_xSources; // 0x10 IRadWeakInterfaceWrapper per source
    radSoundVector m_position;      // 0x14
    radSoundVector m_velocity;      // 0x20
    radSoundVector m_front;         // 0x2C
    radSoundVector m_top;           // 0x38
    float m_distanceFactor;         // 0x44
    float m_dopplerFactor;          // 0x48
    float m_rolloffFactor;          // 0x4C
};

// Kept on their fn_ names: game code and the not yet decompiled HAL system call them so.
extern "C" {
void fn_801EE7C0(radMemoryAllocator allocator);  // radSoundHalListenerInitialize
void fn_801EE8EC();                              // radSoundHalListenerTerminate
IRadSoundSoftwareListener* fn_801EE978();        // radSoundHalListenerGetSoftware
IRadSoundHalListener* fn_801EE980();             // radSoundHalListenerGet
}

#endif
