// UNIT-NOTE: radcore/radsoundbufferasyncrequestgcn.cpp: .text 0x801F6410-0x801F6930,
// .data 0x80268A38-0x80268B40 (vtable 0x80268ADC), .sbss 0x802A9B58-0x802A9B70.
// GameCube-only backend: done bar is GC backend (regalloc/scheduling NONMATCHING allowed).
#include "radcore/radsoundbuffergcn.h"

// @data 0x802A9B58 s_pHighPriorityHead__29radSoundBufferAsyncRequestGcn
radSoundBufferAsyncRequestGcn* radSoundBufferAsyncRequestGcn::s_pHighPriorityHead;
// @data 0x802A9B5C s_pLowPriorityHead__29radSoundBufferAsyncRequestGcn
radSoundBufferAsyncRequestGcn* radSoundBufferAsyncRequestGcn::s_pLowPriorityHead;
// @data 0x802A9B60 s_pTransferBuffer__29radSoundBufferAsyncRequestGcn
char* radSoundBufferAsyncRequestGcn::s_pTransferBuffer;
// @data 0x802A9B64 s_pConvertBuffer__29radSoundBufferAsyncRequestGcn
char* radSoundBufferAsyncRequestGcn::s_pConvertBuffer;
// @data 0x802A9B68 s_transferSize__29radSoundBufferAsyncRequestGcn
unsigned int radSoundBufferAsyncRequestGcn::s_transferSize;
// @data 0x802A9B6C s_allocator__29radSoundBufferAsyncRequestGcn
radMemoryAllocator radSoundBufferAsyncRequestGcn::s_allocator;

#define ARQ_OWNER_IDLE 0xAAAAAAAA
#define ARQ_OWNER_POSTED 0xBBBBBBBB
#define ARQ_OWNER_DONE 0xDDDDDDDD

// 0x801F6410
radSoundBufferAsyncRequestGcn::radSoundBufferAsyncRequestGcn(radSoundBufferGcn* buffer,
                                                             int priority)
    : m_xBuffer(buffer), m_pNext(0), m_highPriority(false) {
    m_arqRequest.owner = ARQ_OWNER_IDLE;
}

// 0x801F64FC
void radSoundBufferAsyncRequestGcn::Queue() {
    radSoundBufferAsyncRequestGcn* p = m_highPriority ? s_pHighPriorityHead : s_pLowPriorityHead;
    radSoundBufferAsyncRequestGcn* last = 0;
    while (p != 0) {
        last = p;
        p = p->m_pNext;
    }
    if (last == 0) {
        *(m_highPriority ? &s_pHighPriorityHead : &s_pLowPriorityHead) = this;
    } else {
        last->m_pNext = this;
    }
    if (s_pHighPriorityHead == this || (s_pHighPriorityHead == 0 && s_pLowPriorityHead == this)) {
        Start();
    }
}

// 0x801F65A4
radSoundBufferAsyncRequestGcn::~radSoundBufferAsyncRequestGcn() {
    *(m_highPriority ? &s_pHighPriorityHead : &s_pLowPriorityHead) = m_pNext;
    if (s_pHighPriorityHead != 0) {
        s_pHighPriorityHead->Start();
    } else if (s_pLowPriorityHead != 0) {
        s_pLowPriorityHead->Start();
    }
}

// 0x801F6738
void radSoundBufferAsyncRequestGcn::Transfer(void* source, unsigned int destination,
                                             unsigned int length) {
    fn_800DDFD8(&m_arqRequest, ARQ_OWNER_POSTED, ARQ_TYPE_MRAM_TO_ARAM,
                m_highPriority ? ARQ_PRIORITY_HIGH : ARQ_PRIORITY_LOW, (u32)source, destination,
                length, ArqCallback);
    fn_801F799C()->GetRootTimerList()->CreateTimer(&m_xTimer, 1, this, 0, true, 0);
}

// 0x801F67E0
void radSoundBufferAsyncRequestGcn::OnTimerDone(unsigned int elapsedTime, void* userData) {
    if (m_arqRequest.owner == ARQ_OWNER_DONE) {
        m_arqRequest.owner = ARQ_OWNER_IDLE;
        m_xTimer = 0;
        OnTransferDone();
    }
}

// 0x801F6884
void radSoundBufferAsyncRequestGcn::ArqCallback(u32 pointerToARQRequest) {
    ((ARQRequest*)pointerToARQRequest)->owner = ARQ_OWNER_DONE;
}

// 0x801F6894
void radSoundBufferAsyncRequestGcn::Initialize(unsigned int transferBufferSize,
                                               radMemoryAllocator allocator) {
    s_allocator = allocator;
    s_transferSize = fn_801D1638(transferBufferSize / 2, 64);
    s_pTransferBuffer = (char*)fn_801D15B8(s_allocator, s_transferSize + 64, 32);
    s_pConvertBuffer = (char*)fn_801D15B8(s_allocator, s_transferSize + 64, 32);
}

// 0x801F68F4
void radSoundBufferAsyncRequestGcn::Terminate() {
    fn_801D1654(s_allocator, s_pTransferBuffer);
    fn_801D1654(s_allocator, s_pConvertBuffer);
}

// @rename 0x801F6928 @4@__dt__29radSoundBufferAsyncRequestGcnFv
