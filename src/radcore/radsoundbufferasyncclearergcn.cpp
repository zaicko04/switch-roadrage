// UNIT-NOTE: radcore/radsoundbufferasyncclearergcn.cpp: .text 0x801F6930-0x801F6E24,
// .data 0x80268B40-0x80268CC8 (vtable 0x80268C48).
// GameCube-only backend: done bar is GC backend (regalloc/scheduling NONMATCHING allowed).
#include "radcore/radsoundbuffergcn.h"

extern "C" void* memset(void* dst, int c, unsigned long n);

// 0x801F6930
radSoundBufferAsyncClearerGcn::radSoundBufferAsyncClearerGcn(radSoundBufferGcn* buffer,
                                                             unsigned int bufferStartFrame,
                                                             unsigned int numberOfFrames,
                                                             int priority,
                                                             IRadSoundHalBufferClearCallback* callback)
    : radSoundBufferAsyncRequestGcn(buffer, priority), m_channel(0), m_blockSize(0),
      m_bytesCleared(0), m_xCallback(callback) {
    m_bufferOffset = fn_801EF478(m_xBuffer.Get()->GetFormat(), bufferStartFrame) /
                     m_xBuffer->GetFormat()->GetNumberOfChannels();
    m_totalBytes = fn_801EF478(m_xBuffer.Get()->GetFormat(), numberOfFrames) /
                   m_xBuffer->GetFormat()->GetNumberOfChannels();
    AddRef();
    Queue();
}

// 0x801F6A6C
void radSoundBufferAsyncClearerGcn::AddRef() {
    radRefCount::AddRef();
}

// 0x801F6A7C
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundBufferAsyncClearerGcn::Start() {
    unsigned char silence;
    if (m_xBuffer.Get()->GetFormat()->GetBitsPerSample() == 8) {
        silence = 0x80;
    } else if (m_xBuffer->GetFormat()->GetBitsPerSample() == 16) {
        silence = 0;
    }
    unsigned int size = m_totalBytes;
    unsigned int max = s_transferSize;
    if (size > max) {
        size = max;
    }
    memset(s_pTransferBuffer, silence, size);
    DCFlushRange(s_pTransferBuffer, size);
    TransferBlock();
}

// 0x801F6B30
void radSoundBufferAsyncClearerGcn::TransferBlock() {
    m_blockSize = m_totalBytes - m_bytesCleared;
    if (m_blockSize > s_transferSize) {
        m_blockSize = s_transferSize;
    }
    unsigned int destination =
        m_bufferOffset + m_xBuffer->GetChannelAddress(m_channel) + m_bytesCleared;
    Transfer(s_pTransferBuffer, destination, fn_801D1638(m_blockSize, 32));
}

// 0x801F6BB8
void radSoundBufferAsyncClearerGcn::OnTransferDone() {
    m_bytesCleared += m_blockSize;
    if (m_bytesCleared < m_totalBytes) {
        TransferBlock();
    } else {
        m_channel++;
        if (m_channel < m_xBuffer.Get()->GetFormat()->GetNumberOfChannels()) {
            m_bytesCleared = 0;
            TransferBlock();
        } else {
            if (m_xCallback != 0) {
                m_xCallback.Get()->OnBufferClearComplete();
            }
            Release();
        }
    }
}

// 0x801F6D2C
void radSoundBufferAsyncClearerGcn::Release() {
    radRefCount::Release();
}

// 0x801F6D88
radSoundBufferAsyncClearerGcn::~radSoundBufferAsyncClearerGcn() {}

// @rename 0x801F6E1C @4@__dt__29radSoundBufferAsyncClearerGcnFv
