// The CCarEngineSoundRender TU: .text 0x8007760C-0x800786F0, .data 0x80210240-0x80210450,
// .sdata 0x802A2570-0x802A25A8, .sdata2 0x802AA4A8-0x802AA4C0.
// UNIT-NOTE: the TU ends at 0x800786F0, not 0x800786AC: its four MI thunks (0x800786AC-0x800786CC)
// and two weak PhObj-family inlines (0x800786CC GetPosition, 0x800786E8 GetTransform; only
// referenced from the Ph* vtables) open the provisional game/CarSound.cpp unit.
#include "game/CCarEngineSoundRender.h"
#include "game/VehicleDB.h"

// TODO(header): DBLoader (include/game/DBLoader.h carries a Task stand-in that clashes with
// game/CSoundWrapper.h's)
class DBLoader {
public:
    VehicleDB* GetVehiclePtr(int pos);
    unsigned char m_pad0[0x20];
};
extern "C" DBLoader lbl_8026A5A4;
// end TODO(header)

// TODO(header): globals used here (same stand-ins as game/CSoundWrapper.cpp)
extern "C" EventManager lbl_80269D84;
extern "C" bool lbl_802A8D05; // sound disabled
extern "C" CSoundWrapper lbl_8026A0A0;

class CGameSettings {
public:
    unsigned char m_pad0[0x4];
    int GetMode() { return m_unk4; }
    int m_unk4; // 0x4 game mode
    unsigned char m_pad8[0x10];
};
extern "C" CGameSettings lbl_80269DA4;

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

inline void SetVector(rmt::Vector& dst, const rmt::Vector& src) {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

struct SoundView {
    SoundCamera* GetCamera() { return m_camera; }
    int GetUnk9C() { return m_unk9C; }
    bool GetUnkE0() { return m_unkE0; }
    void GetPosition(rmt::Vector& out) {
        out.x = m_position.x;
        out.y = m_position.y;
        out.z = m_position.z;
    }
    void GetVelocity(rmt::Vector& out) {
        out.x = m_velocity.x;
        out.y = m_velocity.y;
        out.z = m_velocity.z;
    }

    unsigned char m_pad0[0x8];
    SoundCamera* m_camera;  // 0x8
    rmt::Vector m_velocity; // 0xC
    rmt::Vector m_position; // 0x18
    unsigned char m_pad24[0x9C - 0x24];
    int m_unk9C;            // 0x9C
    unsigned char m_padA0[0xE0 - 0xA0];
    bool m_unkE0;           // 0xE0
};
extern "C" void fn_800A2F90(SoundView* view, rmt::Vector* out);
extern "C" void fn_801558E8(SoundCamera* camera, rmt::Vector* out);

struct SoundPlayer {
    unsigned char m_pad0[0x10];
    SoundView* m_view; // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" SoundPlayer lbl_8026AA48[2];
inline SoundPlayer* GetPlayer(int index) { return &lbl_8026AA48[index]; }

struct SoundAIDriver {
    unsigned char m_pad0[0x60];
    bool m_active; // 0x60
};
struct SoundAIPlayer {
    bool IsActive() {
        bool active = false;
        if (m_driver) {
            active = m_driver->m_active;
        }
        return active;
    }

    unsigned char m_pad0[0x34];
    SoundAIDriver* m_driver; // 0x34
};
extern "C" SoundAIPlayer lbl_8026AE20[2];
inline SoundAIPlayer* GetAIPlayer(int index) { return &lbl_8026AE20[index]; }
// end TODO(header)

#include "radmath/radmath.hpp"

// TODO(header): physics object (PhObj family) and the car / player objects
class PhObj {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void GetPosition(rmt::Vector* out); // 0x10
    virtual void vf14();
    virtual void vf18();
    virtual rmt::Matrix* GetTransform();        // 0x1C

    unsigned char m_pad4[0xB0 - 0x4];
    rmt::Vector m_velocity; // 0xB0
};

struct UnkCarPlayer {
    unsigned char m_pad0[0x114];
    int GetPlayerIndex() { return m_playerIndex; }
    int m_playerIndex; // 0x114
    unsigned char m_pad118[0x128 - 0x118];
    PhObj* GetPhys() { return m_phys; }
    PhObj* m_phys;     // 0x128
    unsigned char m_pad12C[0x390 - 0x12C];
    bool m_unk390;     // 0x390
};
extern "C" void fn_800B29B4(UnkCarPlayer* player, rmt::Vector* out);

class UnkCarEngine {
public:
    float GetUnk1C() { return m_unk1C; }
    float GetUnk20() { return m_unk20; }
    float GetUnk24() { return m_unk24; }
    int GetUnk70() { return m_unk70; }
    int GetUnkB8() { return m_unkB8; }
    float GetUnkC4() { return m_unkC4; }
    int GetUnkD0() { return m_unkD0; }
    UnkCarPlayer* GetPlayer(); // 0x80076E3C
    unsigned char m_pad0[0x1C];
    float m_unk1C; // 0x1C
    float m_unk20; // 0x20
    float m_unk24; // 0x24
    unsigned char m_pad28[0x70 - 0x28];
    int m_unk70;   // 0x70
    unsigned char m_pad74[0xB8 - 0x74];
    int m_unkB8;   // 0xB8
    unsigned char m_padBC[0xC4 - 0xBC];
    float m_unkC4; // 0xC4
    unsigned char m_padC8[0xD0 - 0xC8];
    int m_unkD0;   // 0xD0
};

struct PlayerIntEvent {
    UnkCarPlayer* m_player; // 0x0
    int m_value;            // 0x4
    int m_value2;           // 0x8
};
struct PlayerBoolEvent {
    UnkCarPlayer* m_player; // 0x0
    bool m_value;           // 0x4
};
struct ButtonEvent {
    unsigned int m_pressed; // 0x0
    unsigned int m_held;    // 0x4
};
// end TODO(header)

inline unsigned long long MakeUID(const char* s) {
    unsigned int hash;
    if (s) {
        hash = 0;
        while (*s) {
            hash = (hash << 5) - hash + *s;
            s++;
        }
    } else {
        hash = 0;
    }
    return hash;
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

static const char* s_roofLandPlayer = "Roof_landPlayer";
static const char* s_metalPlayer = "metalPlayer";

// 0x8007760C
CCarEngineSoundRender::CCarEngineSoundRender(UnkCarEngine* car)
    : m_loaded(false), m_loading(false), m_paused(false), m_unk18(false), m_view(0), m_car(0),
      m_sound(0), m_timer(0) {
    if (lbl_802A8D05) {
        return;
    }
    m_playerIndex = car->GetPlayer()->GetPlayerIndex();
    m_car = car;
    if (m_playerIndex < 2) {
        m_view = GetPlayer(m_playerIndex)->m_view;
    }
    GlobalSound::GetInstance(&m_globalSound, this, 0);
}

// 0x80077728
CCarEngineSoundRender::~CCarEngineSoundRender() {
    if (!lbl_802A8D05) {
        fn_80077818();
        if (m_sound) {
            delete m_sound;
            m_sound = 0;
        }
        m_globalSound->Release();
        m_globalSound = 0;
    }
}

// 0x80077814
void CCarEngineSoundRender::fn_slot0() {}

// 0x80077818
void CCarEngineSoundRender::fn_80077818() {}

// 0x8007781C
void CCarEngineSoundRender::UpdateNormal(FlowServer* server, int id, unsigned int elapsed,
                                         unsigned int frame, unsigned int mask, int userData) {
    if (mask & 0x30) {
        m_sound->fn_80078DE8(m_car->GetUnkD0());
        rmt::Vector position;
        m_car->GetPlayer()->GetPhys()->GetPosition(&position);
        m_sound->fn_80078DB8(position.x, position.y, position.z);
        rmt::Vector velocity = m_car->GetPlayer()->GetPhys()->m_velocity;
        m_sound->fn_80078EA8(velocity.x, velocity.y, velocity.z);
        m_sound->fn_80078E18(m_car->GetUnk24());
        m_sound->fn_80078D88(m_car->GetUnk20());
        m_sound->fn_80078E48(m_car->GetUnk1C());
        m_sound->fn_80078D00(m_car->GetUnkB8());
        m_sound->fn_80078CD0(elapsed);
        m_sound->fn_80078D30(m_car->GetUnkC4());
        if (m_view) {
            if (m_view->GetUnk9C() >= 4 || m_view->GetUnkE0()) {
                m_view->GetPosition(position);
                m_view->GetVelocity(velocity);
            }
            rmt::Vector front;
            fn_800A2F90(m_view, &front);
            rmt::Vector up;
            fn_801558E8(m_view->GetCamera(), &up);
            m_globalSound->SetListener((radSoundVector&)position, (radSoundVector&)velocity,
                                       (radSoundVector&)front, (radSoundVector&)up);
        }
    } else {
        m_sound->fn_80078EA8(0.0f, 0.0f, 0.0f);
        m_sound->fn_80078E18(0.0f);
        m_sound->fn_80078D88(0.0f);
        m_sound->fn_80078E48(0.0f);
        m_sound->fn_80078D00(0);
        m_sound->fn_80078CD0(elapsed);
        m_sound->fn_80078D30(0.0f);
        m_sound->fn_80078DE8(m_car->GetUnk70());
    }
}

// 0x80077A2C

void CCarEngineSoundRender::UpdateMode4(FlowServer* server, int id, unsigned int elapsed,
                                        unsigned int frame, unsigned int mask, int userData) {
    if (m_playerIndex < 2) {
        if (mask & 0x30) {
            m_sound->fn_80078DE8(m_car->GetUnkD0());
            rmt::Vector position;
            PhObj* phys = m_car->GetPlayer()->GetPhys();
            phys->GetPosition(&position);
            if (m_view) {
                rmt::Vector viewPosition;
                m_view->GetCamera()->Transform(&position, &viewPosition);
                m_sound->fn_80078DB8(viewPosition.x, viewPosition.y, viewPosition.z);
            }
            m_sound->fn_80078E18(m_car->GetUnk24());
            m_sound->fn_80078D88(m_car->GetUnk20());
            m_sound->fn_80078E48(m_car->GetUnk1C());
            m_sound->fn_80078D00(m_car->GetUnkB8());
            m_sound->fn_80078CD0(elapsed);
            m_sound->fn_80078D30(m_car->GetUnkC4());
        } else {
            m_sound->fn_80078EA8(0.0f, 0.0f, 0.0f);
            m_sound->fn_80078E18(0.0f);
            m_sound->fn_80078D88(0.0f);
            m_sound->fn_80078E48(0.0f);
            m_sound->fn_80078D00(0);
            m_sound->fn_80078CD0(elapsed);
            m_sound->fn_80078D30(0.0f);
            m_sound->fn_80078DE8(m_car->GetUnk70());
        }
    }
}

// 0x80077BAC
void CCarEngineSoundRender::OnUpdate(FlowServer* server, int id, unsigned int elapsed,
                                     unsigned int frame, unsigned int mask, int userData) {
    if (lbl_802A8D05) {
        return;
    }
    if (m_car) {
        if (!m_paused && (mask & 0x40)) {
            m_sound->fn_80078E18(0.0f);
            m_sound->fn_80078D88(0.0f);
            m_sound->fn_80078E48(0.0f);
            m_sound->fn_8007892C();
            m_paused = true;
        }
        if (m_paused && (mask & 0x20)) {
            m_paused = false;
            if (m_playerIndex >= 2) {
                if (lbl_8026AE20[m_playerIndex - 2].IsActive()) {
                    m_sound->fn_800788FC();
                }
            } else {
                m_sound->fn_800788FC();
            }
        }
        int mode = lbl_80269DA4.GetMode();
        if (mode == 4) {
            UpdateMode4(server, id, elapsed, frame, mask, userData);
        } else {
            UpdateNormal(server, id, elapsed, frame, mask, userData);
        }
    }
    if (m_timer > 0) {
        m_timer -= elapsed;
    }
    if (m_timer < 0) {
        m_timer = 0;
    }
}

// 0x80077D34
void CCarEngineSoundRender::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                                      unsigned int a, unsigned int b, int userData) {
    if (lbl_802A8D05) {
        return;
    }
    if (((a & 0x13F0) && (b & 0x20)) || ((a & 0x20) && (b & 0x13F0))) {
        OnUpdate(server, id, x, y, a, userData);
    }
}

// 0x80077D90
void CCarEngineSoundRender::OnEnter(FlowServer* server, int id, unsigned int oldState,
                                    unsigned int newState, int userData) {
    if (lbl_802A8D05) {
        return;
    }
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        lbl_80269D84.AddListener(this, 0xD, m_playerIndex);
        lbl_80269D84.AddListener(this, 0xE, m_playerIndex);
        lbl_80269D84.AddListener(this, 0xF, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x10, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x11, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x12, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x1, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x5, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x6, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x13, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x14, m_playerIndex);
        lbl_80269D84.AddListener(this, 0x39, m_playerIndex);
        lbl_80269D84.AddListener(this, 0xA, m_playerIndex);
        int mode = lbl_80269DA4.GetMode();
        if (mode == 4) {
            rmt::Vector position(0.0f, 0.0f, 0.0f);
            rmt::Vector velocity(0.0f, 0.0f, 0.0f);
            rmt::Vector up(0.0f, 1.0f, 0.0f);
            rmt::Vector front(0.0f, 0.0f, 1.0f);
            m_globalSound->SetListener((radSoundVector&)position, (radSoundVector&)velocity,
                                       (radSoundVector&)front, (radSoundVector&)up);
        }
    }
}

// 0x8007800C
bool CCarEngineSoundRender::OnInput(FlowServer* server, int id, unsigned int oldState,
                                    unsigned int newState, int userData) {
    if (lbl_802A8D05) {
        return true;
    }
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        if (!m_loading) {
            LoadCarSound();
            m_loading = true;
            return false;
        }
        if (m_loaded) {
            m_loading = false;
            return true;
        }
        return false;
    }
    return true;
}

// 0x800780A4
void CCarEngineSoundRender::OnLeave(FlowServer* server, int id, unsigned int oldState,
                                    unsigned int newState, int userData) {
    if (lbl_802A8D05) {
        return;
    }
    lbl_80269D84.RemoveAll(this);
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        delete m_sound;
        m_sound = 0;
    }
}

// 0x80078144
void CCarEngineSoundRender::OnCarSoundLoaded() {
    m_loaded = true;
}

inline float Dot(const rmt::Vector& a, const rmt::Vector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 0x80078150
// NONMATCHING: stack layout (original frame 0x120 vs 0xB8: more inline-local slots) and in case 1
// the original re-reads event->m_pressed into r0 for the else-if
void CCarEngineSoundRender::HandleEvent(int id, void* data, unsigned int userData) {
    if (lbl_802A8D05) {
        return;
    }
    if (!m_sound) {
        return;
    }
    switch (id) {
    case 19: {
        UnkCarPlayer* player = (UnkCarPlayer*)data;
        if (m_playerIndex != player->GetPlayerIndex()) {
            return;
        }
        if (player->m_unk390) {
            rmt::Vector position;
            fn_800B29B4(player, &position);
            if (Dot(player->GetPhys()->GetTransform()->Row(1), rmt::Vector(0.0f, 1.0f, 0.0f)) < 0.0f) {
                if (lbl_80269DA4.m_unk4 == 4) {
                    rmt::Vector viewPosition;
                    lbl_8026AA48[0].m_view->GetCamera()->Transform(&position, &viewPosition);
                    fn_8006FAD0(lbl_8026A0A0.m_collisionSounds, MakeUID(s_roofLandPlayer), -80.0f,
                                &viewPosition);
                } else {
                    fn_8006FAD0(lbl_8026A0A0.m_collisionSounds, MakeUID(s_roofLandPlayer), -80.0f,
                                &position);
                }
            } else {
                if (lbl_80269DA4.m_unk4 == 4) {
                    rmt::Vector viewPosition;
                    lbl_8026AA48[0].m_view->GetCamera()->Transform(&position, &viewPosition);
                    fn_8006FAD0(lbl_8026A0A0.m_collisionSounds, MakeUID(s_metalPlayer), -80.0f,
                                &viewPosition);
                } else {
                    fn_8006FAD0(lbl_8026A0A0.m_collisionSounds, MakeUID(s_metalPlayer), -80.0f,
                                &position);
                }
            }
        } else {
            m_sound->fn_80078C7C();
        }
        break;
    }
    case 13:
        if (m_playerIndex != ((UnkCarPlayer*)data)->GetPlayerIndex()) {
            return;
        }
        m_sound->fn_800788FC();
        m_sound->fn_80078E78(0);
        break;
    case 15: {
        PlayerIntEvent* event = (PlayerIntEvent*)data;
        if (m_playerIndex != event->m_player->GetPlayerIndex()) {
            return;
        }
        m_sound->fn_80078D00(event->m_value2);
        break;
    }
    case 16: {
        PlayerBoolEvent* event = (PlayerBoolEvent*)data;
        if (m_playerIndex != event->m_player->GetPlayerIndex()) {
            return;
        }
        if (event->m_value) {
            m_sound->fn_80078C1C();
        } else {
            m_sound->fn_80078C4C();
        }
        break;
    }
    case 18: {
        PlayerIntEvent* event = (PlayerIntEvent*)data;
        if (m_playerIndex != event->m_player->GetPlayerIndex()) {
            return;
        }
        if (event->m_value <= 4) {
            m_sound->fn_80078E78(event->m_value);
        }
        break;
    }
    case 1: {
        ButtonEvent* event = (ButtonEvent*)data;
        if (m_playerIndex < 2 && lbl_80269DA4.m_unk4 != 5) {
            if ((event->m_pressed & 0x10) && (event->m_held & 0x20)) {
                int index = m_playerIndex;
                lbl_80269D84.TriggerEvent(0x2D, &index);
            } else if ((event->m_pressed & 0x20) && (event->m_held & 0x200)) {
                int index = m_playerIndex;
                lbl_80269D84.TriggerEvent(0x2E, &index);
                m_sound->fn_8007892C();
            }
        }
        break;
    }
    case 57:
        m_sound->fn_8007892C();
        break;
    case 10:
    case 14:
    case 17:
    case 20:
        break;
    case 5:
        if (m_playerIndex != ((UnkCarPlayer*)data)->GetPlayerIndex()) {
            return;
        }
        m_sound->fn_8007892C();
        break;
    case 6:
        if (m_playerIndex != ((UnkCarPlayer*)data)->GetPlayerIndex()) {
            return;
        }
        m_sound->fn_800788FC();
        break;
    }
}

// 0x80078570
void CCarEngineSoundRender::LoadCarSound() {
    if (lbl_802A8D05) {
        return;
    }
    const char* name = lbl_8026A5A4.GetVehiclePtr(m_playerIndex)->GetSoundsFilename();
    m_sound = new CarSound(name, this, 0);
}

// 0x80078600
void CCarEngineSoundRender::Pause(bool pause) {
    if (m_sound) {
        if (pause) {
            m_sound->fn_8007892C();
            m_paused = true;
        } else {
            m_sound->fn_800788FC();
            m_paused = false;
        }
    }
}

// @rename 0x80078658 __sinit_CCarEngineSoundRender_cpp
// The MI thunks are emitted after __sinit, in the provisional game/CarSound.cpp unit:
// 0x800786AC @4@HandleEvent__21CCarEngineSoundRenderFiPvUi
// 0x800786B4 @4@__dt__21CCarEngineSoundRenderFv
// 0x800786BC @12@OnCarSoundLoaded__21CCarEngineSoundRenderFv
// 0x800786C4 @16@fn_slot0__21CCarEngineSoundRenderFv
// @rename 0x800786AC @4@HandleEvent__21CCarEngineSoundRenderFiPvUi
// @rename 0x800786B4 @4@__dt__21CCarEngineSoundRenderFv
// @rename 0x800786BC @12@OnCarSoundLoaded__21CCarEngineSoundRenderFv
// @rename 0x800786C4 @16@fn_slot0__21CCarEngineSoundRenderFv
