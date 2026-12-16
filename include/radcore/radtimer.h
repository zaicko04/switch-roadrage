#ifndef RADCORE_RADTIMER_H
#define RADCORE_RADTIMER_H

// radcore time / timers (GameCube): the radTime* clock functions, radTimerList (a fixed-size
// table of running timers, serviced with the elapsed milliseconds) and radTimer (pool-allocated
// from its list).
// TU radtimer.cpp: .text 0x801E3854-0x801E40D8, .data 0x80265870-0x802659D8,
// .sbss 0x802A9A70-0x802A9A98.

#include "radcore/radmemory.h" // radMemoryAllocator, radObject, IRefCount, IRadMemoryPool

class IRadTimer;

class IRadTimerCallback {
public:
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData) = 0; // 0x8
};

class IRadTimer : public IRefCount {
public:
    virtual void RegisterCallback(IRadTimerCallback* callback, void* userData) = 0; // 0x10
    virtual void UnregisterCallback() = 0;                                         // 0x14
    virtual unsigned int GetTimeout() = 0;                                         // 0x18
    virtual void SetTimeout(unsigned int timeout) = 0;                             // 0x1C
    virtual int GetType() = 0;                                                     // 0x20
    virtual void SetType(int type) = 0;                                            // 0x24
    virtual void Start() = 0;                                                      // 0x28
    virtual void Stop() = 0;                                                       // 0x2C
    virtual bool IsStopped() = 0;                                                  // 0x30
};

class IRadTimerList : public IRefCount {
public:
    virtual void CreateTimer(IRadTimer** timer, unsigned int timeout, IRadTimerCallback* callback,
                             void* userData, bool start, int type) = 0; // 0x10
    virtual void Service() = 0;                                         // 0x14
    virtual void Service(unsigned int milliseconds) = 0;                // 0x18
};

class radTimerList;

class radTimer : public IRadTimer {
public:
    virtual void AddRef();
    virtual void Release();
    virtual void RegisterCallback(IRadTimerCallback* callback, void* userData);
    virtual void UnregisterCallback();
    virtual unsigned int GetTimeout();
    virtual void SetTimeout(unsigned int timeout);
    virtual int GetType();
    virtual void SetType(int type);
    virtual void Start();
    virtual void Stop();
    virtual bool IsStopped();

    static void* operator new(unsigned long size, radTimerList* list);

    radTimer(radTimerList* list, unsigned int timeout, IRadTimerCallback* callback,
             void* userData, bool start, int type);
    virtual ~radTimer();

    unsigned int m_refCount;       // 0x4
    int m_type;                    // 0x8 (1: one-shot, stops when it fires)
    unsigned int m_timeout;        // 0xC
    bool m_running;                // 0x10
    unsigned int m_elapsed;        // 0x14
    IRadTimerCallback* m_callback; // 0x18
    void* m_userData;              // 0x1C
    radTimerList* m_pTimerList;    // 0x20
};

class radTimerList : public IRadTimerList, public radObject {
public:
    virtual void AddRef();
    virtual void Release();
    virtual void CreateTimer(IRadTimer** timer, unsigned int timeout, IRadTimerCallback* callback,
                             void* userData, bool start, int type);
    virtual void Service();
    virtual void Service(unsigned int milliseconds);

    radTimerList(unsigned int numTimers, radMemoryAllocator allocator);
    virtual ~radTimerList();

    unsigned int m_refCount;     // 0xC
    bool m_serviced;             // 0x10 (m_lastTime is valid)
    unsigned int m_lastTime;     // 0x14
    IRadMemoryPool* m_pTimerPool; // 0x18
    unsigned int m_numTimers;    // 0x1C
    radTimer** m_pTimers;        // 0x20 running timers (0 = free entry)
};

// Kept on their fn_ names: done units call them that way.
extern "C" {
void fn_801E3854();                  // radTimeInitialize
void fn_801E388C();                  // radTimeTerminate
unsigned int fn_801E389C();          // radTimeGetMilliseconds
unsigned int fn_801E3910();          // radTimeGetSeconds
void fn_801E397C(IRadTimerList** list, unsigned int numTimers,
                 radMemoryAllocator allocator); // radTimeCreateList
}

#endif
