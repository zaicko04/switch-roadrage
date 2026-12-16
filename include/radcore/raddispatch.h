#ifndef RADCORE_RADDISPATCH_H
#define RADCORE_RADDISPATCH_H

// radcore dispatcher: a ring buffer of (callback, user data) events queued (also from interrupts)
// and delivered by Service(). TU .text 0x801D0420-0x801D0844.

#include "radcore/radobject.hpp" // radMemoryAllocator, radObject, IRefCount

class IRadDispatchCallback : public IRefCount {
public:
    virtual void OnDispatchCallack(void* userData) = 0; // 0x10
};

class IRadDispatcher : public IRefCount {
public:
    virtual unsigned int Service() = 0;                                                  // 0x10
    virtual void QueueCallback(IRadDispatchCallback* callback, void* userData) = 0;      // 0x14
    virtual void QueueCallbackFromInterrupt(IRadDispatchCallback* callback, void* userData) = 0; // 0x18
};

class radDispatcher : public IRadDispatcher, public radObject {
public:
    struct Event {
        IRadDispatchCallback* m_callback; // 0x0
        void* m_userData;                 // 0x4
    };

    radDispatcher(unsigned int maxCallbacks, radMemoryAllocator allocator);
    virtual ~radDispatcher();
    virtual void AddRef();
    virtual void Release();
    virtual unsigned int Service();
    virtual void QueueCallback(IRadDispatchCallback* callback, void* userData);
    virtual void QueueCallbackFromInterrupt(IRadDispatchCallback* callback, void* userData);

    unsigned int m_refCount;   // 0xC
    Event* m_events;           // 0x10
    unsigned int m_maxEvents;  // 0x14
    unsigned int m_addIndex;   // 0x18
    unsigned int m_removeIndex; // 0x1C
    unsigned int m_numEvents;  // 0x20
};

void fn_801D0420(IRadDispatcher** out, unsigned int maxCallbacks,
                 radMemoryAllocator allocator); // radDispatchInitialize?

#endif
