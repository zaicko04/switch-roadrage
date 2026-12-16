// LevelSound TU: .text 0x80065518-0x80066D24, .data 0x8020E0E8-0x8020E2B8,
// .sdata 0x802A1F18-0x802A1F60, .sdata2 0x802AA2F0-0x802AA2F8 (no __sinit).
#include "game/GlobalSound.h"
#include "game/PlayerManager.h"
#include "game/LevelSound.h"
#include "game/DialogQueue.h"

// TODO(header): radcore sound system functions (shared with GlobalSound.cpp)
extern "C" IRefCount* fn_8006A81C(radMemoryAllocator allocator); // soundPlayer
// end TODO(header)


// TODO(header): MSL string / stdio
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int sprintf(char* dst, const char* format, ...);
// end TODO(header)

static LevelSound* lbl_802A9030;

// 0x80065518
LevelSound::LevelSound(const char* name, LevelSoundCallback* callback, radMemoryAllocator allocator)
    : m_allocator(allocator),
      m_numCallbacks(0),
      m_dialogPlaying(false),
      m_streamState(0),
      m_scriptRequested(false),
      m_unk2D(false),
      m_library(0),
      m_streamLibrary(0),
      m_streamCallback(0),
      m_streamPlayer(0),
      m_globalSound(0),
      m_nameSpace(0),
      m_scriptLoader(0),
      m_refCount(1),
      m_loaded(false),
      m_queueComplete(false) {
    strcpy(m_name, name);
    m_system = fn_801F799C();
    m_system->AddRef();
    for (unsigned int i = 0; i < 4; i++) {
        m_callbacks[i] = 0;
    }
    AddCallback(callback);
    PlayerManager::fn_8006785C(&m_playerManager, m_allocator);
    GlobalSound::GetInstanceNoInline(&m_globalSound, this, m_allocator);
    DialogQueue::GetInstance(&m_dialogQueue, m_allocator);
    if (m_scriptRequested) {
        LoadScript();
    }
    if (strcmp(name, "frontend") == 0) {
        const char* library = "sound\\soundfx\\frontend\\frontend.rcf";
        const char* streamLibrary = "sound\\soundfx\\FEStream\\festream.rcf";
        fn_801DA9AC(&m_library, library, 0, 0, 0);
        fn_801DA9AC(&m_streamLibrary, streamLibrary, 0, 0, 0);
        m_library->WaitForCompletion();
        m_streamLibrary->WaitForCompletion();
    } else if (strcmp(name, "ingame") == 0) {
        const char* library = "sound\\soundfx\\ingame\\ingame.rcf";
        const char* streamLibrary = "sound\\soundfx\\ingame\\car.rcf";
        fn_801DA9AC(&m_library, library, 0, 0, 0);
        fn_801DA9AC(&m_streamLibrary, streamLibrary, 0, 0, 0);
        m_library->WaitForCompletion();
        m_streamLibrary->WaitForCompletion();
    }
}

// 0x80065748
LevelSound::~LevelSound() {
    StopStream();
    if (m_nameSpace) {
        m_nameSpace->Release();
        m_nameSpace = 0;
    }
    if (m_library) {
        m_library->Release();
        m_library = 0;
    }
    if (m_streamLibrary) {
        m_streamLibrary->Release();
        m_streamLibrary = 0;
    }
    m_dialogQueue->Release();
    m_dialogQueue = 0;
    m_globalSound->Release();
    m_globalSound = 0;
    m_playerManager->Release();
    m_playerManager = 0;
    m_system->Release();
    m_system = 0;
    lbl_802A9030 = 0;
}

// 0x80065894
void LevelSound::AddRef() {
    m_refCount++;
}

// 0x800658A4
void LevelSound::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

#ifdef PORT
// For TUs that reach the LevelSound singleton through a stand-in shaped after the CodeWarrior
// vtable (CGuiScreenCredits / CGuiScreenHighScores call slot 0x3C = Release); GCC's layout differs.
extern "C" void port_LevelSound_Release(void* sound) {
    ((LevelSound*)sound)->Release();
}
#endif

// 0x800658F4
void LevelSound::AddCallback(LevelSoundCallback* callback) {
    if (m_queueComplete) {
        callback->OnLevelSoundLoaded();
    } else {
        m_callbacks[m_numCallbacks] = callback;
        m_numCallbacks++;
    }
}

// 0x80065950
bool LevelSound::fn_80065950(void* source, const char* name) {
    if (source) {
        IRadSoundObject* obj = 0;
        bool found = Find(name, &obj);
        if (found) {
            obj->SetSource(source);
            obj->Release();
        }
        return found;
    }
    return false;
}

// 0x800659DC
void LevelSound::CreateSoundPlayer(IRefCount** out) {
    IRefCount* player = fn_8006A81C(m_allocator);
    player->AddRef();
    *out = player;
}

// 0x80065A2C
void LevelSound::OnStreamEvent(int event) {
    if (m_streamCallback) {
        switch (event) {
        case 3:
        case 4:
            if (m_streamState == 1) {
                m_streamState = 2;
                m_streamCallback->OnStreamPlaying();
                if (m_dialogPlaying) {
                    m_dialogQueue->DuckVolume();
                }
            }
            break;
        case 0:
            switch (m_streamState) {
            case 0:
                m_streamState = 1;
                m_streamCallback->OnStreamQueued(true);
                break;
            case 2:
                m_streamState = 3;
                m_streamCallback->OnStreamDone();
                m_streamCallback = 0;
                fn_80065C6C();
                break;
            }
            break;
        case 5:
            switch (m_streamState) {
            case 0:
                m_streamState = 1;
                m_streamCallback->OnStreamQueued(false);
                break;
            case 2:
                m_streamState = 3;
                m_streamCallback->OnStreamDone();
                m_streamCallback = 0;
                if (m_dialogPlaying) {
                    fn_80065C6C();
                }
                break;
            }
            break;
        }
    }
}

// 0x80065BC0
void LevelSound::StreamEventCallback(void* userData, int event) {
    ((LevelSound*)userData)->OnStreamEvent(event);
}

// 0x80065BE0
void LevelSound::StopStream() {
    if (m_streamPlayer) {
        m_streamPlayer->Stop();
        m_streamState = 0;
        m_streamPlayer->ClearEventCallback(StreamEventCallback);
        m_streamCallback = 0;
        m_streamPlayer->Release();
        m_streamPlayer = 0;
    }
}

// 0x80065C6C
void LevelSound::fn_80065C6C() {
    if (m_dialogPlaying) {
        m_dialogQueue->UnduckVolume();
        m_dialogPlaying = false;
    }
}

// 0x80065CB0
bool LevelSound::FindDuckInfo(const char* name, IRadSoundObject** out) {
    bool found = false;
    if (m_loaded) {
        char fullName[64];
        char suffix[] = "DuckInfo";
        sprintf(fullName, "%s%s", name, suffix);
        IRadSoundObject* obj = (IRadSoundObject*)m_nameSpace->GetInstance(fullName);
        found = obj ? true : false;
        if (found) {
            obj->AddRef();
            *out = obj;
        }
    }
    return found;
}

// 0x80065D88
bool LevelSound::FindPlayer(const char* name, IRadSoundObject** out) {
    bool found = false;
    if (m_loaded) {
        char fullName[64];
        char suffix[] = "Player";
        sprintf(fullName, "%s%s", name, suffix);
        IRadSoundObject* obj = (IRadSoundObject*)m_nameSpace->GetInstance(fullName);
        found = obj ? true : false;
        if (found) {
            obj->AddRef();
            *out = obj;
        }
    }
    return found;
}

// 0x80065E58
bool LevelSound::Find(const char* name, IRadSoundObject** out) {
    bool found = false;
    if (m_loaded) {
        IRadSoundObject* obj = (IRadSoundObject*)m_nameSpace->GetInstance((radKey)name);
        found = obj ? true : false;
        if (found) {
            obj->AddRef();
            *out = obj;
        }
    }
    return found;
}

// 0x80065EF0
bool LevelSound::QueueDialog(const char* name) {
    return QueueStream(name, this);
}

// 0x80065F20
bool LevelSound::QueueStream(const char* name, DynaStreamCallback* callback) {
    StopStream();
    if (name && *name && GetPlayer(name, &m_streamPlayer) && m_streamPlayer) {
        m_streamState = 0;
        m_streamCallback = callback;
        m_streamPlayer->SetEventCallback(StreamEventCallback, this);
        return true;
    }
    return false;
}

// 0x80066034
bool LevelSound::QueueStream2(const char* name, DynaStreamCallback* callback) {
    StopStream();
    if (name && *name && GetPlayer(name, &m_streamPlayer) && m_streamPlayer) {
        m_streamState = 0;
        m_streamCallback = callback;
        m_streamPlayer->SetEventCallback(StreamEventCallback, this);
        return true;
    }
    return false;
}

// 0x80066148
void LevelSound::LoadScript() {
    char fileName[256];
    const char* format = "sound\\scripts\\%s.spt";
    sprintf(fileName, format, m_name);
    m_globalSound->fn_80064098(&m_nameSpace, m_name, &m_scriptLoader, fileName, OnScriptLoaded, this);
}

// 0x800661B0
void LevelSound::OnStreamQueued(bool failed) {
    if (!failed) {
        PlayDialog();
    }
}

// 0x800661D8
void LevelSound::OnStreamDone() {}

// 0x800661DC
void LevelSound::OnStreamPlaying() {}

// 0x800661E0
void LevelSound::fn_slot0() {
    m_scriptRequested = true;
    if (m_globalSound) {
        LoadScript();
    }
}

// 0x80066258
bool LevelSound::PlayPlayer(const char* name) {
    IRadSoundObject* obj = 0;
    bool found = FindPlayer(name, &obj);
    if (found) {
        obj->Play();
        obj->Release();
    }
    return found;
}

// 0x8006634C
bool LevelSound::PlayObject(const char* name) {
    IRadSoundObject* obj = 0;
    bool found = Find(name, &obj);
    if (found) {
        obj->Play();
        obj->Release();
    }
    return found;
}

// 0x80066408
void LevelSound::PlayDialog() {
    if (m_streamPlayer) {
        m_streamPlayer->SetClass("Dlg");
    }
    if (m_streamPlayer) {
        m_dialogPlaying = true;
        m_streamPlayer->Play();
    }
}

// 0x80066478
void LevelSound::PlayMusic() {
    if (m_streamPlayer) {
        m_streamPlayer->SetClass("Music");
    }
    if (m_streamPlayer) {
        m_dialogPlaying = false;
        m_streamPlayer->Play();
    }
}

// 0x800664E8
void LevelSound::OnLoadQueueComplete() {
    m_queueComplete = true;
    for (unsigned int i = 0; i < m_numCallbacks; i++) {
        LevelSoundCallback* cb = m_callbacks[i];
        if (cb) {
            cb->OnLevelSoundLoaded();
            m_callbacks[i] = 0;
        }
    }
    if (m_library) {
        m_library->Release();
        m_library = 0;
    }
    m_system->RemoveFromLoadQueue(this);
}

// 0x800665C0
void LevelSound::OnScriptLoaded(void* userData) {
    LevelSound* self = (LevelSound*)userData;
    self->m_loaded = true;
    self->m_scriptLoader->Run("*", "*");
    self->m_scriptLoader->Release();
    self->m_scriptLoader = 0;
    self->m_system->AddToLoadQueue(self);
}

// 0x8006664C
bool LevelSound::SetPlayerPosition(const char* name, const radSoundVector& position) {
    IRadSoundObject* obj = 0;
    bool found = FindPlayer(name, &obj);
    if (found) {
        IRadSoundObject* target = obj;
        target->SetPosition(position);
        obj->Release();
    }
    return found;
}

// 0x80066768
bool LevelSound::SetPlayerVelocity(const char* name, const radSoundVector& velocity) {
    IRadSoundObject* obj = 0;
    bool found = FindPlayer(name, &obj);
    if (found) {
        IRadSoundObject* target = obj;
        target->SetVelocity(velocity);
        obj->Release();
    }
    return found;
}

// 0x80066884
bool LevelSound::SetObjectPosition(const char* name, const radSoundVector& position) {
    IRadSoundObject* obj = 0;
    bool found = Find(name, &obj);
    if (found) {
        IRadSoundObject* target = obj;
        target->SetPosition(position);
        obj->Release();
    }
    return found;
}

// 0x80066968
bool LevelSound::SetObjectVelocity(const char* name, const radSoundVector& velocity) {
    IRadSoundObject* obj = 0;
    bool found = Find(name, &obj);
    if (found) {
        IRadSoundObject* target = obj;
        target->SetVelocity(velocity);
        obj->Release();
    }
    return found;
}

// 0x80066A4C
bool LevelSound::StopPlayer(const char* name) {
    IRadSoundObject* obj = 0;
    bool found = FindPlayer(name, &obj);
    if (found) {
        obj->Stop();
        obj->Release();
    }
    return found;
}

// 0x80066B40
bool LevelSound::StopObject(const char* name) {
    IRadSoundObject* obj = 0;
    bool found = Find(name, &obj);
    if (found) {
        obj->Stop();
        obj->Release();
    }
    return found;
}

// 0x80066BFC
void LevelSound::fn_80066BFC() {
    m_playerManager->fn_80067754();
}

// 0x80066C20
void LevelSound::GetInstance(LevelSound** out, const char* name, LevelSoundCallback* callback,
                             radMemoryAllocator allocator) {
    if (lbl_802A9030 == 0) {
        lbl_802A9030 = new LevelSound(name, callback, allocator);
        *out = lbl_802A9030;
    } else {
        *out = lbl_802A9030;
        lbl_802A9030->AddRef();
        if (callback) {
            lbl_802A9030->AddCallback(callback);
        }
    }
}

// @rename 0x80066CF4 @4@Release__10LevelSoundFv
// @rename 0x80066CFC @4@AddRef__10LevelSoundFv
// @rename 0x80066D04 @4@OnLoadQueueComplete__10LevelSoundFv
// @rename 0x80066D0C @8@OnStreamDone__10LevelSoundFv
// @rename 0x80066D14 @8@OnStreamPlaying__10LevelSoundFv
// @rename 0x80066D1C @8@OnStreamQueued__10LevelSoundFb
