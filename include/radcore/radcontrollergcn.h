#ifndef RADCORE_RADCONTROLLERGCN_H
#define RADCORE_RADCONTROLLERGCN_H

// radcore GameCube controller backend (radcontrollergcn.hpp): the controller system polls the PAD
// library on a timer, timestamps each PADStatus into a per-controller ControllerBuffer and replays the
// buffered samples into the input points (buttons, stick axes, analog triggers) at the virtual time.

#include "radcore/radcontroller.h"

#include "radcore/ref.hpp"
#include "radcore/radobjectbtree.h"
#include "radcore/radobjectlist.h"
#include "radcore/radweakcallbackwrapper.h"
#include "radcore/radweakinterfacewrapper.h"
#include "sdk/pad.h"

#include "radcore/radstring.h" // IRadString, fn_801E29A8 (radStringCreate)
#include "radcore/radtimer.h"  // IRadTimer, IRadTimerList, fn_801E3854 & co.

// A ring buffer of fixed-size entries (the timestamped PAD samples).
class IRadControllerBuffer : public IRefCount {
public:
    virtual void Initialize(unsigned int numEntries, unsigned int entrySize) = 0; // 0x10
    virtual void SetNumEntries(unsigned int numEntries) = 0;                      // 0x14
    virtual void AddEntry(const void* entry) = 0;                                 // 0x18
    virtual bool PeekEntry(void* entry, unsigned int size) = 0;                   // 0x1C
    virtual bool GetEntry(void* entry) = 0;                                       // 0x20
    virtual void Flush() = 0;                                                     // 0x24
};

class ControllerBuffer : public IRadControllerBuffer, public radObject {
public:
    ControllerBuffer(radMemoryAllocator allocator);
    virtual ~ControllerBuffer();

    virtual void AddRef();
    virtual void Release();
    virtual void Initialize(unsigned int numEntries, unsigned int entrySize);
    virtual void SetNumEntries(unsigned int numEntries);
    virtual void AddEntry(const void* entry);
    virtual bool PeekEntry(void* entry, unsigned int size);
    virtual bool GetEntry(void* entry);
    virtual void Flush();

    int m_refCount;                 // 0xC
    unsigned char* m_pData;         // 0x10
    unsigned int m_numEntries;      // 0x14
    unsigned int m_entrySize;       // 0x18
    unsigned int m_readIndex;       // 0x1C
    unsigned int m_writeIndex;      // 0x20
    unsigned char** m_pEntries;     // 0x24
    radMemoryAllocator m_allocator; // 0x28
};

void radControllerBufferCreate(IRadControllerBuffer** buffer, radMemoryAllocator allocator); // 0x801D56E0

// One timestamped PAD sample in a ControllerBuffer (the buffer is created with 0xC-byte entries).
struct ControllerBufferEntry {
    unsigned int m_time; // 0x0
    PADStatus m_status;  // 0x4
};

class IRadControllerInputPointGcn : public IRadControllerInputPoint {
public:
    virtual void Reset(unsigned int time) = 0;                        // 0x34
    virtual void Update(unsigned int time, PADStatus* status) = 0;    // 0x38
};

class radControllerInputPointGcn : public IRadControllerInputPointGcn, public radRefCount {
public:
    radControllerInputPointGcn(const char* type, const char* name, unsigned int mask);
    virtual ~radControllerInputPointGcn();

    virtual void AddRef();
    virtual void Release();
    virtual const char* GetName();
    virtual const char* GetType();
    virtual void SetTolerance(float tolerance);
    virtual float GetTolerance();
    virtual void RegisterControllerInputPointCallback(IRadControllerInputPointCallback* callback,
                                                      void* userData);
    virtual void UnRegisterControllerInputPointCallback(IRadControllerInputPointCallback* callback);
    virtual float GetCurrentValue(unsigned int* time);
    virtual void SetRange(float min, float max);
    virtual void GetRange(float* min, float* max);
    virtual void Reset(unsigned int time);
    virtual void Update(unsigned int time, PADStatus* status);

    float m_value;                       // 0x10 (0..1)
    float m_min;                         // 0x14
    float m_max;                         // 0x18
    float m_tolerance;                   // 0x1C
    unsigned int m_timeInState;          // 0x20
    unsigned int m_stateTime;            // 0x24
    const char* m_type;                  // 0x28
    const char* m_name;                  // 0x2C
    unsigned int m_mask;                 // 0x30 (button mask, or stick / trigger index)
    ref<IRadObjectList> m_xCallbacks;    // 0x34
};

class radControllerOutputPointGcn : public IRadControllerOutputPoint, public radRefCount {
public:
    radControllerOutputPointGcn(const char* name);
    virtual ~radControllerOutputPointGcn();

    virtual void AddRef();
    virtual void Release();
    virtual const char* GetName();
    virtual const char* GetType();
    virtual float GetGain();
    virtual void SetGain(float gain);

    const char* m_name; // 0x10
    float m_gain;       // 0x14
};

class IRadControllerGcn : public IRadController {
public:
    virtual void Poll(unsigned int time) = 0;                                         // 0x48
    virtual void Reset(unsigned int time) = 0;                                        // 0x4C
    virtual void ProcessBufferedInput(unsigned int virtualTime) = 0;                  // 0x50
    virtual void SetBufferTime(unsigned int bufferTime, unsigned int pollRate) = 0;   // 0x54
    virtual void SetChannel(int channel) = 0;                                         // 0x58
};

class radControllerGcn : public IRadControllerGcn, public radRefCount {
public:
    radControllerGcn(radMemoryAllocator allocator, int channel, unsigned int time,
                     unsigned int bufferTime, unsigned int pollRate);
    virtual ~radControllerGcn();

    virtual void AddRef();
    virtual void Release();
    virtual bool IsConnected();
    virtual const char* GetType();
    virtual const char* GetClassification();
    virtual unsigned int GetNumberOfInputPointsOfType(const char* type);
    virtual unsigned int GetNumberOfOutputPointsOfType(const char* type);
    virtual IRadControllerInputPoint* GetInputPointByTypeAndIndex(const char* type, unsigned int index);
    virtual IRadControllerOutputPoint* GetOutputPointByTypeAndIndex(const char* type, unsigned int index);
    virtual IRadControllerInputPoint* GetInputPointByName(const char* name);
    virtual IRadControllerOutputPoint* GetOutputPointByName(const char* name);
    virtual const char* GetLocation();
    virtual unsigned int GetNumberOfInputPoints();
    virtual IRadControllerInputPoint* GetInputPointByIndex(unsigned int index);
    virtual unsigned int GetNumberOfOutputPoints();
    virtual IRadControllerOutputPoint* GetOutputPointByIndex(unsigned int index);
    virtual void Poll(unsigned int time);
    virtual void Reset(unsigned int time);
    virtual void ProcessBufferedInput(unsigned int virtualTime);
    virtual void SetBufferTime(unsigned int bufferTime, unsigned int pollRate);
    virtual void SetChannel(int channel);

    int m_channel;                              // 0x10 (-1 = disconnected)
    ref<IRadObjectList> m_xInputPoints;         // 0x14
    ref<IRadObjectList> m_xOutputPoints;        // 0x18
    ref<IRadString> m_xLocation;                // 0x1C
    ref<IRadControllerBuffer> m_xBuffer;        // 0x20
};

class radControllerSystemGcn : public IRadControllerSystem,
                               public IRadTimerCallback,
                               public radRefCount {
public:
    radControllerSystemGcn(IRadControllerConnectionChangeCallback* callback,
                           radMemoryAllocator allocator);
    virtual ~radControllerSystemGcn();

    virtual void AddRef();
    virtual void Release();
    virtual unsigned int GetNumberOfControllers();
    virtual IRadController* GetControllerAtIndex(unsigned int index);
    virtual IRadController* GetControllerByLocation(const char* location);
    virtual void SetBufferTime(unsigned int bufferTime);
    virtual void SetVirtualTime(unsigned int realTime, unsigned int virtualTime);
    virtual void ProcessBufferedInput(unsigned int virtualTime);
    virtual void SetPollRate(unsigned int pollRate);
    virtual void RegisterConnectionChangeCallback(IRadControllerConnectionChangeCallback* callback);
    virtual void UnRegisterConnectionChangeCallback(IRadControllerConnectionChangeCallback* callback);
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData);

    bool GetConnectedControllers(unsigned int* connected);
    inline void UpdateConnections();

    bool m_buffered;                                      // 0x14
    unsigned int m_virtualTimeOffset;                     // 0x18
    unsigned int m_bufferTime;                            // 0x1C
    unsigned int m_connected;                             // 0x20 (PAD channel bits)
    IRadControllerConnectionChangeCallback* m_pCallback;  // 0x24
    ref<IRadObjectList> m_xCallbacks;                     // 0x28
    ref<IRadObjectList> m_xControllers;                   // 0x2C
    ref<IRadTimer> m_xTimer;                              // 0x30
    ref<IRadTimerList> m_xTimerList;                      // 0x34
};

#endif
