#ifndef RADCORE_RADSOUNDSTREAMPLAYER_H
#define RADCORE_RADSOUNDSTREAMPLAYER_H

// radsound stream player: streams a sound file through one HAL voice. The voice's buffer is split
// into two halves; a 1 ms timer watches the voice's play position and refills (or clears, at the
// end of the data) the half the voice has just left, from the file, while the other half plays.
// Portable code.
//
// TU radsoundstreamplayer.cpp: .text 0x801F2C18-0x801F5248 (the ctor is the last function of
// provisional unit radRefCount_16), .sbss 0x802A9B48 (radLinkedClass head).

#include "radcore/radtimer.h" // IRadTimerList
#include "radcore/radfile.h"  // IRadFile, IRadFileCompletionCallback

#include "radcore/radsoundclip.h" // IRadSoundPlayer, HAL interfaces, radSoundHeader, radLinkedClass

// Stream player states (GetState, passed to the state callbacks).
enum radSoundStreamPlayerState {
    radSoundStreamPlayerState_NoSource = 0,   // no data source
    radSoundStreamPlayerState_Loading = 1,    // reading the header / filling the buffer
    radSoundStreamPlayerState_QueuedPlay = 2, // Play while loading
    radSoundStreamPlayerState_Playing = 3,
    radSoundStreamPlayerState_PlayingEnd = 4, // playing, the end of the data is in the buffer
    radSoundStreamPlayerState_Stopped = 5     // buffer filled, not playing
};

typedef void (*radSoundStreamPlayerCallback)(void* userData, int state);

class IRadSoundStreamPlayer : public IRadSoundPlayer {
public:
    virtual void SetMemoryRegion(IRadSoundHalMemoryRegion* region) = 0; // 0x98
    virtual IRadSoundHalMemoryRegion* GetMemoryRegion() = 0;            // 0x9C
    virtual void SetBufferSize(unsigned int frames) = 0;                // 0xA0
    virtual unsigned int GetBufferSize() = 0;                           // 0xA4
    virtual void SetLooping(bool looping) = 0;                          // 0xA8
    virtual bool GetLooping() = 0;                                      // 0xAC
    virtual void SetFile(const char* fileName) = 0;                     // 0xB0 (0: no data source)
    virtual const char* GetFileName() = 0;                              // 0xB4
    virtual void SetDataSource(IRadFile* file) = 0;                     // 0xB8
    virtual IRadFile* GetDataSource() = 0;                              // 0xBC
    virtual void RegisterEventCallback(radSoundStreamPlayerCallback callback,
                                       void* userData) = 0; // 0xC0
    virtual void UnregisterEventCallback(radSoundStreamPlayerCallback callback,
                                         void* userData) = 0; // 0xC4
    virtual radSoundStreamPlayerState GetState() = 0;         // 0xC8
    virtual void vfCC(void* callback, void* userData) = 0;    // 0xCC (stored, never called here)
};

extern "C" IRadSoundStreamPlayer* fn_801F51AC(radMemoryAllocator allocator); // radSoundStreamPlayerCreate

class radSoundStreamPlayer : public IRadSoundStreamPlayer,
                             public IRadSoundHalBufferLoadCallback,
                             public IRadSoundHalBufferClearCallback,
                             public IRadTimerCallback,
                             public IRadFileCompletionCallback,
                             public radLinkedClass<radSoundStreamPlayer>,
                             public radRefCount {
public:
    radSoundStreamPlayer(radMemoryAllocator allocator);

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
    virtual void SetMemoryRegion(IRadSoundHalMemoryRegion* region);
    virtual IRadSoundHalMemoryRegion* GetMemoryRegion();
    virtual void SetBufferSize(unsigned int frames);
    virtual unsigned int GetBufferSize();
    virtual void SetLooping(bool looping);
    virtual bool GetLooping();
    virtual void SetFile(const char* fileName);
    virtual const char* GetFileName();
    virtual void SetDataSource(IRadFile* file);
    virtual IRadFile* GetDataSource();
    virtual void RegisterEventCallback(radSoundStreamPlayerCallback callback, void* userData);
    virtual void UnregisterEventCallback(radSoundStreamPlayerCallback callback, void* userData);
    virtual radSoundStreamPlayerState GetState();
    virtual void vfCC(void* callback, void* userData);

    virtual void Service();       // 0x124 (refill both halves)
    virtual int fn_801F51A4();    // 0x128 (returns 0)
    virtual ~radSoundStreamPlayer();
    virtual void OnBufferLoadComplete();
    virtual void OnBufferClearComplete();
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData);
    virtual void OnFileOperationsComplete(void* userData);

    void StartVoice();
    void StopVoice();
    void SetState(radSoundStreamPlayerState state);
    void FillHalf(int half);
    void OnBufferOperationComplete();

    bool m_looping;                                // 0x28
    unsigned int m_bufferSize;                     // 0x2C (frames, default 0x31380)
    unsigned int m_bufferOperations;               // 0x30 (outstanding loads / clears)
    unsigned int m_sourceFrame;                    // 0x34 (next frame to read from the file)
    unsigned int m_endFrame;                       // 0x38 (buffer frame the data ends at, -1: none)
    unsigned int m_playbackPosition;               // 0x3C (voice position at the last update)
    bool m_servicing;                              // 0x40
    radSoundStreamPlayerState m_state;             // 0x44
    void* m_pCallbackCC;                           // 0x48
    void* m_pCallbackCCUserData;                   // 0x4C
    unsigned int m_fileOperations;                 // 0x50 (outstanding header reads)
    ref<IRadSoundHalMemoryRegion> m_xMemoryRegion; // 0x54
    ref<IRadFile> m_xFile;                         // 0x58
    ref<IRadSoundHalVoice> m_xVoice;               // 0x5C
    ref<IRadObjectList> m_xCallbacks;              // 0x60 (IRadWeakCallbackWrapper)
    ref<IRadTimer> m_xTimer;                       // 0x64
    ref<radSoundHeader> m_xHeader;                 // 0x68
};

#endif
