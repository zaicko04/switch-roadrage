// UNIT-NOTE: the PlayList TU is .text 0x8006A870-0x8006B9D8, .data 0x8020E624-0x8020E7B8,
// .sdata "Track"/"*" (0x802A1FD0-0x802A1FDC), .sbss 0x802A9040. The provisional unit
// game/PlayList.cpp also covers 0x8006B9D8-0x8006BABC (fn_8006B9D8 = the ragePlayList factory,
// fn_8006BA1C = ragePlayList's ctor), which belong to the ragePlayList TU.
#include "game/PlayList.h"
#include "game/DialogQueue.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int sprintf(char* dst, const char* format, ...);

// TODO(header): GlobalSound
// GlobalSound::ClearMusicCallback really takes the callback to remove (GlobalSound.h declares
// it without parameters).
extern "C" void ClearMusicCallback__11GlobalSoundFv(GlobalSound* globalSound, MusicCallback* callback);
// end TODO(header)

PlayList* PlayList::s_instance;

// @rename 0x8006B998 @4@Release__8PlayListFv
// @rename 0x8006B9A0 @4@AddRef__8PlayListFv
// @rename 0x8006B9A8 @4@OnLoadQueueComplete__8PlayListFv
// @rename 0x8006B9B0 @8@UnduckVolume__8PlayListFv
// @rename 0x8006B9B8 @8@DuckVolume__8PlayListFv
// @rename 0x8006B9C0 @12@vf10__8PlayListFv
// @rename 0x8006B9C8 @12@vf0C__8PlayListFv
// @rename 0x8006B9D0 @12@vf08__8PlayListFv

// 0x8006A870
PlayList::PlayList(radMemoryAllocator allocator)
    : m_allocator(allocator),
      m_pendingCount(0),
      m_track(0),
      m_globalSoundReady(false),
      m_ducked(false),
      m_ducker(0),
      m_scriptPending(false),
      m_fadeCallback(0),
      m_globalSound(0),
      m_state(STATE_STOPPED),
      m_nameSpace(0),
      m_unk4C(0),
      m_playList(0),
      m_unk5C(false),
      m_refCount(1),
      m_loaded(false),
      m_unk68(0),
      m_unk6C(0),
      m_volume(127) {
    m_song[0] = '\0';
    m_name[0] = '\0';
    m_system = fn_801F799C();
    m_system->AddRef();
    for (unsigned int i = 0; i < 4; i++) {
        m_pending[i] = 0;
    }
    GlobalSound::GetInstance(&m_globalSound, this, m_allocator);
}

// 0x8006A9A0
PlayList::~PlayList() {
    if (m_scriptLoader) {
        m_scriptLoader->Release();
        m_scriptLoader = 0;
    }
    Stop();
    NotifyFadeDone();
    if (m_ducker) {
        if (m_ducked) {
            UnduckVolume();
        }
        m_ducker->RemoveDuckCallback(this);
        m_ducker->Release();
        m_ducker = 0;
    }
    ReleaseScript();
    m_globalSound->Release();
    m_globalSound = 0;
    m_system->Release();
    m_system = 0;
    s_instance = 0;
}

// 0x8006AAEC
void PlayList::AddRef() {
    m_refCount++;
}

// 0x8006AAFC
void PlayList::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x8006AB4C
void PlayList::NotifyFadeDone() {
    if (m_fadeCallback) {
        m_fadeCallback->OnFadeDone();
        m_fadeCallback = 0;
    }
}

// 0x8006AB98
void PlayList::ReleaseScript() {
    if (m_playList) {
        m_playList->Release();
        m_playList = 0;
    }
    if (m_nameSpace) {
        m_nameSpace->Release();
        m_nameSpace = 0;
        ClearMusicCallback__11GlobalSoundFv(m_globalSound, this);
    }
}

// 0x8006AC20
const char* PlayList::GetTrackName() {
    const char* name = "Track";
    if (m_playList) {
        const char* current = m_playList->GetCurrentName();
        if (current) {
            name = current;
        }
    }
    return name;
}

// 0x8006AC74
void PlayList::UnduckVolume() {
    if (m_ducked) {
        m_globalSound->fn_80064310(true);
        m_ducked = false;
    }
}

// 0x8006ACBC
void PlayList::DuckVolume() {
    if (m_state == STATE_PLAYING && !m_ducked) {
        m_ducked = true;
        m_globalSound->fn_80064310(false);
    }
}

// 0x8006AD04
void PlayList::fn_slot0() {
    m_globalSoundReady = true;
    if (m_globalSound && m_scriptPending) {
        LoadScript();
    }
}

// 0x8006AD44
void PlayList::vf10() {
    Stop();
}

// 0x8006AD64
void PlayList::vf08() {
    if (m_state == STATE_READY) {
        SetVolume(m_volume);
        Play();
    }
}

// 0x8006ADAC
void PlayList::vf0C() {
    if (m_state == STATE_PLAYING) {
        if (m_unk4C) {
            m_unk4C->OnFadeDone();
            m_unk4C = 0;
        } else {
            Next();
            Play();
        }
    }
}

// 0x8006AE18
void PlayList::OnLoadQueueComplete() {
    m_scriptLoader->Run("*", "*");
    m_scriptLoader->Release();
    m_scriptLoader = 0;
    m_playList = (IRagePlayList*)m_nameSpace->GetInstance("PlayList");
    m_playList->AddRef();
    m_loaded = true;
    IRefCount* volume = 0;
    m_globalSound->fn_80063DF0(&volume);
    if (volume) {
        m_playList->SetVolumeTarget((IRagePlayListVolume*)volume);
        volume->Release();
    }
    SelectTrack(m_track);
    m_globalSound->fn_800644CC((IRefCount*)m_song);
    for (unsigned int i = 0; i < m_pendingCount; i++) {
        SoundClassCallback* callback = m_pending[i];
        if (callback) {
            callback->OnSoundClassLoaded();
            m_pending[i] = 0;
        }
    }
    DialogQueue::GetInstance(&m_ducker, m_allocator);
    m_ducker->AddDuckCallback(this);
    m_system->RemoveFromLoadQueue(this);
}

// 0x8006AFB8
void PlayList::Pause() {
    switch (m_state) {
    case STATE_STOPPED:
    case STATE_READY:
        m_state = STATE_PAUSED;
        break;
    case STATE_PLAYING:
        m_globalSound->fn_80064584();
        m_state = STATE_PAUSED;
        break;
    case STATE_PAUSED:
        break;
    case STATE_FADING:
        m_globalSound->fn_80064584();
        NotifyFadeDone();
        m_state = STATE_STOPPED;
        break;
    }
}

// 0x8006B064
void PlayList::Play() {
    switch (m_state) {
    case STATE_STOPPED:
    case STATE_READY:
        Stop();
        m_globalSound->fn_800644CC((IRefCount*)m_song);
        m_globalSound->fn_80064530();
        m_state = STATE_PLAYING;
        break;
    case STATE_PAUSED:
        m_globalSound->fn_80064530();
        m_state = STATE_PLAYING;
        break;
    case STATE_PLAYING:
    case STATE_FADING:
        break;
    }
}

// 0x8006B0EC
void PlayList::LoadScript() {
    char fileName[256];
    m_scriptPending = false;
    m_globalSound->SetMusicCallback(this);
    const char* format = "sound\\scripts\\%s.spt";
    sprintf(fileName, format, m_name);
    m_globalSound->fn_80064098(&m_nameSpace, m_name, &m_scriptLoader, fileName, LoadCallback, this);
}

// 0x8006B170
void PlayList::Stop() {
    switch (m_state) {
    case STATE_PLAYING:
        Pause();
        m_state = STATE_STOPPED;
        break;
    case STATE_PAUSED:
        m_state = STATE_STOPPED;
        break;
    case STATE_FADING:
        Pause();
        NotifyFadeDone();
        m_state = STATE_STOPPED;
        break;
    }
}

// 0x8006B304
void PlayList::LoadCallback(void* userData) {
    PlayList* playList = (PlayList*)userData;
    playList->m_system->AddToLoadQueue(playList);
}

// 0x8006B344
void PlayList::SetPlayList(const char* name, SoundClassCallback* callback) {
    if (m_unk6C == 0 && strcmp(m_name, name) == 0) {
        callback->OnSoundClassLoaded();
    } else {
        m_unk6C = 0;
        m_scriptPending = true;
        strcpy(m_name, name);
        if (m_loaded) {
            callback->OnSoundClassLoaded();
        } else {
            m_pending[m_pendingCount] = callback;
            m_pendingCount++;
        }
        if (m_globalSoundReady) {
            LoadScript();
        }
    }
}

// 0x8006B480
void PlayList::SelectTrack(int track) {
    if (track >= 0) {
        m_track = track;
        if (m_playList) {
            strcpy(m_song, m_playList->Select(m_track));
        }
    }
}

// 0x8006B4E0
void PlayList::SetVolume(unsigned int volume) {
    if (volume > 127) {
        volume = 127;
    }
    m_volume = volume;
    m_globalSound->SetMusicVolume(m_volume);
}

// 0x8006B51C
void PlayList::Next() {
    strcpy(m_song, m_playList->Next());
    switch (m_state) {
    case STATE_PLAYING:
        Stop();
        Play();
        break;
    case STATE_PAUSED:
        Stop();
        break;
    case STATE_FADING:
        break;
    }
}

// 0x8006B6D4
void PlayList::Prev() {
    strcpy(m_song, m_playList->Prev());
    switch (m_state) {
    case STATE_PLAYING:
        Stop();
        Play();
        break;
    case STATE_PAUSED:
        Stop();
        break;
    case STATE_FADING:
        break;
    }
}

// 0x8006B88C
void PlayList::FadeOut(PlayListFadeCallback* callback, float ms) {
    switch (m_state) {
    case STATE_STOPPED:
    case STATE_READY:
    case STATE_PAUSED:
        if (callback) {
            callback->OnFadeDone();
        }
        break;
    case STATE_PLAYING:
        m_fadeCallback = callback;
        m_globalSound->fn_800645BC();
        m_state = STATE_FADING;
        break;
    case STATE_FADING:
        break;
    }
}

// 0x8006B910
void PlayList::GetInstance(PlayList** out, radMemoryAllocator allocator) {
    if (s_instance == 0) {
        s_instance = new PlayList(allocator);
        *out = s_instance;
    } else {
        *out = s_instance;
        s_instance->AddRef();
    }
}

// @stripped
void PlayList::fn_stripped_LoadInGame() {
    m_globalSound->fn_80064098(&m_nameSpace, m_name, &m_scriptLoader, "scripts\\plingame.spt",
                               LoadCallback, this);
}
