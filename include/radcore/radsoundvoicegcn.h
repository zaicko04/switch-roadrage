#ifndef RADCORE_RADSOUNDVOICEGCN_H
#define RADCORE_RADSOUNDVOICEGCN_H

// radsound GameCube HAL: the HAL system (AX / ARAM setup, aux effects, load queue, timers), the
// HAL voice (one AX voice per buffer channel, software positional), and the AXFX standard reverb
// aux effect. GameCube-only backend.
//
// TUs (.text / .data / small data):
//   HAL system   0x801F6EE4-0x801F7A7C / 0x80268E50-0x80268F98 (approx.) / .sdata2 0x802ABF98,
//                .sbss 0x802A9B70 (s_pInstance)
//   HAL voice    0x801F7A7C-0x801F97B4 (__sinit 0x801F9734, thunks 0x801F978C-0x801F97B4),
//                .ctors 0x801FC5C0, .data 0x80268F98-0x80269298 (approx.), .sdata 0x802A8B00-
//                0x802A8B28, .sdata2 0x802ABFA0-0x802ABFE0, .sbss 0x802A9B78-0x802A9B80,
//                .bss 0x802A01A8 (destructor chain entry)
//   std reverb   0x801F97B4-0x801F9D84 / 0x80269298-0x80269518 / .sdata2 0x802ABFE0-0x802AC004

#include "radcore/radsoundhal.h"          // HAL interfaces, fn_801F799C, radSoundVector
#include "radcore/radsoundhallistener.h"  // IRadSoundSoftwareListener
#include "radcore/radsoundheader.h"       // radSoundHeader
#include "radcore/radsoundmemoryregion.h" // fn_801EFD84 / fn_801EFD88 / fn_801EFE0C / fn_801EFEA0
#include "radcore/radsoundbuffergcn.h"    // radSoundBufferGcn, radSoundBufferAsyncRequestGcn
#include "radcore/radsoundeffectgcn.h"    // radSoundEffectGcn
#include "radcore/radlinkedclass.h"       // radLinkedClass<T>
#include "radcore/radmemory.h"            // IRadMemoryObject
#include "sdk/ax.h"                       // AXVPB, AXFX_REVERBSTD

// ---------------------------------------------------------------------------------------------
// HAL system

class radSoundHalSystem : public IRadSoundHalSystem, public radRefCount {
public:
    radSoundHalSystem();

    IMPLEMENT_REFCOUNTED(radSoundHalSystem)
    virtual void Initialize(unsigned int soundMemorySize, radMemoryAllocator allocator);
    virtual IRadSoundHalMemoryRegion* GetRootMemoryRegion();
    virtual radMemoryAllocator GetAllocator();
    virtual void SetAuxEffect(unsigned int aux, IRadSoundHalEffect* effect);
    virtual IRadSoundHalEffect* GetAuxEffect(unsigned int aux);
    virtual void SetAuxGain(unsigned int aux, float gain);
    virtual float GetAuxGain(unsigned int aux);
    virtual void SetOutputMode(radSoundOutputMode mode);
    virtual radSoundOutputMode GetOutputMode();
    virtual void Service();
    virtual void ServiceOncePerFrame();
    virtual IRadTimerList* GetRootTimerList();
    virtual void AddToLoadQueue(IRadSoundHalLoadQueueCallback* callback);
    virtual void RemoveFromLoadQueue(IRadSoundHalLoadQueueCallback* callback);
    virtual void GetStats(radSoundHalSystemStats* stats);

    virtual void ServiceLoadQueue(); // 0x58 (appended)
    virtual ~radSoundHalSystem();

    void SetOutputMode(radSoundOutputMode mode, bool setHardware);
    void UpdateAuxEffects();

    static radSoundHalSystem* s_pInstance; // .sbss 0x802A9B70

    unsigned int m_loadsInProgress;           // 0x10
    radMemoryAllocator m_allocator;           // 0x14
    float m_auxGain[2];                       // 0x18
    u32 m_aramBase;                           // 0x20 (ARAlloc result)
    radSoundOutputMode m_outputMode;          // 0x24
    ref<IRadTimerList> m_xTimerList;          // 0x28
    ref<IRadObjectList> m_xLoadQueue;         // 0x2C (IRadSoundHalLoadQueueCallback)
    ref<IRefCount> m_xUnk30;                  // 0x30 (never set here)
    ref<radSoundEffectGcn> m_xAuxEffects[2];  // 0x34
};

// ---------------------------------------------------------------------------------------------
// HAL voice

// The software positional data of one voice (filled in by the listener; layout of the
// listener's radSoundPositionalInfo).
class radSoundSoftwarePositionalInformation : public radObject {
public:
    radSoundSoftwarePositionalInformation() {
        m_position.x = 0.0f;
        m_position.y = 0.0f;
        m_position.z = 0.0f;
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
        m_top.x = 0.0f;
        m_top.y = 1.0f;
        m_top.z = 0.0f;
        m_front.x = 0.0f;
        m_front.y = 0.0f;
        m_front.z = 1.0f;
        m_coneInsideAngle = 360.0f;
        m_coneOutsideAngle = 360.0f;
        m_coneOutsideVolume = 1.0f;
        m_minDistance = 1.0f;
        m_maxDistance = 3.4028235e38f;
        m_volume = 1.0f;
        m_pan = 0.0f;
        m_frontBack = 0.0f;
        m_pitch = 1.0f;
    }
    virtual ~radSoundSoftwarePositionalInformation() {}

    radSoundVector m_position;  // 0x8
    radSoundVector m_velocity;  // 0x14
    radSoundVector m_top;       // 0x20
    radSoundVector m_front;     // 0x2C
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

// A source the software listener positions (registered with AddPositionalSource; the listener
// header calls it IRadSoundSoftwarePositional, without the IRefCount slots).
class IRadSoundSoftwarePositionalEntity : public IRefCount {
public:
    virtual radSoundSoftwarePositionalInformation* GetPositionalInfo() = 0; // 0x10 (0: skip)
    virtual void OnPositionalInfoChanged() = 0;                             // 0x14
};

class radSoundVoiceGcn : public IRadSoundHalVoice,
                         public IRadSoundSoftwarePositionalEntity,
                         public radLinkedClass<radSoundVoiceGcn>,
                         public radSoundObjectGcn {
public:
    radSoundVoiceGcn();

    virtual void AddRef() { radRefCount::AddRef(); }
    virtual void Release() { radRefCount::Release(); }
    virtual void SetPriority(unsigned int priority);
    virtual unsigned int GetPriority();
    virtual void SetBuffer(IRadSoundHalBuffer* buffer);
    virtual IRadSoundHalBuffer* GetBuffer();
    virtual void Play();
    virtual void Stop();
    virtual bool IsHardwarePlaying();
    virtual void SetPlaybackPosition(unsigned int frame);
    virtual unsigned int GetPlaybackPosition();
    virtual void SetVolume(float volume);
    virtual float GetVolume();
    virtual void SetTrim(float trim);
    virtual float GetTrim();
    virtual void SetMuted(bool muted);
    virtual bool GetMuted();
    virtual void SetPan(float pan);
    virtual float GetPan();
    virtual void SetPitch(float pitch);
    virtual float GetPitch();
    virtual void SetAuxMode(unsigned int aux, int mode);
    virtual int GetAuxMode(unsigned int aux);
    virtual void SetAuxGain(unsigned int aux, float gain);
    virtual float GetAuxGain(unsigned int aux);
    virtual void SetPositional(bool positional);
    virtual bool GetPositional();
    virtual void SetPosition(const radSoundVector& position);
    virtual void GetPosition(radSoundVector* position);
    virtual void SetVelocity(const radSoundVector& velocity);
    virtual void GetVelocity(radSoundVector* velocity);
    virtual void SetOrientation(const radSoundVector& front, const radSoundVector& top);
    virtual void GetOrientation(radSoundVector* front, radSoundVector* top);
    virtual void SetMinMaxDistance(float min, float max);
    virtual void GetMinMaxDistance(float* min, float* max);
    virtual void SetConeOutsideVolume(float volume);
    virtual float GetConeOutsideVolume();
    virtual void SetConeAngles(float inside, float outside);
    virtual void GetConeAngles(float* inside, float* outside);

    virtual ~radSoundVoiceGcn();
    virtual radSoundSoftwarePositionalInformation* GetPositionalInfo();
    virtual void OnPositionalInfoChanged();

    void StartVoices();
    void UpdatePitch();
    void UpdateMix();
    void UpdateAddresses();
    void AcquireVoices();
    void FreeVoices();

    // Gain of each aux bus's effect (the HAL system's aux gain times the effect gain).
    static void SetEffectAuxGain(unsigned int aux, float gain);
    static float s_effectAuxGain[2]; // .sdata 0x802A8B00

    unsigned int m_priority;                     // 0x1C
    float m_pan;                                 // 0x20
    float m_unk24;                               // 0x24
    float m_volume;                              // 0x28
    float m_trim;                                // 0x2C
    float m_pitch;                               // 0x30
    bool m_muted;                                // 0x34
    int m_auxMode[2];                            // 0x38
    float m_auxGain[2];                          // 0x40
    unsigned int m_playbackPosition;             // 0x48 (frames; while no AX voice)
    AXVPB* m_voices[2];                          // 0x4C (one per buffer channel)
    radSoundSoftwarePositionalInformation* m_pPositional; // 0x54 (0: not positional)
    ref<IRadSoundHalBuffer> m_xBuffer;           // 0x58
};

extern "C" {
void fn_801F7A8C(); // creates the silent ARAM buffer (HAL system Initialize)
void fn_801F7B54(); // releases it (HAL system destructor)
}

// ---------------------------------------------------------------------------------------------
// AXFX standard reverb aux effect

class IRadSoundEffectStdReverbGcn : public IRadSoundHalEffect {
public:
    virtual void SetPreDelay(float preDelay) = 0;     // 0x20
    virtual float GetPreDelay() = 0;                  // 0x24
    virtual void SetTime(float time) = 0;             // 0x28
    virtual float GetTime() = 0;                      // 0x2C
    virtual void SetColoration(float coloration) = 0; // 0x30
    virtual float GetColoration() = 0;                // 0x34
    virtual void SetDamping(float damping) = 0;       // 0x38
    virtual float GetDamping() = 0;                   // 0x3C
};
extern "C" IRadSoundEffectStdReverbGcn* fn_801F9C10(radMemoryAllocator allocator); // create

class radSoundEffectStdReverbGcn : public IRadSoundEffectStdReverbGcn, public radSoundEffectGcn {
public:
    radSoundEffectStdReverbGcn();

    virtual void AddRef() { radRefCount::AddRef(); }
    virtual void Release() { radRefCount::Release(); }
    virtual void SetGain(float gain);
    virtual float GetGain();
    virtual void SetEnabled(bool enabled);
    virtual bool GetEnabled();
    virtual void SetPreDelay(float preDelay);
    virtual float GetPreDelay();
    virtual void SetTime(float time);
    virtual float GetTime();
    virtual void SetColoration(float coloration);
    virtual float GetColoration();
    virtual void SetDamping(float damping);
    virtual float GetDamping();

    virtual void Attach();
    virtual void Detach();
    virtual void Update();
    virtual void GetCallback(radSoundAuxCallback* callback, void** context);

    unsigned int m_unk28;    // 0x28 (never touched)
    AXFX_REVERBSTD m_reverb; // 0x2C
};

#endif
