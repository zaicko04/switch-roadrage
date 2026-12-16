#ifndef RADCORE_RADSOUNDHAL_H
#define RADCORE_RADSOUNDHAL_H

// radsound HAL (hardware abstraction layer) interfaces: memory regions, buffers, voices, aux
// effects and the HAL system singleton. The portable radsound objects (clip, clip player, stream
// player, utilities) are written against these; the GameCube implementations are
// radSoundMemoryRegion (radsoundmemoryregion.h), radSoundBufferGcn (radsoundbuffergcn.h),
// radSoundVoiceGcn / radSoundHalSystem / radSoundEffectStdReverbGcn (radsoundvoicegcn.h) and
// radSoundEffectGcn (radsoundeffectgcn.h). The listener is in radsoundhallistener.h.

#include "radcore/radmemory.h" // IRefCount, radMemoryAllocator, IRadMemoryObject
#include "radcore/radtimer.h"  // IRadTimerList
#include "radcore/radfile.h"   // IRadFile

class radSoundHeader; // radsoundheader.h: the audio format of a buffer (the sound file header)

// radsound vector (x, y, z).
#ifndef RADSOUND_VECTOR_DECLARED
#define RADSOUND_VECTOR_DECLARED
struct radSoundVector {
    radSoundVector() {}
    radSoundVector(float x, float y, float z); // 0x801EF3A4 (radsoundhallistener.cpp)
#ifdef RADSOUND_VECTOR_GAME_COPY
    // TODO(header): the game TUs' copies load z, y, x and store x, y, z (a user copy
    // constructor); radsoundhallistener.cpp's CalculatePositionalInfo needs the implicit one.
    // game/GlobalSound.h defines RADSOUND_VECTOR_GAME_COPY. The real source form is unknown.
    radSoundVector(const radSoundVector& v) {
        float fz = v.z;
        float fy = v.y;
        float fx = v.x;
        x = fx;
        y = fy;
        z = fz;
    }
#endif
    float GetLength() const;                   // inline in radsoundhallistener.cpp

    bool operator==(const radSoundVector& v) const {
        bool xyz = false;
        bool xy = false;
        if (x == v.x && y == v.y) {
            xy = true;
        }
        if (xy && z == v.z) {
            xyz = true;
        }
        return xyz;
    }
    radSoundVector operator-(const radSoundVector& v) const {
        return radSoundVector(x - v.x, y - v.y, z - v.z);
    }
    float Dot(const radSoundVector& v) const { return x * v.x + y * v.y + z * v.z; }

    float x, y, z;
};
#endif

// A region of sound memory (ARAM on the GameCube) managed by a memory heap; regions form a tree
// under the root region.
class IRadSoundHalMemoryRegion : public IRefCount {
public:
    // A child region of the given size (0 and a warning when the heap is full).
    virtual IRadSoundHalMemoryRegion* CreateChildRegion(unsigned int size) = 0;           // 0x10
    virtual void CreateMemoryObject(IRadMemoryObject** object, unsigned int size) = 0;   // 0x14
    virtual IRadSoundHalMemoryRegion* GetParent() = 0;                                   // 0x18
    virtual IRadSoundHalMemoryRegion* GetFirstChild() = 0;                               // 0x1C
    virtual IRadSoundHalMemoryRegion* GetNextChild(IRadSoundHalMemoryRegion* child) = 0; // 0x20
    virtual unsigned int GetSize() = 0;                                                  // 0x24
    // Sums the heap status of this region (and of every descendant when recursive is true).
    virtual void GetStats(unsigned int* freeBytes, unsigned int* numObjects,
                          unsigned int* largestFree, bool recursive) = 0; // 0x28
};

class IRadSoundHalBufferLoadCallback : public IRefCount {
public:
    virtual void OnBufferLoadComplete() = 0; // 0x10
};

class IRadSoundHalBufferClearCallback : public IRefCount {
public:
    virtual void OnBufferClearComplete() = 0; // 0x10
};

// Sound data in sound memory: one block per channel, filled asynchronously from a file (or
// cleared to silence). priority != 0 queues the transfer ahead of the low priority ones.
class IRadSoundHalBuffer : public IRefCount {
public:
    virtual void Initialize(radSoundHeader* format, unsigned int numberOfFrames,
                            IRadMemoryObject* memory, bool looping) = 0;                // 0x10
    virtual bool IsLooping() = 0;                                                       // 0x14
    virtual unsigned int GetNumberOfFrames() = 0;                                       // 0x18
    virtual radSoundHeader* GetFormat() = 0;                                            // 0x1C
    virtual void LoadAsync(IRadFile* file, unsigned int bufferStartFrame,
                           unsigned int numberOfFrames, unsigned int fileStartFrame,
                           int priority, IRadSoundHalBufferLoadCallback* callback) = 0; // 0x20
    virtual void ClearAsync(unsigned int bufferStartFrame, unsigned int numberOfFrames,
                            int priority, IRadSoundHalBufferClearCallback* callback) = 0; // 0x24
};

// Plays a buffer (one hardware voice per buffer channel), optionally software positional.
class IRadSoundHalVoice : public IRefCount {
public:
    virtual void SetPriority(unsigned int priority) = 0;           // 0x10
    virtual unsigned int GetPriority() = 0;                        // 0x14
    virtual void SetBuffer(IRadSoundHalBuffer* buffer) = 0;        // 0x18
    virtual IRadSoundHalBuffer* GetBuffer() = 0;                   // 0x1C
    virtual void Play() = 0;                                       // 0x20
    virtual void Stop() = 0;                                       // 0x24
    virtual bool IsHardwarePlaying() = 0;                          // 0x28
    virtual void SetPlaybackPosition(unsigned int frame) = 0;      // 0x2C
    virtual unsigned int GetPlaybackPosition() = 0;                // 0x30
    virtual void SetVolume(float volume) = 0;                      // 0x34
    virtual float GetVolume() = 0;                                 // 0x38
    virtual void SetTrim(float trim) = 0;                          // 0x3C
    virtual float GetTrim() = 0;                                   // 0x40
    virtual void SetMuted(bool muted) = 0;                         // 0x44
    virtual bool GetMuted() = 0;                                   // 0x48
    virtual void SetPan(float pan) = 0;                            // 0x4C
    virtual float GetPan() = 0;                                    // 0x50
    virtual void SetPitch(float pitch) = 0;                        // 0x54
    virtual float GetPitch() = 0;                                  // 0x58
    virtual void SetAuxMode(unsigned int aux, int mode) = 0;       // 0x5C
    virtual int GetAuxMode(unsigned int aux) = 0;                  // 0x60
    virtual void SetAuxGain(unsigned int aux, float gain) = 0;     // 0x64
    virtual float GetAuxGain(unsigned int aux) = 0;                // 0x68
    virtual void SetPositional(bool positional) = 0;               // 0x6C
    virtual bool GetPositional() = 0;                              // 0x70
    virtual void SetPosition(const radSoundVector& position) = 0;  // 0x74
    virtual void GetPosition(radSoundVector* position) = 0;        // 0x78
    virtual void SetVelocity(const radSoundVector& velocity) = 0;  // 0x7C
    virtual void GetVelocity(radSoundVector* velocity) = 0;        // 0x80
    virtual void SetOrientation(const radSoundVector& front,
                                const radSoundVector& top) = 0;    // 0x84
    virtual void GetOrientation(radSoundVector* front, radSoundVector* top) = 0; // 0x88
    virtual void SetMinMaxDistance(float min, float max) = 0;      // 0x8C
    virtual void GetMinMaxDistance(float* min, float* max) = 0;    // 0x90
    virtual void SetConeOutsideVolume(float volume) = 0;           // 0x94
    virtual float GetConeOutsideVolume() = 0;                      // 0x98
    virtual void SetConeAngles(float inside, float outside) = 0;   // 0x9C
    virtual void GetConeAngles(float* inside, float* outside) = 0; // 0xA0
};

// Aux send modes (IRadSoundHalVoice::SetAuxMode).
enum {
    radSoundAuxMode_Off = 0,
    radSoundAuxMode_PreVolume = 1,  // sends the pan / trim / mute gain
    radSoundAuxMode_PostVolume = 2, // 2 and 3 also apply the voice volume
    radSoundAuxMode_PostVolume3 = 3
};

// An aux bus effect (the GameCube has two aux buses, A and B).
class IRadSoundHalEffect : public IRefCount {
public:
    virtual void SetGain(float gain) = 0;      // 0x10
    virtual float GetGain() = 0;               // 0x14
    virtual void SetEnabled(bool enabled) = 0; // 0x18
    virtual bool GetEnabled() = 0;             // 0x1C
};

// Objects that need sound memory register with the HAL system's load queue; it calls them back
// one at a time.
class IRadSoundHalLoadQueueCallback : public IRefCount {
public:
    virtual void OnLoadQueueComplete() = 0; // 0x10
};

struct radSoundHalSystemStats {
    unsigned int m_numBuffers;                 // 0x0
    unsigned int m_numVoices;                  // 0x4
    unsigned int m_numVoicesPlaying;           // 0x8
    unsigned int m_numPositionalVoices;        // 0xC
    unsigned int m_numPositionalVoicesPlaying; // 0x10
    unsigned int m_bufferMemory;               // 0x14
    unsigned int m_unk18;                      // 0x18
    unsigned int m_memoryFree;                 // 0x1C
};

enum radSoundOutputMode {
    radSoundOutputMode_Mono = 0,
    radSoundOutputMode_Stereo = 1
};

class IRadSoundHalSystem : public IRefCount {
public:
    virtual void Initialize(unsigned int soundMemorySize, radMemoryAllocator allocator) = 0; // 0x10
    virtual IRadSoundHalMemoryRegion* GetRootMemoryRegion() = 0;                   // 0x14
    virtual radMemoryAllocator GetAllocator() = 0;                                 // 0x18
    virtual void SetAuxEffect(unsigned int aux, IRadSoundHalEffect* effect) = 0;   // 0x1C
    virtual IRadSoundHalEffect* GetAuxEffect(unsigned int aux) = 0;                // 0x20
    virtual void SetAuxGain(unsigned int aux, float gain) = 0;                     // 0x24
    virtual float GetAuxGain(unsigned int aux) = 0;                                // 0x28
    virtual void SetOutputMode(radSoundOutputMode mode) = 0;                       // 0x2C
    virtual radSoundOutputMode GetOutputMode() = 0;                                // 0x30
    virtual void Service() = 0;                                                    // 0x34
    virtual void ServiceOncePerFrame() = 0;                                        // 0x38
    virtual IRadTimerList* GetRootTimerList() = 0;                                 // 0x3C
    virtual void AddToLoadQueue(IRadSoundHalLoadQueueCallback* callback) = 0;      // 0x40
    virtual void RemoveFromLoadQueue(IRadSoundHalLoadQueueCallback* callback) = 0; // 0x44
    virtual void GetStats(radSoundHalSystemStats* stats) = 0;                      // 0x48
};

// Size alignment of a HAL buffer per channel (the clip and the stream player round their buffer
// sizes up to it times the channel count).
extern unsigned int lbl_802A8978; // .sdata

// Kept on their fn_ names (the game and radsound units call them so).
extern "C" {
IRadSoundHalSystem* fn_801F799C();                                  // radSoundHalSystemGet
void fn_801F79A4(radMemoryAllocator allocator);                     // radSoundHalSystemInitialize
void fn_801F79D8();                                                 // radSoundHalSystemTerminate
IRadSoundHalBuffer* fn_801F5890(radMemoryAllocator allocator);      // radSoundHalBufferCreate
IRadSoundHalVoice* fn_801F9694(radMemoryAllocator allocator);       // radSoundHalVoiceCreate
}

#endif
