// UNIT-NOTE: radcore/radsoundstreamplayer.cpp: .text 0x801F2C18-0x801F5248, .sbss 0x802A9B48.
#include "radcore/radsoundstreamplayer.h"
#include "radcore/raddebug.h" // fn_801D038C (debug print)

extern "C" int sprintf(char* buffer, const char* format, ...);

// TODO: the format comparison is an inline returning bool (the original is unknown).
inline bool IsSameFormat(radSoundHeader* a, radSoundHeader* b) {
    bool same = fn_800FD8EC(a->m_pData, b->m_pData, 0x40) == 0;
    return same;
}

// 0x801F2C18
radSoundStreamPlayer::radSoundStreamPlayer(radMemoryAllocator allocator)
    : radRefCount(0), m_looping(false), m_bufferSize(0x31380), m_bufferOperations(0),
      m_sourceFrame(0), m_endFrame(0xFFFFFFFF), m_playbackPosition(0), m_servicing(false),
      m_state(radSoundStreamPlayerState_NoSource), m_pCallbackCC(0), m_pCallbackCCUserData(0),
      m_fileOperations(0) {
    fn_801F799C()->AddRef();
    fn_801F799C()->GetRootTimerList()->CreateTimer(&m_xTimer, 1, this, 0, false, 0);
    radObjectListCreate(&m_xCallbacks, m_thisAllocator);
    m_xHeader = fn_801EFBB0(m_thisAllocator);
    m_xVoice = fn_801F9694(m_thisAllocator);
}

// 0x801F2EC0
radSoundStreamPlayer::~radSoundStreamPlayer() {
    fn_801F799C()->Release();
}

// 0x801F30C4
void radSoundStreamPlayer::SetMemoryRegion(IRadSoundHalMemoryRegion* region) {
    m_xMemoryRegion = region;
}

// 0x801F3130
IRadSoundHalMemoryRegion* radSoundStreamPlayer::GetMemoryRegion() {
    return m_xMemoryRegion;
}

// 0x801F3138
void radSoundStreamPlayer::SetPriority(unsigned int priority) {
    m_xVoice->SetPriority(priority);
}

// 0x801F3168
unsigned int radSoundStreamPlayer::GetPriority() {
    return m_xVoice->GetPriority();
}

// 0x801F3198
void radSoundStreamPlayer::Play(bool hold) {
    if (m_state == radSoundStreamPlayerState_Stopped) {
        StartVoice();
        if (m_endFrame != 0xFFFFFFFF) {
            SetState(radSoundStreamPlayerState_PlayingEnd);
        } else {
            SetState(radSoundStreamPlayerState_Playing);
        }
    } else if (m_state == radSoundStreamPlayerState_Loading) {
        SetState(radSoundStreamPlayerState_QueuedPlay);
    }
}

// 0x801F3218
bool radSoundStreamPlayer::IsPlaying() {
    return m_state == radSoundStreamPlayerState_QueuedPlay ||
           m_state == radSoundStreamPlayerState_Playing ||
           m_state == radSoundStreamPlayerState_PlayingEnd;
}

// 0x801F3250
void radSoundStreamPlayer::StartVoice() {
    m_playbackPosition = m_xVoice.Get()->GetPlaybackPosition();
    m_xVoice->Play();
    m_xTimer->Start();
}

// 0x801F32B8
void radSoundStreamPlayer::Stop() {
    if (m_state == radSoundStreamPlayerState_QueuedPlay) {
        SetState(radSoundStreamPlayerState_Loading);
    } else if (m_state == radSoundStreamPlayerState_Playing ||
               m_state == radSoundStreamPlayerState_PlayingEnd) {
        StopVoice();
        SetState(radSoundStreamPlayerState_Stopped);
    }
}

// 0x801F331C
void radSoundStreamPlayer::StopVoice() {
    m_xTimer.Get()->Stop();
    m_xVoice->Stop();
}

// 0x801F336C
void radSoundStreamPlayer::SetBufferSize(unsigned int frames) {
    m_bufferSize = frames;
}

// 0x801F3374
unsigned int radSoundStreamPlayer::GetBufferSize() {
    return m_bufferSize;
}

// 0x801F337C
void radSoundStreamPlayer::SetPositional(bool positional) {
    m_xVoice->SetPositional(positional);
}

// 0x801F33AC
bool radSoundStreamPlayer::GetPositional() {
    return m_xVoice->GetPositional();
}

// 0x801F33DC
// NONMATCHING: wrapper ref local at 0x24 vs 0x20 (stack slot order); no .Get()/operator& combination matched
void radSoundStreamPlayer::RegisterEventCallback(radSoundStreamPlayerCallback callback,
                                                 void* userData) {
    ref<IRadWeakCallbackWrapper> xWrapper;
    radMemoryAllocator allocator = m_thisAllocator;
    radWeakCallbackWrapperCreate(&xWrapper, allocator);
    xWrapper->SetWeakCallback((void*)callback);
    xWrapper->SetUserData(userData);
    m_xCallbacks.Get()->AddObject(xWrapper);
}

// 0x801F348C
// NONMATCHING: frame right; xWrapper at 0x2c vs 0x28 (a 4-byte inline slot sits below it in ours, above it in the target), same as RegisterEventCallback
void radSoundStreamPlayer::UnregisterEventCallback(radSoundStreamPlayerCallback callback,
                                                   void* userData) {
    ref<IRadWeakCallbackWrapper> xWrapper;
    for (unsigned int i = 0; i < m_xCallbacks->GetSize(); i++) {
        xWrapper = (IRadWeakCallbackWrapper*)m_xCallbacks->GetAt(i);
        if (xWrapper.Get()->GetWeakCallback() == (void*)callback &&
            xWrapper.Get()->GetUserData() == userData) {
            m_xCallbacks.Get()->RemoveObject(xWrapper);
            return;
        }
        xWrapper = 0;
    }
}

// 0x801F3634
void radSoundStreamPlayer::SetState(radSoundStreamPlayerState state) {
    if (state != m_state) {
        m_state = state;
        AddRef();
        ref<IRadWeakCallbackWrapper> xWrapper;
        for (unsigned int i = 0; i < m_xCallbacks.Get()->GetSize(); i++) {
            xWrapper = (IRadWeakCallbackWrapper*)m_xCallbacks.Get()->GetAt(i);
            ((radSoundStreamPlayerCallback)xWrapper->GetWeakCallback())(
                xWrapper->GetUserData(), state);
        }
        Release();
    }
}

// 0x801F3790
void radSoundStreamPlayer::Release() {
    radRefCount::Release();
}

// 0x801F37EC
void radSoundStreamPlayer::AddRef() {
    radRefCount::AddRef();
}

// 0x801F37FC
radSoundStreamPlayerState radSoundStreamPlayer::GetState() {
    return m_state;
}

// 0x801F3804
void radSoundStreamPlayer::SetFile(const char* fileName) {
    if (fileName != 0) {
        ref<IRadFile> xFile;
        fn_801DA96C(&xFile.m_p, fileName, 0, 0, 2, 0, m_thisAllocator, 0);
        SetDataSource(xFile);
    } else {
        SetDataSource(0);
    }
}

// 0x801F38B0
const char* radSoundStreamPlayer::GetFileName() {
    if (m_xFile != 0) {
        return m_xFile->GetFilename();
    }
    return 0;
}

// 0x801F38F0
// NONMATCHING: stack frame 0x50 vs 0x78: the inlined SetState needs more slots here than the out-of-line SetState (which matches) has
void radSoundStreamPlayer::SetDataSource(IRadFile* file) {
    StopVoice();
    m_xVoice->SetPlaybackPosition(0);
    m_sourceFrame = 0;
    m_endFrame = 0xFFFFFFFF;
    m_playbackPosition = 0;
    m_xFile = 0;
    m_xHeader = 0;
    if (file != 0) {
        m_fileOperations++;
        m_xFile = file;
        m_xHeader = fn_801EFBB0(m_thisAllocator);
        m_xHeader->AddRef();
        m_xFile->ReadAsync(m_xHeader->m_pData, 0x40);
        m_xFile->AddCompletionCallback(this, m_xHeader);
        SetState(radSoundStreamPlayerState_Loading);
    } else {
        SetState(radSoundStreamPlayerState_NoSource);
    }
}

// 0x801F3CF4
IRadFile* radSoundStreamPlayer::GetDataSource() {
    return m_xFile;
}

// 0x801F3CFC
// NONMATCHING: channels kept in r28 vs r27; stack slots shifted by 4; constant-pool base reloc name
void radSoundStreamPlayer::OnFileOperationsComplete(void* userData) {
    m_fileOperations--;
    if (m_fileOperations == 0 && m_xHeader != 0) {
        fn_801EFA8C(m_xHeader);
        if (m_xVoice->GetBuffer() == 0 ||
            !IsSameFormat(m_xHeader, m_xVoice->GetBuffer()->GetFormat())) {
            if (m_xVoice->GetBuffer() != 0) {
                fn_801D038C("radSoundStreamPlayer: Warning streamer realloc due to sampling format "
                            "missmatch\n");
                m_xVoice->SetBuffer(0);
            }
            unsigned int channels = m_xHeader->m_pData->m_channels;
            unsigned int size = fn_801D1638(fn_801EF478(m_xHeader, m_bufferSize),
                                            lbl_802A8978 * channels);
            ref<IRadMemoryObject> xMemory;
            ref<IRadSoundHalMemoryRegion> xRegion;
            if (m_xMemoryRegion != 0) {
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
            xRegion->CreateMemoryObject(&xMemory, size);
            if (xMemory != 0) {
                ref<IRadSoundHalBuffer> xBuffer(fn_801F5890(m_thisAllocator));
                xBuffer.Get()->Initialize(m_xHeader, m_bufferSize, xMemory, true);
                m_xVoice.Get()->SetBuffer(xBuffer);
            } else {
                char buffer[128];
                unsigned int freeBytes = 0;
                xRegion.Get()->GetStats(&freeBytes, 0, 0, 0);
                fn_801D038C("radSoundStreamPlayer: Out of memory.\n");
                fn_801D038C("------------------------------------\n");
                sprintf(buffer, "\t   * File: [%s]\n", m_xFile.Get()->GetFilename());
                fn_801D038C(buffer);
                sprintf(buffer, "    * Allocating:     [%d] Bytes.\n", size);
                fn_801D038C(buffer);
                sprintf(buffer, "    * Free in region: [%d] Bytes\n", freeBytes);
                fn_801D038C(buffer);
            }
        }
        if (m_xVoice.Get()->GetBuffer() != 0) {
            Service();
        } else {
            m_xFile = 0;
            m_xHeader = 0;
            SetState(radSoundStreamPlayerState_NoSource);
        }
    }
    ((IRefCount*)userData)->Release();
}

// 0x801F424C
void radSoundStreamPlayer::vfCC(void* callback, void* userData) {
    m_pCallbackCC = callback;
    m_pCallbackCCUserData = userData;
}

// 0x801F4258
void radSoundStreamPlayer::Service() {
    m_servicing = true;
    FillHalf(0);
    FillHalf(1);
    m_servicing = false;
}

// 0x801F42A4
// NONMATCHING: header ref / data offset kept in r25/r24 vs r24/r23; inline SetState ref local at 0x48 vs 0x44
void radSoundStreamPlayer::FillHalf(int half) {
    unsigned int halfFrames = m_xVoice.Get()->GetBuffer()->GetNumberOfFrames() / 2;
    unsigned int frames = halfFrames;
    unsigned int loads = 0;
    unsigned int startFrame;
    if (half == 0) {
        startFrame = 0;
    } else {
        startFrame = m_xVoice.Get()->GetBuffer()->GetNumberOfFrames() / 2;
    }
    while (frames != 0) {
        unsigned int available;
        if (m_xFile != 0) {
            unsigned int dataOffset = m_xHeader->m_pData->m_dataOffset;
            available = fn_801EF780(m_xHeader, m_xFile.Get()->GetSize() - dataOffset) - m_sourceFrame;
        } else {
            available = 0;
        }
        if (available == 0 && m_state != radSoundStreamPlayerState_NoSource &&
            m_endFrame == 0xFFFFFFFF) {
            if (m_looping && m_xFile != 0) {
                m_sourceFrame = 0;
                continue;
            }
            m_endFrame = startFrame;
            if (m_state == radSoundStreamPlayerState_Playing) {
                SetState(radSoundStreamPlayerState_PlayingEnd);
            }
        }
        if (available == 0) {
            m_bufferOperations++;
            m_xVoice->GetBuffer()->ClearAsync(startFrame, frames, true, this);
            return;
        }
        m_endFrame = 0xFFFFFFFF;
        unsigned int count;
        if (available < frames) {
            count = available;
        } else {
            count = frames;
        }
        if (loads == m_bufferOperations || m_servicing == true) {
            m_bufferOperations++;
            loads++;
            m_xVoice->GetBuffer()->LoadAsync(m_xFile, startFrame, count, m_sourceFrame, true, this);
        } else {
            fn_801D038C("radSoundStreamPlayer: Streamer is skipping\n");
        }
        m_sourceFrame += count;
        startFrame += count;
        frames -= count;
    }
}

// 0x801F45E8
// NONMATCHING: stack frame 0x68 vs 0x90 (inline SetState ref local slot)
void radSoundStreamPlayer::OnBufferOperationComplete() {
    m_bufferOperations--;
    if (m_bufferOperations == 0 && m_fileOperations == 0 &&
        (m_state == radSoundStreamPlayerState_QueuedPlay ||
         m_state == radSoundStreamPlayerState_Loading)) {
        m_xFile->SetPriority(0);
        if (m_state == radSoundStreamPlayerState_QueuedPlay) {
            StartVoice();
            if (m_endFrame != 0xFFFFFFFF) {
                SetState(radSoundStreamPlayerState_PlayingEnd);
            } else {
                SetState(radSoundStreamPlayerState_Playing);
            }
        } else if (m_state == radSoundStreamPlayerState_Loading) {
            SetState(radSoundStreamPlayerState_Stopped);
        }
    }
}

// 0x801F49A4
void radSoundStreamPlayer::OnBufferLoadComplete() {
    OnBufferOperationComplete();
}

// 0x801F49C4
void radSoundStreamPlayer::OnBufferClearComplete() {
    OnBufferOperationComplete();
}

// 0x801F49E4
void radSoundStreamPlayer::SetMuted(bool muted) {
    m_xVoice->SetMuted(muted);
}

// 0x801F4A14
bool radSoundStreamPlayer::GetMuted() {
    return m_xVoice->GetMuted();
}

// 0x801F4A44
void radSoundStreamPlayer::SetLooping(bool looping) {
    m_looping = looping;
}

// 0x801F4A4C
bool radSoundStreamPlayer::GetLooping() {
    return m_looping;
}

// 0x801F4A54
void radSoundStreamPlayer::SetVolume(float volume) {
    m_xVoice->SetVolume(volume);
}

// 0x801F4A84
float radSoundStreamPlayer::GetVolume() {
    return m_xVoice->GetVolume();
}

// 0x801F4AB4
void radSoundStreamPlayer::SetPitch(float pitch) {
    m_xVoice->SetPitch(pitch);
}

// 0x801F4AE4
float radSoundStreamPlayer::GetPitch() {
    return m_xVoice->GetPitch();
}

// 0x801F4B14
void radSoundStreamPlayer::SetPan(float pan) {
    m_xVoice->SetPan(pan);
}

// 0x801F4B44
float radSoundStreamPlayer::GetPan() {
    return m_xVoice->GetPan();
}

// 0x801F4B74
void radSoundStreamPlayer::SetAuxMode(unsigned int aux, int mode) {
    m_xVoice->SetAuxMode(aux, mode);
}

// 0x801F4BA4
int radSoundStreamPlayer::GetAuxMode(unsigned int aux) {
    return m_xVoice->GetAuxMode(aux);
}

// 0x801F4BD4
void radSoundStreamPlayer::SetAuxGain(unsigned int aux, float gain) {
    m_xVoice->SetAuxGain(aux, gain);
}

// 0x801F4C04
float radSoundStreamPlayer::GetAuxGain(unsigned int aux) {
    return m_xVoice->GetAuxGain(aux);
}

// 0x801F4C34
void radSoundStreamPlayer::SetTrim(float trim) {
    m_xVoice->SetTrim(trim);
}

// 0x801F4C64
float radSoundStreamPlayer::GetTrim() {
    return m_xVoice->GetTrim();
}

// 0x801F4C94
// NONMATCHING: reloc names only (fn_800FB278 = __cvt_fp2unsigned, float constants unnamed)
unsigned int radSoundStreamPlayer::GetPlaybackTime() {
    if (m_xVoice.Get()->GetBuffer() != 0) {
        unsigned int numFrames = m_xVoice.Get()->GetBuffer()->GetNumberOfFrames();
        int half = numFrames / 2;
        int frames = m_playbackPosition % half;
        frames = m_sourceFrame + frames - m_xVoice.Get()->GetBuffer()->GetNumberOfFrames();
        if (m_state == radSoundStreamPlayerState_PlayingEnd) {
            frames = frames - m_sourceFrame % half + half;
            if ((int)m_endFrame < half && (int)m_playbackPosition < half) {
                frames += half;
            } else if ((int)m_endFrame >= half && (int)m_playbackPosition >= half) {
                frames += half;
            }
        }
        radSoundHeader* format = m_xVoice.Get()->GetBuffer()->GetFormat();
        return (unsigned int)(1000.0f * ((float)frames / (float)format->GetSampleRate()));
    }
    return 0;
}

// 0x801F4E0C
// NONMATCHING: local array at 0x14 vs 0x18 and index register allocation
void radSoundStreamPlayer::OnTimerDone(unsigned int elapsedTime, void* userData) {
    unsigned int position = m_xVoice->GetPlaybackPosition();
    unsigned int lastPosition = m_playbackPosition;
    m_playbackPosition = position;
    unsigned int halves[2];
    halves[0] = 0;
    halves[1] = m_bufferSize / 2;
    for (unsigned int i = 0; i < 2; i++) {
        unsigned int halfStart = halves[i];
        if (lastPosition > position) {
            if (m_endFrame != 0xFFFFFFFF &&
                (m_endFrame > lastPosition || m_endFrame <= position)) {
                SetDataSource(0);
                return;
            }
            if (halfStart > lastPosition || halfStart <= position) {
                FillHalf(i == 0 ? 1 : 0);
                return;
            }
        } else {
            if (m_endFrame != 0xFFFFFFFF && m_endFrame > lastPosition && m_endFrame <= position) {
                SetDataSource(0);
                return;
            }
            if (halfStart <= position && halfStart > lastPosition) {
                FillHalf(i == 0 ? 1 : 0);
                return;
            }
        }
    }
}

// 0x801F4F64
void radSoundStreamPlayer::SetPosition(const radSoundVector& position) {
    m_xVoice->SetPosition(position);
}

// 0x801F4F94
void radSoundStreamPlayer::GetPosition(radSoundVector* position) {
    m_xVoice->GetPosition(position);
}

// 0x801F4FC4
void radSoundStreamPlayer::SetVelocity(const radSoundVector& velocity) {
    m_xVoice->SetVelocity(velocity);
}

// 0x801F4FF4
void radSoundStreamPlayer::GetVelocity(radSoundVector* velocity) {
    m_xVoice->GetVelocity(velocity);
}

// 0x801F5024
void radSoundStreamPlayer::SetOrientation(const radSoundVector& front, const radSoundVector& top) {
    m_xVoice->SetOrientation(front, top);
}

// 0x801F5054
void radSoundStreamPlayer::GetOrientation(radSoundVector* front, radSoundVector* top) {
    m_xVoice->GetOrientation(front, top);
}

// 0x801F5084
void radSoundStreamPlayer::SetMinMaxDistance(float min, float max) {
    m_xVoice->SetMinMaxDistance(min, max);
}

// 0x801F50B4
void radSoundStreamPlayer::GetMinMaxDistance(float* min, float* max) {
    m_xVoice->GetMinMaxDistance(min, max);
}

// 0x801F50E4
void radSoundStreamPlayer::SetConeOutsideVolume(float volume) {
    m_xVoice->SetConeOutsideVolume(volume);
}

// 0x801F5114
float radSoundStreamPlayer::GetConeOutsideVolume() {
    return m_xVoice->GetConeOutsideVolume();
}

// 0x801F5144
void radSoundStreamPlayer::SetConeAngles(float inside, float outside) {
    m_xVoice->SetConeAngles(inside, outside);
}

// 0x801F5174
void radSoundStreamPlayer::GetConeAngles(float* inside, float* outside) {
    m_xVoice->GetConeAngles(inside, outside);
}

// 0x801F51A4
int radSoundStreamPlayer::fn_801F51A4() {
    return 0;
}

// 0x801F51AC
IRadSoundStreamPlayer* fn_801F51AC(radMemoryAllocator allocator) {
    return new (allocator) radSoundStreamPlayer(allocator);
}

// @rename 0x801F51F0 @4@Release__20radSoundStreamPlayerFv
// @rename 0x801F51F8 @4@AddRef__20radSoundStreamPlayerFv
// @rename 0x801F5200 @4@OnBufferLoadComplete__20radSoundStreamPlayerFv
// @rename 0x801F5208 @8@Release__20radSoundStreamPlayerFv
// @rename 0x801F5210 @8@AddRef__20radSoundStreamPlayerFv
// @rename 0x801F5218 @8@OnBufferClearComplete__20radSoundStreamPlayerFv
// @rename 0x801F5220 @12@OnTimerDone__20radSoundStreamPlayerFUiPv
// @rename 0x801F5228 @16@Release__20radSoundStreamPlayerFv
// @rename 0x801F5230 @16@AddRef__20radSoundStreamPlayerFv
// @rename 0x801F5238 @16@OnFileOperationsComplete__20radSoundStreamPlayerFPv
// @rename 0x801F5240 @28@__dt__20radSoundStreamPlayerFv
// @data 0x802A9B48 s_pLinkedClassHead__38radLinkedClass<20radSoundStreamPlayer>
