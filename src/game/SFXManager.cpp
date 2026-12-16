// The SFXManager TU: .text 0x80062D34-0x8006355C, .data 0x8020DD98-0x8020DE0C,
// sdata2 0x802AA2B8-0x802AA2C8.
// UNIT-NOTE: game/SFXManager_2.cpp (0x80063500-0x8006353C) is this TU's __sinit and
// game/SFXManager_3.cpp (0x8006353C-0x8006355C) holds the EventListener thunks and the weak
// OnUpdate2 / GetName; both #include this file.
#include "game/SFXManager.h"
#include "game/TireSFX.h"
#include "game/Horizon.h"
#include "game/ParticleEffects.h"
#include "game/DrawTrigger.h"
#include "game/CGameSettings.h"

// TODO(header): rmt::Matrix row access (radmath)
inline const rmt::Vector& Row3(const rmt::Matrix& m) { return *(const rmt::Vector*)m.m[3]; }
// end TODO(header)

#include "game/cViewDisplay.h"
extern "C" cRenderEngine lbl_8026A700;
inline cViewDisplay* GetPlayerView(int i) { return lbl_8026A700.m_playerViews[i]; }

// TODO(header): shadow renderer (CPrimGroupShadow TU: ctor 0x800BE07C, size 0x3C; game/CPrimGroupShadow.h
// clashes with this TU's pddi stand-ins)
class ShadowRenderable : public IRenderable {
public:
    ShadowRenderable();
    virtual ~ShadowRenderable();
    virtual void Display();
    unsigned char m_pad4[0x38];
};
// end TODO(header)
#include "game/AnimatingObject.h"

// TODO(header): world grid query (lbl_8026A92C), the players, the event payload
struct cGridManager;
extern "C" cGridManager lbl_8026A92C;
extern "C" void fn_8005D0C4(cGridManager* grid, unsigned int flags,
                            void (*callback)(unsigned int data, CellObject* object),
                            unsigned int data, int unk1, int unk2, float x, float z, float radius);
struct VehiclePart {
    unsigned char m_pad0[0x84];
    rmt::Matrix m_transform; // 0x84
};
struct Vehicle {
    unsigned char m_pad0[0x120];
    VehiclePart* m_part; // 0x120
};
struct Player {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" Player lbl_8026AA48[2];
extern "C" EventManager lbl_80269D84;
extern "C" DrawTrigger lbl_80277874;
struct CollisionEvent {
    unsigned char m_pad0[0x38];
    unsigned int m_flags; // 0x38
};
// end TODO(header)

// TODO(header): CGameSettings helper (number of human players)
inline int GetNumPlayers() {
    int n = lbl_80269DA4.fn_8001825C();
    return n;
}
// end TODO(header)

// TODO(header): Pure3D particle settings
extern "C" bool lbl_802A997C;
extern "C" int lbl_802A995C;
// end TODO(header)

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

// 0x80062D34
SFXManager::SFXManager() {
    m_elapsed = 0;
    lbl_802A997C = true;
    lbl_802A995C = 1000;
}

// 0x80062DA4
SFXManager::~SFXManager() {}

// 0x80062E24
void SFXManager::Init() {}

// 0x80062E28
void SFXManager::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x42: {
        CollisionEvent* event = (CollisionEvent*)data;
        if (!lbl_80269DA4.fn_80017A8C(8) && !(event->m_flags & 0x10000) &&
            !(event->m_flags & 0x20000)) {
            if (event->m_flags & 0x40000) {
                return;
            }
            // Whatever followed was compiled out; an unused local keeps the original frame size.
            int unused;
        }
        break;
    }
    }
}

static void UpdateShadow(unsigned int elapsed, CellObject* object);

// 0x80062E8C
void SFXManager::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                          unsigned int mask, int userData) {
    m_elapsed += elapsed;
    if ((unsigned char)frame) {
        m_skidMarks->Update(m_elapsed);
        m_horizon->Update(m_elapsed);
        m_particles->Update(m_elapsed);
        m_tireSFX->Update(m_elapsed);
        for (int i = 0; i < GetNumPlayers(); i++) {
            rmt::Matrix transform = lbl_8026AA48[i].m_vehicle->m_part->m_transform;
            rmt::Vector pos = Row3(transform);
            fn_8005D0C4(&lbl_8026A92C, 0x800000, UpdateShadow, m_elapsed, 0, 0, pos.x, pos.z, 300.0f);
        }
        m_elapsed = 0;
    }
}

// 0x80062FF0
void SFXManager::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    char unused[0x20]; // frame filler (0x20 bytes the original reserves; source unknown)
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        m_skidMarks = new SkidMark;
        m_horizon = new Horizon;
        m_particles = new ParticleEffects;
        m_tireSFX = new TireSFX;
        m_shadows = new ShadowRenderable;
        lbl_8026A700.CreatePlayerView(0);
        m_skidMarkHandles[0] = GetPlayerView(0)->Add(m_skidMarks, 10, 0x13F0);
        m_tireSFXHandles[0] = GetPlayerView(0)->Add(m_tireSFX, 9, 0x13F0);
        m_horizonHandles[0] = GetPlayerView(0)->Add(m_horizon, 14, 0x13F0);
        m_particleHandles[0] = GetPlayerView(0)->Add(m_particles, 9, 0x13F0);
        m_shadowHandles[0] = GetPlayerView(0)->Add(m_shadows, 6, 0x13F0);
        if (GetNumPlayers() == 2) {
            lbl_8026A700.CreatePlayerView(1);
            m_skidMarkHandles[1] = GetPlayerView(1)->Add(m_skidMarks, 10, 0x13F0);
            m_tireSFXHandles[1] = GetPlayerView(1)->Add(m_tireSFX, 9, 0x13F0);
            m_horizonHandles[1] = GetPlayerView(1)->Add(m_horizon, 14, 0x13F0);
            m_particleHandles[1] = GetPlayerView(1)->Add(m_particles, 9, 0x13F0);
            m_shadowHandles[1] = GetPlayerView(1)->Add(m_shadows, 6, 0x13F0);
        }
        lbl_80269D84.AddListener(this, 0x42, 0);
    }
}

// 0x80063214
bool SFXManager::OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        m_horizon->Load();
        m_skidMarks->Load();
        m_particles->Load();
        m_tireSFX->Load();
        lbl_80277874.Load();
    }
    return true;
}

// 0x8006327C
void SFXManager::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    char unused[0x20]; // frame filler (0x20 bytes the original reserves; source unknown)
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        GetPlayerView(0)->Remove(m_skidMarkHandles[0]);
        GetPlayerView(0)->Remove(m_tireSFXHandles[0]);
        GetPlayerView(0)->Remove(m_horizonHandles[0]);
        GetPlayerView(0)->Remove(m_particleHandles[0]);
        GetPlayerView(0)->Remove(m_shadowHandles[0]);
        if (GetNumPlayers() == 2) {
            GetPlayerView(1)->Remove(m_skidMarkHandles[1]);
            GetPlayerView(1)->Remove(m_tireSFXHandles[1]);
            GetPlayerView(1)->Remove(m_horizonHandles[1]);
            GetPlayerView(1)->Remove(m_particleHandles[1]);
            GetPlayerView(1)->Remove(m_shadowHandles[1]);
        }
        m_horizon->Unload();
        m_skidMarks->Unload();
        m_particles->Unload();
        m_tireSFX->Unload();
        delete m_skidMarks;
        m_skidMarks = 0;
        delete m_horizon;
        m_horizon = 0;
        delete m_particles;
        m_particles = 0;
        delete m_tireSFX;
        m_tireSFX = 0;
        delete m_shadows;
        m_shadows = 0;
        lbl_80277874.Unload();
        lbl_80269D84.RemoveListener(this, 0x42);
    }
}

// 0x80063474
void SFXManager::OnHit(tWorldObject* object, const rmt::Vector& pos) {
    m_particles->OnHit(object, pos);
}

// 0x80063498
// NONMATCHING: regalloc (the original keeps elapsed in r3 until the call and uses r4/r5 for the
// engine/object; ours copies elapsed to r5 at entry) and an 8-byte smaller frame (an unused int
// fixes the frame but not the regalloc; inline-helper / local-pointer variants tried)
static void UpdateShadow(unsigned int elapsed, CellObject* object) {
    if (object->m_flags & 0x800000) {
        AnimatingObject* caster = (AnimatingObject*)object->m_object;
        int frame = lbl_8026A700.m_frame;
        if (frame != caster->m_frame) {
            caster->Update(elapsed);
            caster->m_frame = frame;
        }
    }
}

// (merged from game/SFXManager_2.cpp)
// @rename 0x80063500 __sinit_SFXManager_cpp
// @rename 0x8006353C @4@HandleEvent__10SFXManagerFiPvUi
// @rename 0x80063544 @4@__dt__10SFXManagerFv
// @rename 0x8006354C OnUpdate2__10SFXManagerFP10FlowServeriUiUiUiUii
// @rename 0x80063550 GetName__10SFXManagerFv
