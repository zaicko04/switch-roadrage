#ifndef RADCORE_RADSOUNDCLIP_H
#define RADCORE_RADSOUNDCLIP_H

// radsound clip and clip player. A clip loads a whole sound file into a HAL buffer
// (header first, then the sample data into a memory object from its memory region). A clip player
// plays a loaded clip on a HAL voice; it forwards most of the voice settings to the voice. Portable
// code.
//
// TUs (.text / .data):
//   radsoundclip.cpp       0x801F0640-0x801F17A4 / 0x802679B8-0x80267CE0
//   radsoundclipplayer.cpp 0x801F17A4-0x801F2C18 / 0x80267CE0-0x80268100

#include "radcore/radsoundutil.h"          // ref<T>, radRefCount, IRadObjectList, IRadTimer*, IRadFile
#include "radcore/radstring.h"             // IRadString, fn_801E29A8 (radStringCreate)
#include "radcore/radweakcallbackwrapper.h" // IRadWeakCallbackWrapper, radWeakCallbackWrapperCreate
#include "radcore/radmemory.h"             // fn_801D1638 (round up)
#include "radcore/radsoundheader.h"       // radSoundHeader, fn_801EFBB0 / fn_801EFA8C / fn_801EF780
#include "radcore/radsoundhal.h"          // HAL buffer / voice / system, radSoundVector
#include "radcore/radlinkedclass.h"       // radLinkedClass<T>
#include "radcore/raddebug.h"           // fn_801D038C (debug print)

typedef void (*radSoundClipCallback)(void* userData, int state);

enum radSoundClipState {
    radSoundClipState_NoData = 0,  // nothing loaded (or the load failed)
    radSoundClipState_Loading = 1, // Load until the buffer load completes
    radSoundClipState_Ready = 2    // loaded
};

class IRadSoundClip : public IRefCount {
public:
    virtual void SetMemoryRegion(IRadSoundHalMemoryRegion* region) = 0; // 0x10
    virtual IRadSoundHalMemoryRegion* GetMemoryRegion() = 0;            // 0x14
    virtual void Load(const char* fileName) = 0;                        // 0x18
    virtual const char* GetFileName() = 0;                              // 0x1C
    virtual void SetLooping(bool looping) = 0;                          // 0x20
    virtual bool GetLooping() = 0;                                      // 0x24
    virtual void SetTrim(float trim) = 0;                               // 0x28
    virtual float GetTrim() = 0;                                        // 0x2C
    virtual radSoundClipState GetState() = 0;                           // 0x30
    virtual void RegisterStateChangeCallback(radSoundClipCallback callback,
                                             void* userData) = 0; // 0x34
    virtual void UnregisterStateChangeCallback(radSoundClipCallback callback,
                                               void* userData) = 0; // 0x38
};

extern "C" IRadSoundClip* fn_801F1718(radMemoryAllocator allocator); // radSoundClipCreate

class radSoundClip : public IRadSoundClip,
                     public IRadFileCompletionCallback,
                     public IRadSoundHalLoadQueueCallback,
                     public IRadSoundHalBufferLoadCallback,
                     public radLinkedClass<radSoundClip>,
                     public radRefCount {
public:
    radSoundClip();

    virtual void AddRef();
    virtual void Release();
    virtual void SetMemoryRegion(IRadSoundHalMemoryRegion* region);
    virtual IRadSoundHalMemoryRegion* GetMemoryRegion();
    virtual void Load(const char* fileName);
    virtual const char* GetFileName();
    virtual void SetLooping(bool looping);
    virtual bool GetLooping();
    virtual void SetTrim(float trim);
    virtual float GetTrim();
    virtual radSoundClipState GetState();
    virtual void RegisterStateChangeCallback(radSoundClipCallback callback, void* userData);
    virtual void UnregisterStateChangeCallback(radSoundClipCallback callback, void* userData);

    virtual IRadSoundHalBuffer* GetBuffer(); // 0x84 (the clip player calls it)
    virtual ~radSoundClip();
    virtual void OnLoadQueueComplete();
    virtual void OnFileOperationsComplete(void* userData);
    virtual void OnBufferLoadComplete();

    void SetState(radSoundClipState state);

    bool m_looping;                             // 0x24
    float m_trim;                               // 0x28
    radSoundClipState m_state;                  // 0x2C
    ref<IRadSoundHalMemoryRegion> m_xMemoryRegion; // 0x30
    ref<IRadFile> m_xFile;                      // 0x34
    ref<IRadString> m_xFileName;                // 0x38
    ref<IRadObjectList> m_xCallbacks;           // 0x3C (IRadWeakCallbackWrapper)
    ref<IRadSoundHalBuffer> m_xBuffer;          // 0x40
    ref<radSoundHeader> m_xHeader;              // 0x44
};

// Clip player states (GetState, passed to the state callbacks).
enum radSoundClipPlayerState {
    radSoundClipPlayerState_NoClip = 0,
    radSoundClipPlayerState_ClipLoading = 1,
    radSoundClipPlayerState_QueuedPlay = 2, // Play while the clip is still loading
    radSoundClipPlayerState_Playing = 3,
    radSoundClipPlayerState_Stopped = 4
};

typedef void (*radSoundClipPlayerCallback)(void* userData, int state);

// A player (clip player or stream player): most settings are forwarded to its HAL voice.
class IRadSoundPlayer : public IRefCount {
public:
    // hold: keep a reference on the player while it plays (released by Stop or Play(false)).
    virtual void Play(bool hold) = 0;                                     // 0x10
    virtual void Stop() = 0;                                              // 0x14
    virtual bool IsPlaying() = 0;                                         // 0x18
    virtual void SetPriority(unsigned int priority) = 0;                  // 0x1C
    virtual unsigned int GetPriority() = 0;                               // 0x20
    virtual void SetMuted(bool muted) = 0;                                // 0x24
    virtual bool GetMuted() = 0;                                          // 0x28
    virtual void SetVolume(float volume) = 0;                             // 0x2C
    virtual float GetVolume() = 0;                                        // 0x30
    virtual void SetTrim(float trim) = 0;                                 // 0x34
    virtual float GetTrim() = 0;                                          // 0x38
    virtual void SetPitch(float pitch) = 0;                               // 0x3C
    virtual float GetPitch() = 0;                                         // 0x40
    virtual void SetPan(float pan) = 0;                                   // 0x44
    virtual float GetPan() = 0;                                           // 0x48
    virtual void SetAuxMode(unsigned int aux, int mode) = 0;              // 0x4C
    virtual int GetAuxMode(unsigned int aux) = 0;                         // 0x50
    virtual void SetAuxGain(unsigned int aux, float gain) = 0;            // 0x54
    virtual float GetAuxGain(unsigned int aux) = 0;                       // 0x58
    virtual void SetPositional(bool positional) = 0;                      // 0x5C
    virtual bool GetPositional() = 0;                                     // 0x60
    virtual void SetPosition(const radSoundVector& position) = 0;         // 0x64
    virtual void GetPosition(radSoundVector* position) = 0;               // 0x68
    virtual void SetVelocity(const radSoundVector& velocity) = 0;         // 0x6C
    virtual void GetVelocity(radSoundVector* velocity) = 0;               // 0x70
    virtual void SetOrientation(const radSoundVector& front,
                                const radSoundVector& top) = 0;           // 0x74
    virtual void GetOrientation(radSoundVector* front, radSoundVector* top) = 0; // 0x78
    virtual void SetMinMaxDistance(float min, float max) = 0;             // 0x7C
    virtual void GetMinMaxDistance(float* min, float* max) = 0;           // 0x80
    virtual void SetConeOutsideVolume(float volume) = 0;                  // 0x84
    virtual float GetConeOutsideVolume() = 0;                             // 0x88
    virtual void SetConeAngles(float inside, float outside) = 0;          // 0x8C
    virtual void GetConeAngles(float* inside, float* outside) = 0;        // 0x90
    virtual unsigned int GetPlaybackTime() = 0; // 0x94 (ms; the clip player returns 0)
};

class IRadSoundClipPlayer : public IRadSoundPlayer {
public:
    virtual void SetClip(IRadSoundClip* clip) = 0;       // 0x98
    virtual IRadSoundClip* GetClip() = 0;                // 0x9C
    virtual radSoundClipPlayerState GetState() = 0;      // 0xA0
    virtual void RegisterStateChangeCallback(radSoundClipPlayerCallback callback,
                                             void* userData) = 0; // 0xA4
    virtual void UnregisterStateChangeCallback(radSoundClipPlayerCallback callback,
                                               void* userData) = 0; // 0xA8
};

extern "C" IRadSoundClipPlayer* fn_801F2BC4(radMemoryAllocator allocator); // radSoundClipPlayerCreate

class radSoundClipPlayer : public IRadSoundClipPlayer, public IRadTimerCallback, public radRefCount {
public:
    radSoundClipPlayer(radMemoryAllocator allocator);

    virtual void AddRef();
    virtual void Release();
    virtual void Play(bool hold);
    virtual void Stop();
    virtual bool IsPlaying();
    virtual void SetPriority(unsigned int priority);
    virtual unsigned int GetPriority();
    virtual void SetMuted(bool muted);
    virtual bool GetMuted();
    virtual void SetVolume(float volume);
    virtual float GetVolume();
    virtual void SetTrim(float trim);
    virtual float GetTrim();
    virtual void SetPitch(float pitch);
    virtual float GetPitch();
    virtual void SetPan(float pan);
    virtual float GetPan();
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
    virtual unsigned int GetPlaybackTime();
    virtual void SetClip(IRadSoundClip* clip);
    virtual IRadSoundClip* GetClip();
    virtual radSoundClipPlayerState GetState();
    virtual void RegisterStateChangeCallback(radSoundClipPlayerCallback callback, void* userData);
    virtual void UnregisterStateChangeCallback(radSoundClipPlayerCallback callback, void* userData);

    virtual ~radSoundClipPlayer();
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData);

    void SetState(radSoundClipPlayerState state);
    void StartVoice();
    void StopVoice();
    void OnClipReady();
    static void ClipCallback(void* userData, int state);

    radSoundClipPlayerState m_state; // 0x14
    bool m_holding;                  // 0x18 (Play(true) took a reference)
    float m_trim;                    // 0x1C
    ref<radSoundClip> m_xClip;       // 0x20
    ref<IRadSoundHalVoice> m_xVoice; // 0x24
    ref<IRadObjectList> m_xCallbacks; // 0x28 (IRadWeakCallbackWrapper)
    ref<IRadTimer> m_xTimer;         // 0x2C
};

#endif
