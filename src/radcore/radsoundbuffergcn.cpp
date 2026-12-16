// UNIT-NOTE: radcore/radsoundbuffergcn.cpp: .text 0x801F5248-0x801F5998, .data 0x80268708?-0x80268880
// (vtables 0x802687EC radSoundBufferGcn, 0x80268824 radSoundObjectGcn, 0x80268848
// IRadSoundHalBuffer), .sdata 0x802A897C-0x802A89D8, .sbss 0x802A9B50.
// GameCube-only backend: done bar is GC backend (regalloc/scheduling NONMATCHING allowed).
#include "radcore/radsoundbuffergcn.h"

// @data 0x802A9B50 s_pLinkedClassHead__34radLinkedClass<17radSoundBufferGcn>
template <>
radSoundBufferGcn* radLinkedClass<radSoundBufferGcn>::s_pLinkedClassHead = 0;

// 0x801F5248
// @rename 0x801F5354 __dt__17radSoundObjectGcnFv
radSoundBufferGcn::radSoundBufferGcn()
    : m_looping(false), m_sizeInBytes(0), m_aramAddress(0) {}

// 0x801F53E8
void radSoundBufferGcn::Initialize(radSoundHeader* format, unsigned int numberOfFrames,
                                   IRadMemoryObject* memory, bool looping) {
    m_looping = looping;
    m_xFormat = format;
    radSoundBufferGcnGetEncoding(m_xFormat.Get());
    m_xFormat = format;
    m_xMemory = memory;
    m_sizeInBytes = fn_801EF478(format, numberOfFrames);
    m_aramAddress = fn_801D1638((unsigned int)m_xMemory->GetMemoryAddress(), 32);
}

// 0x801F5594
radSoundBufferGcn::~radSoundBufferGcn() {}

// 0x801F56DC
void radSoundBufferGcn::LoadAsync(IRadFile* file, unsigned int bufferStartFrame,
                                  unsigned int numberOfFrames, unsigned int fileStartFrame,
                                  int priority, IRadSoundHalBufferLoadCallback* callback) {
    new (1) radSoundBufferAsyncLoaderGcn(this, file, bufferStartFrame, numberOfFrames,
                                         fileStartFrame, priority, callback);
}

// 0x801F5758
void radSoundBufferGcn::ClearAsync(unsigned int bufferStartFrame, unsigned int numberOfFrames,
                                   int priority, IRadSoundHalBufferClearCallback* callback) {
    new (1) radSoundBufferAsyncClearerGcn(this, bufferStartFrame, numberOfFrames, priority,
                                          callback);
}

// 0x801F57C4
unsigned int radSoundBufferGcn::GetSizeInBytes() {
    return m_sizeInBytes;
}

// 0x801F57CC
unsigned int radSoundBufferGcn::GetChannelAddress(unsigned int channel) {
    return m_aramAddress + channel * GetChannelSizeInBytes();
}

// 0x801F5808
unsigned int radSoundBufferGcn::GetChannelSampleAddress(unsigned int channel) {
    return GetChannelAddress(channel) / (m_xFormat.Get()->GetBitsPerSample() / 8);
}

// 0x801F5858
unsigned int radSoundBufferGcn::GetChannelSizeInBytes() {
    return fn_801D1638(m_sizeInBytes / m_xFormat->GetNumberOfChannels(), 32);
}

// 0x801F5890
IRadSoundHalBuffer* fn_801F5890(radMemoryAllocator allocator) {
    return new (allocator) radSoundBufferGcn();
}

// 0x801F58C4
unsigned int radSoundBufferGcn::GetNumberOfFrames() {
    return fn_801EF780(m_xFormat, m_sizeInBytes);
}

// 0x801F58F0
bool radSoundBufferGcn::IsLooping() {
    return m_looping;
}

// 0x801F58F8
#pragma push
#pragma dont_inline on // TEMP: the original calls an out-of-line ref<T> accessor here (see report)
radSoundHeader* radSoundBufferGcn::GetFormat() {
    return m_xFormat;
}
#pragma pop

// 0x801F591C
void radSoundBufferGcn::AddRef() {
    radRefCount::AddRef();
}

// 0x801F592C
void radSoundBufferGcn::Release() {
    radRefCount::Release();
}

// @rename 0x801F5988 __opP14radSoundHeader__21ref<14radSoundHeader>CFv
// @rename 0x801F5990 @12@__dt__17radSoundBufferGcnFv
