// The CSoundWrapper TU: .text 0x8006CFDC-0x8006F370, .data 0x8020EC60-0x8020F158,
// .sdata 0x802A2080-0x802A21C0, .sdata2 0x802AA368-0x802AA388, .sbss 0x802A9048-0x802A9058.
// UNIT-NOTE: the provisional unit game/CSoundWrapper.cpp (0x8006CFDC-0x8006F364) is this TU without
// its last weak function, CSoundWrapper::GetName (0x8006F364, first function of the provisional
// game/CSoundWrapper_2.cpp; its "Sound Wrapper" string sits in this TU's .data right after the
// vtable). The rest of game/CSoundWrapper_2.cpp (0x8006F370-0x8006F5D8) plus game/unk_8006F5D8.cpp
// (0x8006F5D8-0x8006F614, its __sinit) are a separate TU: the C-style sound API on the global
// CSoundWrapper (see CSoundWrapper_2.cpp).
#include "game/CSoundWrapper.h"

// TODO(header): MSL stdio
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// TODO(header): globals used here
extern "C" EventManager lbl_80269D84;
extern "C" bool lbl_802A8D04; // music disabled
extern "C" bool lbl_802A8D05; // sound disabled

class CGameSettings {
public:
    int fn_800183D0();

    unsigned char m_pad0[0x4];
    int m_unk4;  // 0x4 game mode
    unsigned char m_pad8[0x8];
    int m_unk10; // 0x10 player 1 character
};
extern "C" CGameSettings lbl_80269DA4;

class CGuiSystem {
public:
    void HandleMessage(int message, unsigned int param1, unsigned int param2);
    unsigned char m_pad[0x6C];
};
extern "C" CGuiSystem lbl_8026A1E4;

class SoundCamera {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void Transform(const rmt::Vector* in, rmt::Vector* out); // 0x30
};
struct SoundCameraHolder {
    unsigned char m_pad0[0x8];
    SoundCamera* m_camera; // 0x8
};
struct EngineSound {
    unsigned char m_pad0[0x17];
    bool m_paused; // 0x17
};
extern "C" void fn_80078600(EngineSound* sound, bool pause);
struct EngineSoundHolder {
    unsigned char m_pad0[0x8];
    EngineSound* GetSound() { return m_sound; }
    EngineSound* m_sound; // 0x8
};
struct SoundVehicle {
    unsigned char m_pad0[0x11C];
    EngineSoundHolder* GetEngine() { return m_engine; }
    EngineSoundHolder* m_engine; // 0x11C
};
struct SoundPlayer {
    unsigned char m_pad0[0xC];
    SoundVehicle* m_vehicle;     // 0xC
    SoundCameraHolder* m_view;   // 0x10
    unsigned char m_pad14[0x1C];
};
struct SoundAIPlayer {
    unsigned char m_pad0[0xC];
    SoundVehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x28];
};
extern "C" SoundPlayer lbl_8026AA48[2];
extern "C" SoundAIPlayer lbl_8026AE20[2];

struct CollisionEventData {
    unsigned char m_pad0[0x8];
    rmt::Vector m_pos; // 0x8
    float m_volume;    // 0x14
};

#include "radcore/radsoundhallistener.h" // fn_801EE980 = radSoundHalListenerGet
// end TODO(header)

// TODO(header): pure3d inventory sections and iterators

struct tEntityTable;
struct tEntityTableIterator {
    unsigned char m_pad0[0x8];
};
extern "C" void fn_801471C8(tEntityTableIterator* self, tEntityTable* table); // ctor
extern "C" void fn_801471E8(tEntityTableIterator* self, short flags);         // dtor
extern "C" tEntity* fn_8014723C(tEntityTableIterator* self);                  // First
extern "C" tEntity* fn_80147264(tEntityTableIterator* self);                  // Next

class tInventory : public tRefCounted {
public:
    unsigned char m_pad8[0x4];
    int m_current;                  // 0xC
    unsigned char m_pad10[0x48];
    tEntityTable* m_sections[1];    // 0x58
};
extern "C" void fn_80150090(tInventory* inv, const char* name); // add section
extern "C" void fn_80150154(tInventory* inv, const char* name); // remove section
extern "C" void fn_801503B8(tInventory* inv, const char* name); // delete section contents
extern "C" void fn_80150674(tInventory* inv, const char* name); // push current section
extern "C" void fn_80150754(tInventory* inv);                   // pop current section

struct tContext {
    tInventory* GetInventory() { return m_inventory; }
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context

inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
inline tInventory* p3dInventory() { return p3dContext()->GetInventory(); }

template <class T>
class tInventoryIterator {
public:
    tInventoryIterator(tInventory* inv = p3dInventory()) : m_inv(inv) {
        m_inv->AddRef();
        tEntityTableIterator* it = (tEntityTableIterator*)::operator new(8);
        if (it)
            fn_801471C8(it, m_inv->m_sections[m_inv->m_current]);
        m_it = it;
    }
    ~tInventoryIterator() {
        fn_8015A4C0(m_inv);
        fn_801471E8(m_it, 1);
    }
    T* First() {
        tEntity* e = fn_8014723C(m_it);
        if (!dynamic_cast<T*>(e))
            e = Next();
        return (T*)e;
    }
    T* Next() {
        tEntity* e = fn_80147264(m_it);
        while (e && !dynamic_cast<T*>(e))
            e = fn_80147264(m_it);
        return (T*)e;
    }

    tInventory* m_inv;          // 0x0
    tEntityTableIterator* m_it; // 0x4
};
// end TODO(header)

inline unsigned long long MakeUID(const char* s) {
    unsigned int hash = 0;
    if (s) {
        while (*s) {
            hash = (hash << 5) - hash + *s;
            s++;
        }
    }
    unsigned long long uid = hash;
    return uid;
}

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

// @data 0x802A904C s_globalSoundLoaded
static bool s_globalSoundLoaded;
// @data 0x802A9050 s_collisionTimer
static int s_collisionTimer;

// 0x8006CFDC
// NONMATCHING: reloc names only (0x8006D104 and the deque<T*> weak functions are named after the
// next tools/sync_names.py run); the code matches
CSoundWrapper::CSoundWrapper()
    : m_globalSoundRequested(false),
      m_unk20(10.0f),
      m_unk24(1.0f),
      m_unk28(1.0f),
      m_streamQueued(false),
      m_musicPlaying(false),
      m_pending(0),
      m_fadeDone(false),
      m_collisionSounds(0),
      m_levelSound(0),
      m_frontEndPlayList(0),
      m_inGamePlayList(0),
      m_loading(false) {}

// 0x8006D164
CSoundWrapper::~CSoundWrapper() {
    Shutdown();
}

// 0x8006D238
void CSoundWrapper::Init() {
    lbl_80269D84.AddListener(this, 8, 0);
    lbl_80269D84.AddListener(this, 9, 0);
    lbl_80269D84.AddListener(this, 0x18, 0);
    lbl_80269D84.AddListener(this, 0x1C, 0);
    lbl_80269D84.AddListener(this, 0x15, 0);
    lbl_80269D84.AddListener(this, 0x44, 0);
    lbl_80269D84.AddListener(this, 1, 0);
    lbl_80269D84.AddListener(this, 0x4B, 0);
    lbl_80269D84.AddListener(this, 0x4E, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
    lbl_80269D84.AddListener(this, 0x2C, 0);
    lbl_80269D84.AddListener(this, 0x52, 0);
    if (!lbl_802A8D05 && !m_globalSoundRequested && !s_globalSoundLoaded) {
        m_globalSoundRequested = true;
        m_pending++;
        GlobalSound::GetInstance(&m_globalSound, this, 0);
    }
}

// 0x8006D460
void CSoundWrapper::Shutdown() {
    lbl_80269D84.RemoveAll(this);
    m_globalSound->Release();
}

// 0x8006D4B4
void CSoundWrapper::Load(SoundLoadRequest* request) {
    if (request->m_type == SoundLoadRequest::kLevelSound) {
        LevelSound::GetInstance(request->m_levelSound, request->m_name,
                                (LevelSoundCallback*)(SoundClassCallback*)this, 0);
    } else if (request->m_type == SoundLoadRequest::kPlayList) {
        PlayList::GetInstance(request->m_playList, 0);
        PlayList* list = *request->m_playList;
        list->SetPlayList(request->m_name, this);
    }
    delete request;
}

// 0x8006D56C
// NONMATCHING: inlined Load: the original reuses r3 for request->m_name in the delete[] check; only that register choice differs
void CSoundWrapper::OnSoundClassLoaded() {
    m_pending--;
    if (!m_requests.empty()) {
        SoundLoadRequest* request = m_requests.front();
        m_requests.pop();
        Load(request);
    }
}

// 0x8006D674
void CSoundWrapper::fn_slot0() {
    m_pending--;
    m_globalSoundRequested = false;
    s_globalSoundLoaded = true;
}

// 0x8006D694
void CSoundWrapper::PlayPlayer(const char* name) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->PlayPlayer(name);
}

// 0x8006D6CC
void CSoundWrapper::StopPlayer(const char* name) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->StopPlayer(name);
}

// 0x8006D704
void CSoundWrapper::SetPlayerPosition(const char* name, const radSoundVector& position) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->SetPlayerPosition(name, position);
}

// 0x8006D73C
void CSoundWrapper::SetPlayerVelocity(const char* name, const radSoundVector& velocity) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->SetPlayerVelocity(name, velocity);
}

// 0x8006D774
void CSoundWrapper::PlayObject(const char* name) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->PlayObject(name);
}

// 0x8006D7AC
void CSoundWrapper::StopObject(const char* name) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->StopObject(name);
}

// 0x8006D7E4
void CSoundWrapper::SetObjectPosition(const char* name, const radSoundVector& position) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->SetObjectPosition(name, position);
}

// 0x8006D81C
void CSoundWrapper::SetObjectVelocity(const char* name, const radSoundVector& velocity) {
    if (!lbl_802A8D05 && m_levelSound)
        m_levelSound->SetObjectVelocity(name, velocity);
}

// 0x8006D854
// NONMATCHING: frame size now right; pos/buf sit 4 bytes lower than the target's (a 4-byte slot is above them in the target, below in ours), and the uid low word is copied with addi r6,r31,0 instead of mr
void CSoundWrapper::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x44:
        PlayPlayer("bonus");
        break;
    case 9:
        if (s_collisionTimer > 2000) {
            s_collisionTimer = 0;
            CollisionEventData* collision = (CollisionEventData*)data;
            if (lbl_80269DA4.m_unk4 == 4) {
                rmt::Vector pos;
                lbl_8026AA48[0].m_view->m_camera->Transform(&collision->m_pos, &pos);
                m_collisionSounds->PlayPrimary(MakeUID("bigPlayer"), collision->m_volume, &pos);
            } else {
                m_collisionSounds->PlayPrimary(MakeUID("bigPlayer"), collision->m_volume,
                            &collision->m_pos);
            }
        }
        break;
    case 0x15:
        PlayPlayer((const char*)data);
        break;
    case 0x18:
        PlayPlayer("PickUp");
        break;
    case 0x1C:
        PlayPlayer("DropOff");
        break;
    case 0x2C:
    case 0x39: {
        if (!lbl_802A8D04 && m_playList) {
            m_playList->FadeOut(this, 500.0f);
            m_fadeDone = false;
        }
        const char* name = "Homer";
        switch (lbl_80269DA4.m_unk4) {
        case 2:
        case 3:
        case 5:
            switch (lbl_80269DA4.m_unk10) {
            case 0:
            case 21:
                name = "Homer";
                break;
            case 1:
            case 17:
                name = "Bart";
                break;
            case 2:
            case 18:
                name = "Marge";
                break;
            case 3:
                name = "Lisa";
                break;
            case 4:
                name = "Grampa";
                break;
            case 5:
                name = "Willie";
                break;
            case 6:
            case 20:
                name = "Krusty";
                break;
            case 7:
            case 19:
                name = "Apu";
                break;
            case 8:
                name = "Barney";
                break;
            case 9:
                name = "Moe";
                break;
            case 10:
                name = "Otto";
                break;
            case 11:
                name = "Wiggum";
                break;
            case 12:
                name = "Flanders";
                break;
            case 13:
                name = "Plow";
                break;
            case 14:
                name = "Lovejoy";
                break;
            case 15:
                name = "Snake";
                break;
            case 16:
                name = "Frink";
                break;
            }
            break;
        case 4:
            name = "WinH2H";
            break;
        }
        if (name) {
            char buf[256];
            sprintf(buf, "%sGameOver", name);
            m_streamQueued = m_levelSound->QueueStream2(buf, this);
            m_musicPlaying = false;
        }
        break;
    }
    case 1: {
        unsigned int* buttons = (unsigned int*)data;
        if (!(buttons[0] & 0x40) && (buttons[1] & 0x40)) {
            PauseMusic();
            m_levelSound->fn_80066BFC();
        } else if ((buttons[0] & 0x40) && (buttons[1] & 0x3B0)) {
            ResumeMusic();
        }
        break;
    }
    case 0x4B:
    case 0x4E:
    case 0x52:
        ResumeMusic();
        break;
    }
}

// 0x8006DBEC
void CSoundWrapper::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                             unsigned int mask, int userData) {
    s_collisionTimer += elapsed;
}

// 0x8006DBFC
void CSoundWrapper::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                              unsigned int a, unsigned int b, int userData) {
    if (((a & 0x13F0) && (b & 0x20)) || ((a & 0x20) && (b & 0x13F0)))
        OnUpdate(server, id, x, y, a, userData);
}

// 0x8006DC4C
void CSoundWrapper::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                            int userData) {}

inline void CSoundWrapper::LoadPlayList(const char* name, PlayList** out) {
    if (!lbl_802A8D05)
        Queue(new SoundLoadRequest(name, 0, out, this, SoundLoadRequest::kPlayList));
}

inline void CSoundWrapper::LoadLevelSound(const char* name, LevelSound** out) {
    if (!lbl_802A8D05)
        Queue(new SoundLoadRequest(name, out, 0, this, SoundLoadRequest::kLevelSound));
}

// 0x8006DC50
// NONMATCHING: frame 0x88 too small and this/request registers swapped (r29/r30); tInventoryIterator::First calls Next out of line (0x8006F2B8) in the target
bool CSoundWrapper::OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                            int userData) {
    if (!(oldState & 0x480C) && (newState & 0x480C)) {
        if (!lbl_802A8D05 && s_globalSoundLoaded && !m_loading) {
            m_loading = true;
            LoadPlayList("plfe", &m_frontEndPlayList);
            LoadLevelSound("frontend", &m_levelSound);
            return false;
        }
        if (m_pending > 0)
            return false;
        m_loading = false;
        m_playList = m_frontEndPlayList;
        return true;
    }
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        if (!lbl_802A8D05 && !m_loading) {
            fn_80150090(p3dInventory(), "CollisionSounds");
            m_loading = true;
            int track = -1;
            const char* name;
            switch (lbl_80269DA4.m_unk4) {
            default:
                name = "plroad";
                break;
            case 3:
                name = "plsunday";
                break;
            case 4:
                name = "plh2h";
                break;
            case 5:
                name = "plmiss";
                track = lbl_80269DA4.fn_800183D0();
                break;
            }
            LoadPlayList(name, &m_inGamePlayList);
            if (track > -1)
                m_inGamePlayList->SelectTrack(track);
            LoadLevelSound("ingame", &m_levelSound);
            return false;
        }
        if (m_pending > 0)
            return false;
        m_loading = false;
        m_playList = m_inGamePlayList;
        m_collisionSounds = new CollisionSoundPlayer;
        fn_80150674(p3dInventory(), "CollisionSounds");
        tInventoryIterator<tWorldObjectCollisionSound> it;
        for (tWorldObjectCollisionSound* sound = it.First(); sound; sound = it.Next())
            sound->vf0C();
        fn_80150754(p3dInventory());
        if (!lbl_802A8D05)
            fn_801EE980()->SetRolloffFactor(0.5f);
        return true;
    }
    return true;
}

// 0x8006E1C0
void CSoundWrapper::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                            int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        if (m_playList) {
            m_playList->Stop();
            m_playList->Release();
            m_playList = 0;
        }
        if (m_levelSound) {
            m_levelSound->Release();
            m_levelSound = 0;
        }
    } else if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        fn_801503B8(p3dInventory(), "CollisionSounds");
        fn_80150154(p3dInventory(), "CollisionSounds");
        if (m_collisionSounds) {
            delete m_collisionSounds;
            m_collisionSounds = 0;
        }
        if (m_playList) {
            m_playList->Stop();
            m_playList->Release();
            m_playList = 0;
        }
        if (m_levelSound) {
            m_levelSound->Release();
            m_levelSound = 0;
        }
    }
}

// 0x8006E300
void CSoundWrapper::ResumeMusic() {
    if (!lbl_802A8D04) {
        PauseMusic();
        if (m_playList)
            m_playList->Play();
    }
}

// 0x8006E34C
void CSoundWrapper::PauseMusic() {
    if (!lbl_802A8D04 && m_playList)
        m_playList->Pause();
}

// 0x8006E384
void CSoundWrapper::GetLevelSound(LevelSound** out) {
    if (m_levelSound)
        m_levelSound->AddRef();
    *out = m_levelSound;
}

// 0x8006E3DC
void CSoundWrapper::OnFadeDone() {
    m_fadeDone = true;
    if (!m_streamQueued && !m_musicPlaying) {
        m_levelSound->PlayMusic();
        m_musicPlaying = true;
    }
}

// 0x8006E438
void CSoundWrapper::OnStreamQueued(bool failed) {
    m_streamQueued = false;
    if (m_fadeDone) {
        m_levelSound->PlayMusic();
        m_musicPlaying = true;
    }
}

// 0x8006E484
void CSoundWrapper::OnStreamPlaying() {}

// 0x8006E488
// NONMATCHING: the target has an unreachable extra `b` after the 2..3 range check of the switch; no case/default arrangement tried reproduces it
void CSoundWrapper::OnStreamDone() {
    m_musicPlaying = false;
    m_levelSound->QueueStream2(0, 0);
    switch (lbl_80269DA4.m_unk4) {
    case 2:
    case 3:
        lbl_8026A1E4.HandleMessage(0x20, 0x1E, 0);
        break;
    }
}

// 0x8006E4F8
void CSoundWrapper::Pause(bool pause) {
    m_pausedEngines = false;
    for (int i = 0; i < 2; i++) {
        SoundVehicle* vehicle = lbl_8026AA48[i].m_vehicle;
        if (vehicle && vehicle->GetEngine() && vehicle->GetEngine()->m_sound) {
            EngineSound* sound = vehicle->GetEngine()->GetSound();
            if (pause) {
                if (!sound->m_paused) {
                    m_pausedEngines = true;
                    fn_80078600(sound, true);
                }
            } else if (m_pausedEngines) {
                fn_80078600(sound, false);
            }
        }
    }
    for (int i = 0; i < 2; i++) {
        SoundVehicle* vehicle = lbl_8026AE20[i].m_vehicle;
        if (vehicle && vehicle->GetEngine() && vehicle->GetEngine()->m_sound) {
            EngineSound* sound = vehicle->GetEngine()->GetSound();
            if (pause) {
                if (!sound->m_paused) {
                    m_pausedEngines = true;
                    fn_80078600(sound, true);
                }
            } else if (m_pausedEngines) {
                fn_80078600(sound, false);
            }
        }
    }
    if (pause) {
        if (m_playList)
            m_musicWasPaused = m_playList->m_state != 2;
        else
            m_musicWasPaused = true;
        if (!m_musicWasPaused)
            PauseMusic();
        if (m_levelSound)
            m_levelSound->fn_80066BFC();
    } else if (!m_musicWasPaused) {
        ResumeMusic();
    }
}

// @rename 0x8006D104 __dt__Q23std39__deque_map<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8006E6D8 __sinit_CSoundWrapper_cpp
// @rename 0x8006E72C @4@HandleEvent__13CSoundWrapperFiPvUi
// @rename 0x8006E734 @4@__dt__13CSoundWrapperFv
// @rename 0x8006E73C @12@fn_slot0__13CSoundWrapperFv
// @rename 0x8006E744 @16@OnSoundClassLoaded__13CSoundWrapperFv
// @rename 0x8006E74C @20@OnFadeDone__13CSoundWrapperFv
// @rename 0x8006E754 @24@OnStreamDone__13CSoundWrapperFv
// @rename 0x8006E75C @24@OnStreamPlaying__13CSoundWrapperFv
// @rename 0x8006E764 @24@OnStreamQueued__13CSoundWrapperFb
// @rename 0x8006F364 GetName__13CSoundWrapperFv
// @rename 0x8006E9BC pop_front__Q23std65deque<P16SoundLoadRequest,Q23std30allocator<P16SoundLoadRequest>>Fv
// @rename 0x8006EA6C push__Q23std100queue<P16SoundLoadRequest,Q23std65deque<P16SoundLoadRequest,Q23std30allocator<P16SoundLoadRequest>>>FRCP16SoundLoadRequest
// @rename 0x8006EA8C tear_down__Q23std39__deque_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8006EBAC push_back__Q23std65deque<P16SoundLoadRequest,Q23std30allocator<P16SoundLoadRequest>>FRCP16SoundLoadRequest
// @rename 0x8006ED30 __ct__Q23std39__deque_imp<PCv,Q23std14allocator<PCv>>FRCQ23std39__deque_imp<PCv,Q23std14allocator<PCv>>
// @rename 0x8006EF54 __ct__Q23std39__deque_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
// @rename 0x8006EF7C grow_buf_back__Q23std39__deque_imp<PCv,Q23std14allocator<PCv>>FUlUl
// @rename 0x8006F1A0 make_iterator__Q23std39__deque_imp<PCv,Q23std14allocator<PCv>>CFUl
