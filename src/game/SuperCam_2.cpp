// A second SuperCam source file (the event handling): .text 0x800A427C-0x800A4B0C (__sinit
// 0x800A4AB8), .data 0x80214E08-0x80214F58 (only HandleEvent's switch jump table).
// UNIT-NOTE: game/unk_800A4AB8.cpp (0x800A4AB8-0x800A4B0C) is this TU's __sinit; it #includes
// this file.
#include "game/EventListener.h"
#include "game/CGameSettings.h"
#include "game/CameraSpline.h"

extern "C" EventManager lbl_80269D84;

// TODO(header): CameraChain (game/CameraChain.cpp)
class CameraChain {
public:
    bool HasFlag(unsigned int flag) {
        bool result = true;
        if (m_flags != 0 && (m_flags & flag) < 1) {
            result = false;
        }
        return result;
    }

    unsigned char m_pad0[0x10];
    unsigned int m_flags; // 0x10
};
extern "C" void fn_800C00D4(CameraChain* self);
extern "C" void fn_800C02C0(CameraChain* self, int state, int arg);
// end TODO(header)

// TODO(header): per-player trigger volume tracker (game/TriggerVolumeTracker.cpp, stride 0x158)
struct TriggerVolumeTrackerUnk {
    unsigned char m_pad0[0x158];
};
extern "C" TriggerVolumeTrackerUnk lbl_8026AE9C[];
extern "C" void fn_800A9AA4(TriggerVolumeTrackerUnk* self, void* trigger);
inline TriggerVolumeTrackerUnk* GetTriggerTracker(int player) {
    TriggerVolumeTrackerUnk* tracker = &lbl_8026AE9C[player];
    return tracker;
}
// end TODO(header)

// TODO(header): data of event 0x42/0x43 (a trigger event)
struct SuperCamTriggerOwner {
    void*& GetTrigger() {
        void** trigger = &m_trigger;
        return *trigger;
    }

    unsigned char m_pad0[0x8];
    void* m_trigger; // 0x8
};
struct SuperCamTriggerState {
    bool IsSet(unsigned int bit) {
        unsigned int flags = m_flags;
        return (flags & bit) != 0;
    }

    unsigned int m_flags; // 0x0
    int m_player;         // 0x4
};
struct SuperCamTriggerEvent {
    SuperCamTriggerOwner* GetOwner() {
        SuperCamTriggerOwner* owner = m_owner;
        return owner;
    }
    SuperCamTriggerState* GetState() { return &m_state; }

    unsigned char m_pad0[0x30];
    SuperCamTriggerOwner* m_owner; // 0x30
    unsigned char m_pad34[0x4];
    SuperCamTriggerState m_state;  // 0x38
};
// data of event 1 (controller button state)
struct SuperCamButtonEvent {
    unsigned int m_previous; // 0x0
    unsigned int m_current;  // 0x4
};
// end TODO(header)

// TODO(header): SuperCam (game/SuperCam.cpp; vtable __vt__8SuperCam, size 0x130)
class SuperCam : public EventListener {
public:
    virtual ~SuperCam();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    void RegisterEvents();
    void UnregisterEvents();
    void fn_800A4A24();

    unsigned char m_pad8[0x7C];
    bool m_unk84;                         // 0x84
    unsigned char m_pad85[0x17];
    int m_unk9C;                          // 0x9C
    unsigned char m_padA0;
    bool m_unkA1;                         // 0xA1
    unsigned char m_padA2[0x2];
    CameraChain* m_chain;                 // 0xA4
    SuperCamTriggerEvent* m_trigger;      // 0xA8
    bool m_unkAC;                         // 0xAC
    bool m_unkAD;                         // 0xAD
    unsigned char m_padAE[0xA];
    int m_player;                         // 0xB8
    unsigned int m_buttons;               // 0xBC
    unsigned char m_padC0[0x8];
    int m_unkC8;                          // 0xC8
    unsigned char m_padCC[0x4];
    bool m_unkD0;                         // 0xD0
    bool m_unkD1;                         // 0xD1
    unsigned char m_padD2[0xF];
    bool m_unkE1;                         // 0xE1
};
extern "C" bool fn_800A280C(SuperCam* self, int chain);
// Header-level static of SuperCam.h (every TU including it has its own copy).
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static rmt::Vector s_superCamOffset(4.3f, 1.4f, -9.08f);

// 0x800A427C
void SuperCam::RegisterEvents() {
    lbl_80269D84.AddListener(this, 0x18, 0);
    lbl_80269D84.AddListener(this, 0x19, 0);
    lbl_80269D84.AddListener(this, 0x1C, 0);
    lbl_80269D84.AddListener(this, 0x1D, 0);
    lbl_80269D84.AddListener(this, 0x35, 0);
    lbl_80269D84.AddListener(this, 0x36, 0);
    lbl_80269D84.AddListener(this, 0x42, 0);
    lbl_80269D84.AddListener(this, 0x43, 0);
    lbl_80269D84.AddListener(this, 0x4B, 0);
    lbl_80269D84.AddListener(this, 0x4C, 0);
    lbl_80269D84.AddListener(this, 0x4D, 0);
    lbl_80269D84.AddListener(this, 0x1, 0);
    lbl_80269D84.AddListener(this, 0x37, 0);
    lbl_80269D84.AddListener(this, 0x38, 0);
    lbl_80269D84.AddListener(this, 0x16, 0);
    lbl_80269D84.AddListener(this, 0x17, 0);
    lbl_80269D84.AddListener(this, 0x4E, 0);
    lbl_80269D84.AddListener(this, 0x50, 0);
    lbl_80269D84.AddListener(this, 0x51, 0);
    lbl_80269D84.AddListener(this, 0x52, 0);
    lbl_80269D84.AddListener(this, 0x2C, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
}

// 0x800A446C
void SuperCam::UnregisterEvents() {
    lbl_80269D84.RemoveAll(this);
}

// 0x800A4498
void SuperCam::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x18:
        if (lbl_80269DA4.m_unk4 != 4) {
            if (m_chain == 0 || (!m_chain->HasFlag(0x10000000) && !m_chain->HasFlag(0x20000000))) {
                if (fn_800A280C(this, 0x1A)) {
                    fn_800C02C0(m_chain, 2, 0);
                }
            }
            m_unkA1 = true;
            m_unkD1 = true;
        }
        break;
    case 0x1C:
        if (lbl_80269DA4.m_unk4 != 4) {
            if (m_chain == 0 || (!m_chain->HasFlag(0x10000000) && !m_chain->HasFlag(0x20000000))) {
                if (fn_800A280C(this, 0x1B)) {
                    fn_800C02C0(m_chain, 2, 0);
                }
            }
            m_unkA1 = true;
            m_unkD1 = true;
        }
        break;
    case 0x19:
    case 0x1D:
        if (lbl_80269DA4.m_unk4 != 4) {
            fn_800A4A24();
            m_unkD1 = true;
        }
        break;
    case 0x35:
        break;
    case 0x36:
        if ((unsigned char)(int)data == lbl_80269DA4.fn_80017948(m_player)) {
            unsigned int button = (unsigned int)data & ~0xFF;
            if (button == 0x4000) {
                m_buttons = 0;
                break;
            }
            if (button == 0x100) {
                m_buttons &= ~0x800;
            }
            if (button == 0x200) {
                m_buttons &= ~0x1000;
            }
            if (button == 0x400) {
                m_buttons &= ~0x2000;
            }
            if (button == 0x800) {
                m_buttons &= ~0x100;
            }
            if (button == 0x1000) {
                m_buttons &= ~0x200;
            }
            if (button == 0x2000) {
                m_buttons &= ~0x400;
            }
            m_buttons |= button;
        }
        break;
    case 0x42: {
        SuperCamTriggerEvent* event = (SuperCamTriggerEvent*)data;
        SuperCamTriggerState* state = event->GetState();
        if (state->m_player == m_player && state->IsSet(1)) {
            if (m_unk9C == 0 || m_unk9C == 1) {
                m_trigger = event;
                m_unkD1 = true;
            }
        }
        break;
    }
    case 0x43: {
        SuperCamTriggerEvent* event = (SuperCamTriggerEvent*)data;
        SuperCamTriggerState* state = event->GetState();
        if (state->m_player == m_player && state->IsSet(1)) {
            if (m_unkAC) {
                fn_800A4A24();
                m_unkD1 = true;
            }
        }
        break;
    }
    case 0x4B:
        if (fn_800A280C(this, 0)) {
            fn_800C02C0(m_chain, 4, 0);
            m_unkD1 = true;
        }
        break;
    case 0x4C:
        if (m_chain != 0) {
            fn_800C02C0(m_chain, 3, 1);
        }
        break;
    case 0x4D:
        if (m_chain != 0) {
            fn_800C02C0(m_chain, 4, 0);
        }
        break;
    case 0x1: {
        SuperCamButtonEvent* event = (SuperCamButtonEvent*)data;
        if ((event->m_current & 0x400) || (event->m_previous & 0x400) ||
            (event->m_current & 0x180) || (event->m_previous & 0x180) ||
            (event->m_current & 0x40) || (event->m_previous & 0x40)) {
            break;
        }
        if (m_trigger != 0 || m_chain != 0) {
            fn_800A4A24();
            m_unkD1 = true;
        }
        break;
    }
    case 0x37:
        if ((int)data == lbl_80269DA4.fn_80017948(m_player)) {
            m_unkE1 = true;
        }
        break;
    case 0x38:
        if ((int)data == lbl_80269DA4.fn_80017948(m_player)) {
            m_unkE1 = false;
            m_unkD0 = true;
        }
        break;
    case 0x16:
        if (fn_800A280C(this, 0x1C)) {
            fn_800C02C0(m_chain, 2, 0);
            m_unkD1 = true;
            m_unk84 = false;
        }
        break;
    case 0x17:
        if (fn_800A280C(this, 0x1D)) {
            fn_800C02C0(m_chain, 5, 0);
            m_unkD1 = true;
            m_unk84 = false;
        }
        break;
    case 0x4E: {
        int chain = lbl_80269DA4.fn_800183D0() + 3;
        if (fn_800A280C(this, chain)) {
            fn_800C02C0(m_chain, 4, 0);
            m_unkD1 = true;
        }
        break;
    }
    case 0x50:
    case 0x51: {
        int chain = lbl_80269DA4.fn_800183D0() + 0x10;
        if (fn_800A280C(this, chain)) {
            fn_800C02C0(m_chain, 4, 0);
            m_unkD1 = true;
        }
        break;
    }
    case 0x52:
        if (fn_800A280C(this, 2)) {
            fn_800C02C0(m_chain, 4, 0);
            m_unkD1 = true;
        }
        break;
    case 0x2C:
        if (fn_800A280C(this, 0xF)) {
            fn_800C02C0(m_chain, 4, 0);
            m_unkD1 = true;
        }
        break;
    case 0x39:
        if (fn_800A280C(this, 0xD)) {
            fn_800C02C0(m_chain, 4, 0);
            m_unkD1 = true;
        }
        break;
    }
}

// 0x800A4A24
void SuperCam::fn_800A4A24() {
    if (m_chain != 0) {
        fn_800C00D4(m_chain);
    }
    m_chain = 0;
    m_unkAD = false;
    m_unkA1 = false;
    if (m_trigger != 0) {
        SuperCamTriggerEvent* trigger = m_trigger;
        m_trigger = 0;
        fn_800A9AA4(GetTriggerTracker(m_player), trigger->GetOwner()->GetTrigger());
    }
    m_unkAC = false;
    m_unkC8 = 1;
    m_unk84 = false;
    m_unkD0 = true;
}

// 0x800A4AB8

// (merged from game/unk_800A4AB8.cpp)
// @rename 0x800A4AB8 __sinit_SuperCam_2_cpp
