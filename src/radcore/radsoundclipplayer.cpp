// UNIT-NOTE: radcore/radsoundclipplayer.cpp: .text 0x801F17A4-0x801F2C18, .data 0x80267CE0-0x80268100.
#include "radcore/radsoundclip.h"

// 0x801F17A4
radSoundClipPlayer::radSoundClipPlayer(radMemoryAllocator allocator)
    : radRefCount(0), m_state(radSoundClipPlayerState_NoClip), m_holding(false), m_trim(1.0f) {
    fn_801F799C()->AddRef();
    radMemoryAllocator a = m_thisAllocator;
    radObjectListCreate(&m_xCallbacks.m_p, a);
    m_xVoice = fn_801F9694(m_thisAllocator);
    fn_801F799C()->GetRootTimerList()->CreateTimer(&m_xTimer, 1, this, 0, false, 0);
}

// 0x801F1930
radSoundClipPlayer::~radSoundClipPlayer() {
    if (m_xClip != 0) {
        m_xClip->UnregisterStateChangeCallback(ClipCallback, this);
    }
    fn_801F799C()->Release();
}

// 0x801F1AB0
void radSoundClipPlayer::SetPriority(unsigned int priority) {
    m_xVoice->SetPriority(priority);
}

// 0x801F1AE0
unsigned int radSoundClipPlayer::GetPriority() {
    return m_xVoice->GetPriority();
}

// 0x801F1B10
void radSoundClipPlayer::SetClip(IRadSoundClip* clip) {
    AddRef();
    StopVoice();
    SetState(radSoundClipPlayerState_Stopped);
    m_xVoice.Get()->SetBuffer(0);
    if (m_xClip != 0) {
        m_xClip->UnregisterStateChangeCallback(ClipCallback, this);
    }
    m_xClip = dynamic_cast<radSoundClip*>(clip);
    if (m_xClip != 0) {
        m_xClip->RegisterStateChangeCallback(ClipCallback, this);
        if (m_xClip->GetState() == radSoundClipState_Ready) {
            OnClipReady();
            SetState(radSoundClipPlayerState_Stopped);
        } else {
            SetState(radSoundClipPlayerState_ClipLoading);
        }
    } else {
        SetState(radSoundClipPlayerState_NoClip);
    }
    Release();
}

// 0x801F1C8C
void radSoundClipPlayer::Release() {
    radRefCount::Release();
}

// 0x801F1CE8
void radSoundClipPlayer::AddRef() {
    radRefCount::AddRef();
}

// 0x801F1CF8
IRadSoundClip* radSoundClipPlayer::GetClip() {
    return m_xClip;
}

// 0x801F1D00
bool radSoundClipPlayer::IsPlaying() {
    return m_state == radSoundClipPlayerState_Playing || m_state == radSoundClipPlayerState_QueuedPlay;
}

// 0x801F1D20
void radSoundClipPlayer::Play(bool hold) {
    if (m_state == radSoundClipPlayerState_Stopped ||
        m_state == radSoundClipPlayerState_ClipLoading ||
        m_state == radSoundClipPlayerState_QueuedPlay) {
        if (hold == true && !m_holding) {
            m_holding = true;
            AddRef();
        } else if (hold == false && m_holding == true) {
            m_holding = false;
            Release();
        }
        if (m_state == radSoundClipPlayerState_Stopped) {
            StartVoice();
            SetState(radSoundClipPlayerState_Playing);
        } else if (m_state == radSoundClipPlayerState_ClipLoading) {
            SetState(radSoundClipPlayerState_QueuedPlay);
        }
    }
}

// 0x801F1E00
void radSoundClipPlayer::Stop() {
    if (m_state == radSoundClipPlayerState_Playing) {
        StopVoice();
        SetState(radSoundClipPlayerState_Stopped);
    } else if (m_state == radSoundClipPlayerState_QueuedPlay) {
        SetState(radSoundClipPlayerState_ClipLoading);
    }
    if (m_holding == true) {
        m_holding = false;
        Release();
    }
}

// 0x801F1E88
void radSoundClipPlayer::SetPositional(bool positional) {
    m_xVoice->SetPositional(positional);
}

// 0x801F1EB8
bool radSoundClipPlayer::GetPositional() {
    return m_xVoice->GetPositional();
}

// 0x801F1EE8
void radSoundClipPlayer::SetState(radSoundClipPlayerState state) {
    if (state != m_state) {
        m_state = state;
        AddRef();
        ref<IRadWeakCallbackWrapper> xWrapper;
        for (unsigned int i = 0; i < m_xCallbacks.Get()->GetSize(); i++) {
            xWrapper = (IRadWeakCallbackWrapper*)m_xCallbacks.Get()->GetAt(i);
            ((radSoundClipPlayerCallback)xWrapper->GetWeakCallback())(xWrapper->GetUserData(),
                                                                     state);
            xWrapper = 0;
        }
        Release();
    }
}

// 0x801F2090
radSoundClipPlayerState radSoundClipPlayer::GetState() {
    return m_state;
}

// 0x801F2098
// NONMATCHING: stack slots only (wrapper ref at 0x24, original 0x20)
void radSoundClipPlayer::RegisterStateChangeCallback(radSoundClipPlayerCallback callback,
                                                     void* userData) {
    ref<IRadWeakCallbackWrapper> xWrapper;
    radWeakCallbackWrapperCreate(&xWrapper, 0);
    xWrapper.Get()->SetWeakCallback((void*)callback);
    xWrapper->SetUserData(userData);
    m_xCallbacks->AddObject(xWrapper);
}

// 0x801F2148
void radSoundClipPlayer::UnregisterStateChangeCallback(radSoundClipPlayerCallback callback,
                                                       void* userData) {
    IRadWeakCallbackWrapper* wrapper;
    for (unsigned int i = 0; i < m_xCallbacks.Get()->GetSize(); i++) {
        wrapper = (IRadWeakCallbackWrapper*)m_xCallbacks->GetAt(i);
        if (wrapper->GetWeakCallback() == (void*)callback && wrapper->GetUserData() == userData) {
            m_xCallbacks->RemoveObject(wrapper);
            return;
        }
    }
}

// 0x801F220C
void radSoundClipPlayer::SetMuted(bool muted) {
    m_xVoice->SetMuted(muted);
}

// 0x801F223C
bool radSoundClipPlayer::GetMuted() {
    return m_xVoice->GetMuted();
}

// 0x801F226C
void radSoundClipPlayer::SetVolume(float volume) {
    m_xVoice->SetVolume(volume);
}

// 0x801F229C
float radSoundClipPlayer::GetVolume() {
    return m_xVoice->GetVolume();
}

// 0x801F22CC
void radSoundClipPlayer::SetTrim(float trim) {
    if (m_trim != trim) {
        m_trim = trim;
        if (m_xClip != 0) {
            m_xVoice->SetTrim(m_trim * m_xClip->GetTrim());
        }
    }
}

// 0x801F2340
float radSoundClipPlayer::GetTrim() {
    return m_trim;
}

// 0x801F2348
void radSoundClipPlayer::StartVoice() {
    m_xVoice.Get()->Play();
    m_xTimer->Start();
}

// 0x801F2398
void radSoundClipPlayer::StopVoice() {
    m_xTimer.Get()->Stop();
    m_xVoice->Stop();
    m_xVoice->SetPlaybackPosition(0);
}

// 0x801F2400
// NONMATCHING: stack slots only (inlined SetState wrapper ref at 0x40, original 0x48)
void radSoundClipPlayer::OnClipReady() {
    m_xVoice.Get()->SetBuffer(m_xClip->GetBuffer());
    m_xVoice.Get()->SetTrim(m_trim * m_xClip->GetTrim());
    if (m_state == radSoundClipPlayerState_QueuedPlay) {
        StartVoice();
        SetState(radSoundClipPlayerState_Playing);
    } else {
        SetState(radSoundClipPlayerState_Stopped);
    }
}

// 0x801F26C0
void radSoundClipPlayer::OnTimerDone(unsigned int elapsedTime, void* userData) {
    if (!m_xVoice->IsHardwarePlaying()) {
        Stop();
    }
}

// 0x801F2718
void radSoundClipPlayer::ClipCallback(void* userData, int state) {
    radSoundClipPlayer* self = (radSoundClipPlayer*)userData;
    if (state == radSoundClipState_Ready) {
        self->OnClipReady();
    }
}

// 0x801F27FC
void radSoundClipPlayer::SetPitch(float pitch) {
    m_xVoice->SetPitch(pitch);
}

// 0x801F282C
float radSoundClipPlayer::GetPitch() {
    return m_xVoice->GetPitch();
}

// 0x801F285C
void radSoundClipPlayer::SetPan(float pan) {
    m_xVoice->SetPan(pan);
}

// 0x801F288C
float radSoundClipPlayer::GetPan() {
    return m_xVoice->GetPan();
}

// 0x801F28BC
void radSoundClipPlayer::SetAuxMode(unsigned int aux, int mode) {
    m_xVoice->SetAuxMode(aux, mode);
}

// 0x801F28EC
int radSoundClipPlayer::GetAuxMode(unsigned int aux) {
    return m_xVoice->GetAuxMode(aux);
}

// 0x801F291C
void radSoundClipPlayer::SetAuxGain(unsigned int aux, float gain) {
    m_xVoice->SetAuxGain(aux, gain);
}

// 0x801F294C
float radSoundClipPlayer::GetAuxGain(unsigned int aux) {
    return m_xVoice->GetAuxGain(aux);
}

// 0x801F297C
void radSoundClipPlayer::SetPosition(const radSoundVector& position) {
    m_xVoice->SetPosition(position);
}

// 0x801F29AC
void radSoundClipPlayer::GetPosition(radSoundVector* position) {
    m_xVoice->GetPosition(position);
}

// 0x801F29DC
void radSoundClipPlayer::SetVelocity(const radSoundVector& velocity) {
    m_xVoice->SetVelocity(velocity);
}

// 0x801F2A0C
void radSoundClipPlayer::GetVelocity(radSoundVector* velocity) {
    m_xVoice->GetVelocity(velocity);
}

// 0x801F2A3C
void radSoundClipPlayer::SetOrientation(const radSoundVector& front, const radSoundVector& top) {
    // The original calls the voice's GetOrientation (slot 0x88), not SetOrientation.
    m_xVoice->GetOrientation(const_cast<radSoundVector*>(&front),
                             const_cast<radSoundVector*>(&top));
}

// 0x801F2A6C
void radSoundClipPlayer::GetOrientation(radSoundVector* front, radSoundVector* top) {
    m_xVoice->GetOrientation(front, top);
}

// 0x801F2A9C
void radSoundClipPlayer::SetMinMaxDistance(float min, float max) {
    m_xVoice->SetMinMaxDistance(min, max);
}

// 0x801F2ACC
void radSoundClipPlayer::GetMinMaxDistance(float* min, float* max) {
    m_xVoice->GetMinMaxDistance(min, max);
}

// 0x801F2AFC
void radSoundClipPlayer::SetConeOutsideVolume(float volume) {
    m_xVoice->SetConeOutsideVolume(volume);
}

// 0x801F2B2C
float radSoundClipPlayer::GetConeOutsideVolume() {
    return m_xVoice->GetConeOutsideVolume();
}

// 0x801F2B5C
void radSoundClipPlayer::SetConeAngles(float inside, float outside) {
    m_xVoice->SetConeAngles(inside, outside);
}

// 0x801F2B8C
void radSoundClipPlayer::GetConeAngles(float* inside, float* outside) {
    m_xVoice->GetConeAngles(inside, outside);
}

// 0x801F2BBC
unsigned int radSoundClipPlayer::GetPlaybackTime() {
    return 0;
}

// 0x801F2BC4
IRadSoundClipPlayer* fn_801F2BC4(radMemoryAllocator allocator) {
    return new (allocator) radSoundClipPlayer(allocator);
}

// @rename 0x801F2C08 @4@OnTimerDone__18radSoundClipPlayerFUiPv
// @rename 0x801F2C10 @8@__dt__18radSoundClipPlayerFv
