#ifndef RADCORE_RADSOUNDBUFFERGCN_H
#define RADCORE_RADSOUNDBUFFERGCN_H

// radsound GameCube backend: the ARAM sound buffer (radSoundBufferGcn) and its asynchronous
// MRAM -> ARAM transfers (radSoundBufferAsyncRequestGcn: an ARQ request queue with a high and a
// low priority list; radSoundBufferAsyncLoaderGcn: file -> buffer, deinterleaving / byte
// swapping PCM; radSoundBufferAsyncClearerGcn: fills a buffer region with silence).
//
// TU radSoundBufferGcn.cpp: .text 0x801F5248-0x801F5998 (provisional units radRefCount_17,
//   radSoundObjectGcn, radSoundBufferGcn), .sbss 0x802A9B50.
// TU radSoundBufferAsyncLoaderGcn.cpp: .text 0x801F5998-0x801F6410.
// TU radSoundBufferAsyncRequestGcn.cpp: .text 0x801F6410-0x801F6930, .sbss 0x802A9B58-0x802A9B70.
// TU radSoundBufferAsyncClearerGcn.cpp: .text 0x801F6930-0x801F6E24.
#include "radcore/radsoundobjectgcn.h" // radSoundObjectGcn, ref<T>, IRadTimer, IRadFile
#include "radcore/radsoundhal.h"       // IRadSoundHalBuffer
#include "radcore/radsoundheader.h"    // radSoundHeader
#include "radcore/radlinkedclass.h"
#include "sdk/ar.h" // ARQRequest
#include "sdk/os.h" // DCFlushRange

// The GameCube buffer TUs inline this form of radSoundHeader::GetEncoding (with a result local:
// their frames have one more slot than the early-return form in radsoundheader.cpp gives).
inline int radSoundBufferGcnGetEncoding(radSoundHeader* format) {
    int encoding;
    if (fn_800FD8EC(format->m_pData->m_encoding, "VAG ", 4) == 0) {
        encoding = radSoundEncoding_VAG;
    } else if (fn_800FD8EC(format->m_pData->m_encoding, "PCM ", 4) == 0) {
        encoding = radSoundEncoding_PCM;
    } else if (fn_800FD8EC(format->m_pData->m_encoding, "PCMB", 4) == 0) {
        encoding = radSoundEncoding_PCMB;
    } else if (fn_800FD8EC(format->m_pData->m_encoding, "XADP", 4) == 0) {
        encoding = radSoundEncoding_XADPCM;
    } else {
        encoding = radSoundEncoding_Unknown;
    }
    return encoding;
}

class radSoundBufferGcn : public IRadSoundHalBuffer,
                         public radLinkedClass<radSoundBufferGcn>,
                         public radSoundObjectGcn {
public:
    radSoundBufferGcn();
    virtual ~radSoundBufferGcn();

    virtual void AddRef();
    virtual void Release();
    virtual void Initialize(radSoundHeader* format, unsigned int numberOfFrames,
                            IRadMemoryObject* memory, bool looping);
    virtual bool IsLooping();
    virtual unsigned int GetNumberOfFrames();
    virtual radSoundHeader* GetFormat();
    virtual void LoadAsync(IRadFile* file, unsigned int bufferStartFrame,
                           unsigned int numberOfFrames, unsigned int fileStartFrame, int priority,
                           IRadSoundHalBufferLoadCallback* callback);
    virtual void ClearAsync(unsigned int bufferStartFrame, unsigned int numberOfFrames,
                            int priority, IRadSoundHalBufferClearCallback* callback);

    unsigned int GetSizeInBytes();                                   // 0x801F57C4
    unsigned int GetChannelAddress(unsigned int channel);            // 0x801F57CC (ARAM bytes)
    unsigned int GetChannelSampleAddress(unsigned int channel);      // 0x801F5808 (ARAM samples)
    unsigned int GetChannelSizeInBytes();                            // 0x801F5858

    bool m_looping;                            // 0x18
    unsigned int m_sizeInBytes;                // 0x1C
    unsigned int m_aramAddress;                // 0x20 (32-byte aligned start of the region)
    ref<IRadMemoryObject> m_xMemory;           // 0x24 (the sound memory block)
    ref<radSoundHeader> m_xFormat;             // 0x28
}; // 0x2C

// One queued MRAM -> ARAM transfer job; the head of its priority list is running. Derived classes
// start a transfer with Transfer(); OnTimerDone() polls the ARQ callback's mark every tick and calls
// OnTransferDone() when the DMA has finished.
class radSoundBufferAsyncRequestGcn : public IRadTimerCallback, public radSoundObjectGcn {
public:
    radSoundBufferAsyncRequestGcn(radSoundBufferGcn* buffer, int priority);
    virtual ~radSoundBufferAsyncRequestGcn();
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData);
    virtual void Start() = 0;          // 0x1C
    virtual void OnTransferDone() = 0; // 0x20

    void Queue();
    void Transfer(void* source, unsigned int destination, unsigned int length);
    static void ArqCallback(u32 pointerToARQRequest);
    static void Initialize(unsigned int transferBufferSize, radMemoryAllocator allocator);
    static void Terminate();

    static radSoundBufferAsyncRequestGcn* s_pHighPriorityHead; // 0x802A9B58
    static radSoundBufferAsyncRequestGcn* s_pLowPriorityHead;  // 0x802A9B5C
    static char* s_pTransferBuffer;                            // 0x802A9B60
    static char* s_pConvertBuffer;                             // 0x802A9B64
    static unsigned int s_transferSize;                        // 0x802A9B68
    static radMemoryAllocator s_allocator;                     // 0x802A9B6C

    ref<radSoundBufferGcn> m_xBuffer;          // 0x10
    radSoundBufferAsyncRequestGcn* m_pNext;    // 0x14
    ARQRequest m_arqRequest;                   // 0x18 (owner: 0xAAAAAAAA idle, 0xDDDDDDDD done)
    bool m_highPriority;                       // 0x38
    ref<IRefCount> m_xUnknown3C;               // 0x3C (never set)
    ref<IRadTimer> m_xTimer;                   // 0x40
}; // 0x44

class radSoundBufferAsyncLoaderGcn : public IRadFileCompletionCallback,
                                     public radSoundBufferAsyncRequestGcn {
public:
    radSoundBufferAsyncLoaderGcn(radSoundBufferGcn* buffer, IRadFile* file,
                                 unsigned int bufferStartFrame, unsigned int numberOfFrames,
                                 unsigned int fileStartFrame, int priority,
                                 IRadSoundHalBufferLoadCallback* callback);
    virtual ~radSoundBufferAsyncLoaderGcn();
    virtual void AddRef();
    virtual void Release();
    virtual void OnFileOperationsComplete(void* userData);
    virtual void Start();
    virtual void OnTransferDone();

    void ReadBlock();
    void Convert();
    void TransferChannel();

    unsigned int m_fileOffset;    // 0x48 (bytes)
    unsigned int m_bufferOffset;  // 0x4C (bytes per channel)
    unsigned int m_totalBytes;    // 0x50
    unsigned int m_channel;       // 0x54
    bool m_unk58;                 // 0x58
    unsigned int m_blockSize;     // 0x5C
    unsigned int m_bytesLoaded;   // 0x60
    ref<IRadFile> m_xFile;        // 0x64
    ref<IRadSoundHalBufferLoadCallback> m_xCallback; // 0x68
}; // 0x6C

class radSoundBufferAsyncClearerGcn : public radSoundBufferAsyncRequestGcn {
public:
    radSoundBufferAsyncClearerGcn(radSoundBufferGcn* buffer, unsigned int bufferStartFrame,
                                  unsigned int numberOfFrames, int priority,
                                  IRadSoundHalBufferClearCallback* callback);
    virtual ~radSoundBufferAsyncClearerGcn();
    virtual void Start();
    virtual void OnTransferDone();
    virtual void AddRef();
    virtual void Release();

    void TransferBlock();

    unsigned int m_bufferOffset;  // 0x44 (bytes per channel)
    unsigned int m_channel;       // 0x48
    unsigned int m_blockSize;     // 0x4C
    unsigned int m_bytesCleared;  // 0x50
    unsigned int m_totalBytes;    // 0x54 (bytes per channel)
    ref<IRadSoundHalBufferClearCallback> m_xCallback; // 0x58
}; // 0x5C

#endif
