#ifndef RADCORE_RADSOUNDUTIL_H
#define RADCORE_RADSOUNDUTIL_H

// radsound utility objects: the juke box, fade, multiplier, knob, play list (+ item), channel
// switch and envelope. Portable code; the GameCube build registers their factories (with the
// HAL ones) in fn_801EC7F0 so scripts can create them by class name.
//
// TUs (.text / .data):
//   radSoundJukeBox       0x801EA8D0-0x801EB4F8 / 0x802668D0-0x80266A50
//   radSoundFade          0x801EB4F8-0x801EC104 / 0x80266A50-0x80266BD8
//   radSoundMultiplier    0x801EC104-0x801EC4C4 / 0x80266BD8-0x80266CF0
//   radSoundKnob          0x801EC4C4-0x801EC7F0 / 0x80266CF0-0x80266DE8
//   (factory registration) 0x801EC7F0-0x801EC8EC / 0x80266DE8-0x80266F78
//   radSoundPlayList      0x801EC8EC-0x801ED048 / 0x80266F78-0x80267128 (+ radSoundPlayListItem)
//   radSoundChannelSwitch 0x801ED048-0x801ED42C / 0x80267128-0x80267250
//   radSoundUtilEnvelope  0x801ED42C-0x801ED864 / 0x80267250-0x80267358
//
// game/ragePlayList.h / game/masterVolumeKnob.h are game classes of their own (not radsound ones).

#include "radcore/ref.hpp"         // ref<T>
#include "radcore/radobjectlist.h" // IRadObjectList, radObjectListCreate, ref<T>, radRefCount
#include "radcore/radtimer.h"      // IRadTimer, IRadTimerList, IRadTimerCallback
#include "radcore/radfile.h"       // IRadFile, fn_801DA96C (radFileOpen)
#include "radcore/radtypeinfo.h"   // IRadTypeInfoDistributor, radTypeInfoDistributorCreate
#include "radcore/radsoundhal.h"   // fn_801F799C (radSoundHalSystemGet)

// Fade states (IRadSoundFade::GetState, passed to the fade callbacks).
enum radSoundFadeState {
    radSoundFadeState_Max = 0,       // at the max value
    radSoundFadeState_Min = 1,       // at the min value
    radSoundFadeState_ToMax = 2,     // fading towards max
    radSoundFadeState_ToMin = 3      // fading towards min
};

typedef void (*radSoundFadeCallback)(void* userData, int state);

// Fades a float between min and max over the fade time and distributes it to the added objects.
class IRadSoundFade : public IRefCount {
public:
    virtual void SetRange(float min, float max) = 0;                       // 0x10
    virtual void GetRange(float* min, float* max) = 0;                     // 0x14
    virtual void SetFadeTime(unsigned int milliseconds) = 0;               // 0x18
    virtual unsigned int GetFadeTime() = 0;                                // 0x1C
    virtual void SetUpdateInterval(unsigned int milliseconds) = 0;         // 0x20
    virtual unsigned int GetUpdateInterval() = 0;                          // 0x24
    virtual void SetValue(float value) = 0;                                // 0x28
    virtual float GetValue() = 0;                                          // 0x2C
    virtual void AddObject(IRefCount* object, const char* method) = 0;     // 0x30
    virtual void RemoveObject(IRefCount* object, const char* method) = 0;  // 0x34
    virtual void Fade(bool toMax) = 0;                                     // 0x38
    virtual void RegisterCallback(radSoundFadeCallback callback, void* userData) = 0;   // 0x3C
    virtual void UnregisterCallback(radSoundFadeCallback callback, void* userData) = 0; // 0x40
    virtual radSoundFadeState GetState() = 0;                              // 0x44
};

class IRadSoundPlayListItem : public IRefCount {
public:
    virtual void SetFileName(const char* fileName) = 0; // 0x10
    virtual const char* GetFileName() = 0;              // 0x14
    virtual void SetTrim(float trim) = 0;               // 0x18
    virtual float GetTrim() = 0;                        // 0x1C
};

class IRadSoundPlayList : public IRefCount {
public:
    virtual void AddFile(const char* fileName, float trim) = 0;  // 0x10
    virtual void AddItem(IRadSoundPlayListItem* item) = 0;       // 0x14
    virtual void Shuffle() = 0;                                  // 0x18
    virtual IRadSoundPlayListItem* GetNext() = 0;                // 0x1C
};

// Streams the items of a play list one after the other, fading between them.
class IRadSoundJukeBox : public IRefCount {
public:
    virtual void SetCacheSize(unsigned int size) = 0;            // 0x10 (0: stream by file name)
    virtual unsigned int GetCacheSize() = 0;                     // 0x14
    virtual void SetBufferSize(unsigned int frames) = 0;         // 0x18 (the stream player's)
    virtual unsigned int GetBufferSize() = 0;                    // 0x1C
    virtual void SetTrim(float trim) = 0;                        // 0x20
    virtual float GetTrim() = 0;                                 // 0x24
    virtual void SetFadeTime(unsigned int milliseconds) = 0;     // 0x28
    virtual unsigned int GetFadeTime() = 0;                      // 0x2C
    virtual void SetPlayList(IRadSoundPlayList* playList) = 0;   // 0x30
    virtual IRadSoundPlayList* GetPlayList() = 0;                // 0x34
    virtual void Play() = 0;                                     // 0x38
    virtual void Stop() = 0;                                     // 0x3C
    virtual const char* GetFileName() = 0;                       // 0x40 (the stream player's)
};

// Distributes value a * value b.
class IRadSoundMultiplier : public IRefCount {
public:
    virtual void AddObject(IRefCount* object, const char* method) = 0;    // 0x10
    virtual void RemoveObject(IRefCount* object, const char* method) = 0; // 0x14
    virtual void SetValueA(float value) = 0;                              // 0x18
    virtual float GetValueA() = 0;                                        // 0x1C
    virtual void SetValueB(float value) = 0;                              // 0x20
    virtual float GetValueB() = 0;                                        // 0x24
    virtual float GetValue() = 0;                                         // 0x28
};

class IRadSoundKnob : public IRefCount {
public:
    virtual void AddObject(IRefCount* object, const char* method) = 0;    // 0x10
    virtual void RemoveObject(IRefCount* object, const char* method) = 0; // 0x14
    virtual void SetValue(float value) = 0;                               // 0x18
    virtual float GetValue() = 0;                                         // 0x1C
};

// Distributes value a while switched on, value b while off.
class IRadSoundChannelSwitch : public IRefCount {
public:
    virtual void SetValueA(float value) = 0;                              // 0x10
    virtual float GetValueA() = 0;                                        // 0x14
    virtual void SetValueB(float value) = 0;                              // 0x18
    virtual float GetValueB() = 0;                                        // 0x1C
    virtual void SetSwitch(bool on) = 0;                                  // 0x20
    virtual bool GetSwitch() = 0;                                         // 0x24
    virtual void AddObject(IRefCount* object, const char* method) = 0;    // 0x28
    virtual void RemoveObject(IRefCount* object, const char* method) = 0; // 0x2C
};

// Piecewise linear function of (x, y) points.
class IRadSoundUtilEnvelope : public IRefCount {
public:
    virtual void AddPoint(float x, float y) = 0; // 0x10
    virtual void RemovePoint(float x) = 0;       // 0x14
    virtual void Clear() = 0;                    // 0x18
    virtual float GetValue(float x) = 0;         // 0x1C
};

IRadSoundJukeBox* radSoundJukeBoxCreate(radMemoryAllocator allocator);             // 0x801EB448
IRadSoundFade* radSoundFadeCreate(radMemoryAllocator allocator);                   // 0x801EB4F8
IRadSoundMultiplier* radSoundMultiplierCreate(radMemoryAllocator allocator);       // 0x801EC104
IRadSoundKnob* radSoundKnobCreate(radMemoryAllocator allocator);                   // 0x801EC4C4
IRadSoundPlayList* radSoundPlayListCreate(radMemoryAllocator allocator);           // 0x801EC8EC
IRadSoundPlayListItem* radSoundPlayListItemCreate(radMemoryAllocator allocator);   // 0x801EC9B8
IRadSoundChannelSwitch* radSoundChannelSwitchCreate(radMemoryAllocator allocator); // 0x801ED048
IRadSoundUtilEnvelope* radSoundUtilEnvelopeCreate(radMemoryAllocator allocator);   // 0x801ED7BC

// Registers the radsound class factories (HAL objects and the utilities above) by class name.
// Kept on its fn_ name: game/GlobalSound.cpp calls it that way.
extern "C" void fn_801EC7F0();

#endif
