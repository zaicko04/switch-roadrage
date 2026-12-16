// The CPresentationManager TU: .text 0x8004EF4C-0x8004F888, .data 0x8020BEF0-0x8020C0D0,
// .sdata 0x802A18A0-0x802A18D0, .sbss 0x802A8F78-0x802A8F80. No __sinit.
#include "game/CPresentationManager.h"
#include "game/GameLoopInfo.h"

// TODO(header): CGuiSystem (only the call used here; see game/CGuiSystem.h)
class CGuiSystem {
public:
    virtual ~CGuiSystem();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    unsigned char m_pad4[0x68];
};
extern "C" CGuiSystem lbl_8026A1E4;

// TODO(header): TripManager (lbl_8026A434); only the fields read here
class TripManager {
public:
    unsigned char m_pad0[0x18];
    int m_unk18;    // 0x18
    unsigned char m_pad1C[0x8];
    int m_unk24;    // 0x24
    unsigned char m_pad28[0x5C];
};
extern "C" TripManager lbl_8026A434;
// end TODO(header)

extern "C" EventManager lbl_80269D84;
extern "C" bool lbl_802A8DD8;
extern "C" bool fn_8008BF7C(int id);

inline int GetGameMode() { return lbl_80269DA4.m_unk4; }
inline int GetTripUnk18() { return lbl_8026A434.m_unk18; }
inline int GetTripUnk24() { return lbl_8026A434.m_unk24; }

struct PresentationEventData {
    unsigned int m_unk0; // 0x0
    unsigned int m_unk4; // 0x4
};

// @data 0x802A18A0 s_time1
// @data 0x802A18A4 s_time2
// @data 0x802A18A8 s_time4
// @data 0x802A18AC s_time5
// @data 0x802A8F78 s_time3
// @data 0x802A8F7C s_unk
static float s_time1 = 1.4f;
static float s_time2 = 4.0f;
static float s_time4 = 4.0f;
static float s_time5 = 4.0f;
static float s_time3;
static bool s_unk;

// 0x8004EF4C
CPresentationManager::CPresentationManager() : m_unkC(true), m_timer(0.0f) {}

// 0x8004EFB4
CPresentationManager::~CPresentationManager() {}

// 0x8004F034
void CPresentationManager::Init() {
    lbl_80269D84.AddListener(this, 0x1, 0);
    lbl_80269D84.AddListener(this, 0x18, 0);
    lbl_80269D84.AddListener(this, 0x19, 0);
    lbl_80269D84.AddListener(this, 0x1c, 0);
    lbl_80269D84.AddListener(this, 0x20, 0);
    lbl_80269D84.AddListener(this, 0x1f, 0);
    lbl_80269D84.AddListener(this, 0xb, 0);
    lbl_80269D84.AddListener(this, 0x4d, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
    lbl_80269D84.AddListener(this, 0x29, 0);
    lbl_80269D84.AddListener(this, 0x2c, 0);
    lbl_80269D84.AddListener(this, 0x50, 0);
    lbl_80269D84.AddListener(this, 0x51, 0);
}

// 0x8004F22C
void CPresentationManager::OnUpdate(FlowServer*, int, unsigned int elapsedMs, unsigned int, unsigned int state, int) {
    if (state != 0x10) {
        return;
    }
    if (m_state == 8 || m_state == 7) {
        return;
    }
    switch (m_state) {
    case 0:
        if (GetGameMode() == 5) {
            m_timer = s_time4;
            m_state = 4;
            lbl_80269D84.TriggerEvent(0x4e, 0);
        } else if (GetGameMode() == 4) {
            m_timer = s_time5;
            m_state = 5;
            lbl_80269D84.TriggerEvent(0x52, 0);
        } else {
            m_timer = s_time1;
            m_state = 1;
            lbl_80269D84.TriggerEvent(0x4b, 0);
        }
        break;
    case 1:
        m_timer -= elapsedMs / 1000.0f;
        if (m_timer < 0.0f) {
            m_state = 2;
            m_timer = s_time2;
            lbl_80269D84.TriggerEvent(0x4c, 0);
        }
        break;
    case 2:
        m_timer -= elapsedMs / 1000.0f;
        if (m_timer < 0.0f) {
            m_state = 3;
            m_timer = s_time3;
            lbl_80269D84.TriggerEvent(0x4d, 0);
        }
        break;
    case 3:
    case 4:
    case 5:
        m_timer -= elapsedMs / 1000.0f;
        if (m_timer < 0.0f) {
            m_state = 6;
        }
        break;
    case 6:
        if (s_unk) {
            m_state = 7;
        } else {
            m_state = 8;
        }
        lbl_8026A1E4.HandleMessage(0x1f, 0x1d, 0);
        if (GetGameMode() == 2 && !lbl_80269DA4.fn_80017A8C(2)) {
            lbl_8026A1E4.HandleMessage(0x1f, 0x14, 0);
        }
        break;
    }
}

// 0x8004F4C8
void CPresentationManager::OnUpdate2(FlowServer*, int, unsigned int, unsigned int, unsigned int, unsigned int, int) {}

// 0x8004F4CC
void CPresentationManager::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x8004F4D0
bool CPresentationManager::OnInput(FlowServer*, int, unsigned int, unsigned int, int) {
    return true;
}

// 0x8004F4D8
void CPresentationManager::OnLeave(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x8004F4DC
void CPresentationManager::HandleEvent(int id, void* data, unsigned int) {
    PresentationEventData* event = (PresentationEventData*)data;
    switch (id) {
    case 0x4d:
        if (m_state != 8 && m_state != 6) {
            m_state = 6;
        }
        break;
    case 0x1:
        if ((event->m_unk4 & 0x10) && (event->m_unk0 & 0x480c)) {
            m_unkC = true;
            m_state = 0;
        }
        break;
    case 0x18:
        lbl_8026A1E4.HandleMessage(0x20, 0x14, 0);
        lbl_8026A1E4.HandleMessage(0x1f, 0x19, 0);
        break;
    case 0x19:
        if (GetGameMode() == 2) {
            lbl_8026A1E4.HandleMessage(0x1f, 0x15, 0);
            if (GetTripUnk24() == 2) {
                lbl_8026A1E4.HandleMessage(0x1f, 0x1a, 0);
                lbl_8026A1E4.HandleMessage(0x1f, 0x17, 0);
            } else if (GetTripUnk24() == 3) {
                lbl_8026A1E4.HandleMessage(0x1f, 0x1a, 0);
                lbl_8026A1E4.HandleMessage(0x1f, 0x18, 0);
            }
        }
        break;
    case 0x1c:
        if (GetGameMode() == 2) {
            lbl_8026A1E4.HandleMessage(0x20, 0x16, 0);
            lbl_802A8DD8 = false;
            lbl_8026A1E4.HandleMessage(0x20, 0x15, 0);
            if (GetTripUnk24() == 2) {
                lbl_8026A1E4.HandleMessage(0x20, 0x17, 0);
            } else if (GetTripUnk24() == 3) {
                lbl_8026A1E4.HandleMessage(0x20, 0x18, 0);
            }
            lbl_8026A1E4.HandleMessage(0x1f, 0x1b, 0);
            lbl_8026A1E4.HandleMessage(0x1f, 0x1c, 0);
        }
        break;
    case 0x20:
        if (GetGameMode() == 2) {
            lbl_802A8DD8 = true;
            lbl_8026A1E4.HandleMessage(0x20, 0x15, 0);
            if (GetTripUnk24() == 2) {
                lbl_8026A1E4.HandleMessage(0x20, 0x17, 0);
            } else if (GetTripUnk24() == 3) {
                lbl_8026A1E4.HandleMessage(0x20, 0x18, 0);
            }
        }
        break;
    case 0xb:
        if (GetGameMode() == 2 && !lbl_80269DA4.fn_80017A8C(2) && fn_8008BF7C(event->m_unk4) &&
            GetTripUnk18() != 4) {
            lbl_8026A1E4.HandleMessage(0x1f, 0x16, 0);
        }
        break;
    case 0x39:
        if (GetGameMode() == 2) {
            lbl_8026A1E4.HandleMessage(0x1f, 0x1e, 0);
        }
        break;
    case 0x29:
        lbl_8026A1E4.HandleMessage(0x1f, 0x20, 0);
        break;
    case 0x2c:
        lbl_8026A1E4.HandleMessage(0x1f, 0x1f, 0);
        break;
    case 0x1f:
        break;
    case 0x50:
    case 0x51:
        lbl_8026A1E4.HandleMessage(0x1f, 0x21, 0);
        break;
    }
}

// MI thunks emitted at the end of the TU
// @rename 0x8004F878 @4@HandleEvent__20CPresentationManagerFiPvUi
// @rename 0x8004F880 @4@__dt__20CPresentationManagerFv
