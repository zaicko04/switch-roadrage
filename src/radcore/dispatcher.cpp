// UNIT-NOTE: radcore dispatcher TU (radDispatcher): .text 0x801D0420-0x801D0844,
// .data 0x80262BF8-0x80262CA0 (vtables 0x80262BF8 / 0x80262C30). No .sdata / .bss / .ctors.

#include "radcore/raddispatch.h"
#include "radcore/radmemory.h"
#include "sdk/os.h"

// @data 0x80205F64 __vt__9IRefCount
// @data 0x80262C30 __vt__14IRadDispatcher

// 0x801D0420
void fn_801D0420(IRadDispatcher** out, unsigned int maxCallbacks, radMemoryAllocator allocator) {
    *out = new (allocator) radDispatcher(maxCallbacks, allocator);
}

// 0x801D0478
radDispatcher::radDispatcher(unsigned int maxCallbacks, radMemoryAllocator allocator)
    : m_refCount(1), m_maxEvents(maxCallbacks), m_addIndex(0), m_removeIndex(0), m_numEvents(0) {
    m_events = (Event*)fn_801D1564(allocator, m_maxEvents * sizeof(Event));
}

// 0x801D0518
radDispatcher::~radDispatcher() {
    fn_801D148C(m_events);
}

// 0x801D0598
void radDispatcher::AddRef() {
    m_refCount++;
}

// 0x801D05A8
void radDispatcher::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801D05F8
void radDispatcher::QueueCallback(IRadDispatchCallback* callback, void* userData) {
    callback->AddRef();
    int level = OSDisableInterrupts();
    m_events[m_addIndex].m_callback = callback;
    m_events[m_addIndex].m_userData = userData;
    m_addIndex++;
    if (m_addIndex == m_maxEvents) {
        m_addIndex = 0;
    }
    m_numEvents++;
    OSRestoreInterrupts(level);
}

// 0x801D0698
void radDispatcher::QueueCallbackFromInterrupt(IRadDispatchCallback* callback, void* userData) {
    callback->AddRef();
    m_events[m_addIndex].m_callback = callback;
    m_events[m_addIndex].m_userData = userData;
    m_addIndex++;
    if (m_addIndex == m_maxEvents) {
        m_addIndex = 0;
    }
    m_numEvents++;
}

// 0x801D0730
unsigned int radDispatcher::Service() {
    unsigned int count = m_numEvents;
    bool enabled = OSDisableInterrupts();
    while (m_numEvents != 0 && count != 0) {
        Event event = m_events[m_removeIndex];
        m_removeIndex++;
        if (m_removeIndex == m_maxEvents) {
            m_removeIndex = 0;
        }
        m_numEvents--;
        count--;
        OSRestoreInterrupts(enabled);
        event.m_callback->OnDispatchCallack(event.m_userData);
        event.m_callback->Release();
        fn_800D18D0();
        enabled = OSDisableInterrupts();
    }
    OSRestoreInterrupts(enabled);
    return m_numEvents;
}

// @rename 0x801D083C @4@__dt__13radDispatcherFv
