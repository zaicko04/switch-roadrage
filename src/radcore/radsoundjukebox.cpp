// UNIT-NOTE: radcore/radsoundjukebox.cpp: .text 0x801EA8D0-0x801EB4F8, .data 0x802668D0-0x80266A50,
// .sdata 0x802A8640-0x802A8670 ("SetTrim", type_info).
#include "radcore/radsoundutil.h"
#include "radcore/radsoundstreamplayer.h" // IRadSoundStreamPlayer, fn_801F51AC

class radSoundJukeBox : public IRadSoundJukeBox, public IRadTimerCallback, public radRefCount {
public:
    radSoundJukeBox();
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData);
    virtual ~radSoundJukeBox();

    virtual void AddRef();
    virtual void Release();
    virtual void SetCacheSize(unsigned int size);
    virtual unsigned int GetCacheSize();
    virtual void SetBufferSize(unsigned int frames);
    virtual unsigned int GetBufferSize();
    virtual void SetTrim(float trim);
    virtual float GetTrim();
    virtual void SetFadeTime(unsigned int milliseconds);
    virtual unsigned int GetFadeTime();
    virtual void SetPlayList(IRadSoundPlayList* playList);
    virtual IRadSoundPlayList* GetPlayList();
    virtual void Play();
    virtual void Stop();
    virtual const char* GetFileName();

    // Loads the play list's next item into the stream player.
    void QueueNextItem() {
        m_xCurrentItem = 0;
        if (m_xPlayList != 0) {
            m_xCurrentItem = m_xPlayList->GetNext();
        }
        if (m_xCurrentItem != 0) {
            m_xStreamPlayer.Get()->SetVolume(m_trim * m_xCurrentItem->GetTrim());
            if (m_cacheSize == 0) {
                m_xStreamPlayer.Get()->SetFile(m_xCurrentItem->GetFileName());
            } else {
                ref<IRadFile> xFile;
                radMemoryAllocator allocator = m_thisAllocator;
                fn_801DA96C(&xFile, m_xCurrentItem->GetFileName(), 0, 0, 2, m_cacheSize,
                            allocator, 1);
                m_xStreamPlayer.Get()->SetDataSource(xFile);
            }
        } else {
            m_xStreamPlayer->SetFile(0);
        }
    }

    static void FadeCallback(void* userData, int state);
    static void StreamCallback(void* userData, int event);

    bool m_playing;                            // 0x14
    bool m_playListChanged;                    // 0x15
    float m_trim;                              // 0x18
    unsigned int m_cacheSize;                  // 0x1C
    ref<IRadSoundStreamPlayer> m_xStreamPlayer; // 0x20
    ref<IRadSoundFade> m_xFade;                // 0x24
    ref<IRadSoundPlayList> m_xPlayList;        // 0x28
    ref<IRadSoundPlayListItem> m_xCurrentItem; // 0x2C
    ref<IRadTimer> m_xTimer;                   // 0x30
};

// 0x801EA8D0
radSoundJukeBox::radSoundJukeBox()
    : radRefCount(0), m_playing(false), m_playListChanged(false), m_trim(1.0f), m_cacheSize(0),
      m_xStreamPlayer(fn_801F51AC(m_thisAllocator)), m_xFade(radSoundFadeCreate(m_thisAllocator)) {
    fn_801F799C()->GetRootTimerList()->CreateTimer(&m_xTimer, 500, this, 0, true, 0);
    m_xStreamPlayer.Get()->RegisterEventCallback(StreamCallback, this);
    m_xFade->RegisterCallback(FadeCallback, this);
    m_xFade.Get()->AddObject(m_xStreamPlayer, "SetTrim");
}

// 0x801EAA94
radSoundJukeBox::~radSoundJukeBox() {
    m_xFade.Get()->RemoveObject(m_xStreamPlayer, "SetTrim");
    m_xFade->UnregisterCallback(FadeCallback, this);
    m_xStreamPlayer.Get()->UnregisterEventCallback(StreamCallback, this);
}

// 0x801EAC60
void radSoundJukeBox::SetCacheSize(unsigned int size) {
    m_cacheSize = size;
}

// 0x801EAC68
unsigned int radSoundJukeBox::GetCacheSize() {
    return m_cacheSize;
}

// 0x801EAC70
void radSoundJukeBox::SetBufferSize(unsigned int frames) {
    m_xStreamPlayer->SetBufferSize(frames);
}

// 0x801EACA0
unsigned int radSoundJukeBox::GetBufferSize() {
    return m_xStreamPlayer->GetBufferSize();
}

// 0x801EACD0
void radSoundJukeBox::SetTrim(float trim) {
    if (trim != m_trim) {
        m_trim = trim;
        if (m_xCurrentItem != 0) {
            m_xStreamPlayer->SetVolume(m_trim * m_xCurrentItem->GetTrim());
        }
    }
}

// 0x801EAD44
float radSoundJukeBox::GetTrim() {
    return m_trim;
}

// 0x801EAD4C
void radSoundJukeBox::SetFadeTime(unsigned int milliseconds) {
    m_xFade->SetFadeTime(milliseconds);
}

// 0x801EAD7C
unsigned int radSoundJukeBox::GetFadeTime() {
    return m_xFade->GetFadeTime();
}

// 0x801EADAC
void radSoundJukeBox::SetPlayList(IRadSoundPlayList* playList) {
    if (m_xPlayList != playList) {
        m_xPlayList = playList;
        m_playListChanged = true;
        if (m_xFade->GetState() == radSoundFadeState_Min) {
            FadeCallback(this, radSoundFadeState_Min);
        } else {
            m_xFade->Fade(false);
        }
    }
}

// 0x801EAE6C
IRadSoundPlayList* radSoundJukeBox::GetPlayList() {
    return m_xPlayList;
}

// 0x801EAE74
void radSoundJukeBox::Play() {
    if (!m_playing) {
        m_playing = true;
        if (m_xFade.Get()->GetState() == radSoundFadeState_Min) {
            FadeCallback(this, radSoundFadeState_Min);
        } else {
            m_xFade->Fade(false);
        }
    }
}

// 0x801EAEF4
void radSoundJukeBox::Stop() {
    if (m_playing == true) {
        m_playing = false;
        if (m_xFade.Get()->GetState() == radSoundFadeState_Min) {
            FadeCallback(this, radSoundFadeState_Min);
        } else {
            m_xFade->Fade(false);
        }
    }
}

// 0x801EAF74
// NONMATCHING: regalloc only (stream player temp r29/r30 swapped with the allocator)
void radSoundJukeBox::FadeCallback(void* userData, int state) {
    radSoundJukeBox* self = (radSoundJukeBox*)userData;
    if (state == radSoundFadeState_Min) {
        if (self->m_playing == true) {
            if (self->m_playListChanged) {
                self->QueueNextItem();
            }
            self->m_xFade.Get()->Fade(true);
            self->m_xStreamPlayer->Play(false);
            if (self->m_xStreamPlayer->GetState() == radSoundStreamPlayerState_NoSource) {
                self->m_playing = false;
            }
        } else {
            self->m_xStreamPlayer->Stop();
        }
    }
}

// @rename 0x801EB174 __as__28ref<21IRadSoundPlayListItem>FP21IRadSoundPlayListItem

// 0x801EB1E8
// NONMATCHING: regalloc only (stream player temp r29/r30 swapped with the allocator)
void radSoundJukeBox::StreamCallback(void* userData, int event) {
    radSoundJukeBox* self = (radSoundJukeBox*)userData;
    if (event == 0 && self->m_playing == true) {
        self->QueueNextItem();
        self->m_xStreamPlayer->Play(false);
        if (self->m_xStreamPlayer->GetState() == radSoundStreamPlayerState_NoSource) {
            self->m_playing = false;
        }
    }
}

// 0x801EB3AC
const char* radSoundJukeBox::GetFileName() {
    return m_xStreamPlayer->GetFileName();
}

// 0x801EB3DC
void radSoundJukeBox::OnTimerDone(unsigned int elapsedTime, void* userData) {
    if (m_xCurrentItem != 0 && m_xStreamPlayer != 0) {
        m_xStreamPlayer->SetVolume(m_trim * m_xCurrentItem->GetTrim());
    }
}

// 0x801EB448
IRadSoundJukeBox* radSoundJukeBoxCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundJukeBox();
}

// 0x801EB47C
void radSoundJukeBox::AddRef() {
    radRefCount::AddRef();
}

// 0x801EB48C
void radSoundJukeBox::Release() {
    radRefCount::Release();
}

// @rename 0x801EB4E8 @4@OnTimerDone__15radSoundJukeBoxFUiPv
// @rename 0x801EB4F0 @8@__dt__15radSoundJukeBoxFv
