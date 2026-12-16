// UNIT-NOTE: radcore/radsoundclip.cpp: .text 0x801F0640-0x801F17A4, .data 0x802679B8-0x80267CE0.
#include "radcore/radsoundclip.h"

extern "C" int sprintf(char* buffer, const char* format, ...);

// Inline header accessors (the original goes through inline getters: plain field reads give a
// smaller OnFileOperationsComplete frame).
static inline unsigned int GetDataOffset(radSoundHeader* header) {
    return header->m_pData->m_dataOffset;
}
static inline unsigned int GetChannels(radSoundHeader* header) {
    return header->m_pData->m_channels;
}

// 0x801F0640
radSoundClip::radSoundClip()
    : radRefCount(0), m_looping(false), m_trim(1.0f), m_state(radSoundClipState_NoData) {
    fn_801F799C()->AddRef();
    radMemoryAllocator a = m_thisAllocator;
    fn_801E29A8(&m_xFileName, a);
    radMemoryAllocator b = m_thisAllocator;
    radObjectListCreate(&m_xCallbacks.m_p, b);
    m_xHeader = fn_801EFBB0(m_thisAllocator);
}

// 0x801F0800
radSoundClip::~radSoundClip() {
    fn_801F799C()->Release();
}

// 0x801F09FC
void radSoundClip::SetMemoryRegion(IRadSoundHalMemoryRegion* region) {
    m_xMemoryRegion = region;
}

// 0x801F0A68
IRadSoundHalMemoryRegion* radSoundClip::GetMemoryRegion() {
    return m_xMemoryRegion;
}

// 0x801F0A70
void radSoundClip::Load(const char* fileName) {
    SetState(radSoundClipState_Loading);
    m_xFileName.Get()->Copy(fileName);
    fn_801F799C()->AddToLoadQueue(this);
}

// 0x801F0AE4
const char* radSoundClip::GetFileName() {
    return m_xFileName.Get()->GetChars();
}

// 0x801F0B14
void radSoundClip::SetLooping(bool looping) {
    m_looping = looping;
}

// 0x801F0B1C
bool radSoundClip::GetLooping() {
    return m_looping;
}

// 0x801F0B24
void radSoundClip::SetTrim(float trim) {
    m_trim = trim;
}

// 0x801F0B2C
float radSoundClip::GetTrim() {
    return m_trim;
}

// 0x801F0B34
// NONMATCHING: stack slots only (wrapper ref at 0x24, original 0x20)
void radSoundClip::RegisterStateChangeCallback(radSoundClipCallback callback, void* userData) {
    ref<IRadWeakCallbackWrapper> xWrapper;
    radMemoryAllocator allocator = m_thisAllocator;
    radWeakCallbackWrapperCreate(&xWrapper, allocator);
    xWrapper->SetWeakCallback((void*)callback);
    xWrapper->SetUserData(userData);
    m_xCallbacks.Get()->AddObject(xWrapper);
}

// 0x801F0BE4
// NONMATCHING: stack slots only (wrapper ref at 0x2c, original 0x28)
void radSoundClip::UnregisterStateChangeCallback(radSoundClipCallback callback, void* userData) {
    ref<IRadWeakCallbackWrapper> xWrapper;
    for (unsigned int i = 0; i < m_xCallbacks.Get()->GetSize(); i++) {
        xWrapper = (IRadWeakCallbackWrapper*)m_xCallbacks.Get()->GetAt(i);
        if (xWrapper.Get()->GetWeakCallback() == (void*)callback &&
            xWrapper->GetUserData() == userData) {
            m_xCallbacks->RemoveObject(xWrapper);
            return;
        }
        xWrapper = 0;
    }
}

// 0x801F0D8C
void radSoundClip::SetState(radSoundClipState state) {
    if (m_state != state) {
        m_state = state;
        AddRef();
        ref<IRadWeakCallbackWrapper> xWrapper;
        for (unsigned int i = 0; i < m_xCallbacks.Get()->GetSize(); i++) {
            xWrapper = (IRadWeakCallbackWrapper*)m_xCallbacks.Get()->GetAt(i);
            ((radSoundClipCallback)xWrapper->GetWeakCallback())(xWrapper->GetUserData(), m_state);
            xWrapper = 0;
        }
        Release();
    }
}

// 0x801F0F30
void radSoundClip::Release() {
    radRefCount::Release();
}

// 0x801F0F8C
void radSoundClip::AddRef() {
    radRefCount::AddRef();
}

// 0x801F0F9C
radSoundClipState radSoundClip::GetState() {
    return m_state;
}

// 0x801F0FA4
void radSoundClip::OnLoadQueueComplete() {
    fn_801DA96C(&m_xFile, m_xFileName.Get()->GetChars(), 0, 0, 1, 0, 1, 0);
    m_xFile.Get()->ReadAsync(m_xHeader->m_pData, 0x40);
    m_xFile.Get()->AddCompletionCallback(this, 0);
}

// 0x801F1050
// NONMATCHING: stack frame 0x130 vs 0x138 (local slots)
void radSoundClip::OnFileOperationsComplete(void* userData) {
    fn_801EFA8C(m_xHeader);
    ref<IRadMemoryObject> xMemory;
    unsigned int size = fn_801D1638(m_xFile.Get()->GetSize() - GetDataOffset(m_xHeader),
                                    lbl_802A8978 * GetChannels(m_xHeader));
    ref<IRadSoundHalMemoryRegion> xRegion;
    if (m_xMemoryRegion != 0) {
        // ref = ref, with the operands of the inequality the other way round than ref<T>'s
        // operator= in radsoundutil.h
        if (m_xMemoryRegion.m_p != xRegion.m_p) {
            if (xRegion.m_p != 0) {
                xRegion.m_p->Release();
            }
            xRegion.m_p = m_xMemoryRegion.m_p;
            if (xRegion.m_p != 0) {
                xRegion.m_p->AddRef();
            }
        }
    } else {
        xRegion = fn_801F799C()->GetRootMemoryRegion();
    }
    xRegion.Get()->CreateMemoryObject(&xMemory, size);
    if (xMemory != 0) {
        m_xBuffer = fn_801F5890(m_thisAllocator);
        m_xBuffer.Get()->Initialize(m_xHeader,
                              fn_801EF780(m_xHeader, m_xFile.Get()->GetSize() -
                                                         GetDataOffset(m_xHeader)),
                              xMemory, m_looping);
        m_xBuffer.Get()->LoadAsync(m_xFile, 0, m_xBuffer.Get()->GetNumberOfFrames(), 0, 0, this);
    } else {
        char buffer[128];
        unsigned int freeBytes = 0;
        xRegion.Get()->GetStats(&freeBytes, 0, 0, false);
        fn_801D038C("radSoundClip: Out of memory.\n");
        fn_801D038C("----------------------------\n");
        sprintf(buffer, "\t   * File: [%s]\n", m_xFile.Get()->GetFilename());
        fn_801D038C(buffer);
        sprintf(buffer, "    * Allocating:     [%d] Bytes.\n", size);
        fn_801D038C(buffer);
        sprintf(buffer, "    * Free in region: [%d] Bytes\n", freeBytes);
        fn_801D038C(buffer);
        m_xFile = 0;
        fn_801F799C()->RemoveFromLoadQueue(this);
        SetState(radSoundClipState_NoData);
    }
}

// @rename 0x801F1508 __as__30ref<23IRadWeakCallbackWrapper>FP23IRadWeakCallbackWrapper

// 0x801F157C
void radSoundClip::OnBufferLoadComplete() {
    m_xFile = 0;
    fn_801F799C()->RemoveFromLoadQueue(this);
    SetState(radSoundClipState_Ready);
}

// 0x801F1718
IRadSoundClip* fn_801F1718(radMemoryAllocator allocator) {
    return new (allocator) radSoundClip();
}

// 0x801F174C
IRadSoundHalBuffer* radSoundClip::GetBuffer() {
    return m_xBuffer;
}

// @rename 0x801F1754 @4@Release__12radSoundClipFv
// @rename 0x801F175C @4@AddRef__12radSoundClipFv
// @rename 0x801F1764 @4@OnFileOperationsComplete__12radSoundClipFPv
// @rename 0x801F176C @8@Release__12radSoundClipFv
// @rename 0x801F1774 @8@AddRef__12radSoundClipFv
// @rename 0x801F177C @8@OnLoadQueueComplete__12radSoundClipFv
// @rename 0x801F1784 @12@Release__12radSoundClipFv
// @rename 0x801F178C @12@AddRef__12radSoundClipFv
// @rename 0x801F1794 @12@OnBufferLoadComplete__12radSoundClipFv
// @rename 0x801F179C @24@__dt__12radSoundClipFv
// @data 0x802679B8 ...data.0
