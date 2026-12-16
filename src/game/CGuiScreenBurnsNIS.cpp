// The CGuiScreenBurnsNIS TU: .text 0x80032DF8-0x800332D8, .data 0x802086B8-0x80208778, .sdata
// 0x802A0E98-0x802A0EC0, .sbss 0x802A8E10.
// UNIT-NOTE: game/CGuiScreenBurnsNIS_2.cpp (0x8003328C, the __sinit) and game/CGuiScreenBurnsNIS_3.cpp
// (0x800332C8-0x800332D8, the EventListener-in-CGuiScreenBurnsNIS thunks, emitted after the
// __sinit) belong to this TU; both #include this file.
#include "game/CGuiScreenBurnsNIS.h"
#include "game/CGameSettings.h"
#include "game/GameLoopInfo.h"

// TODO(header): globals used here
extern "C" EventManager lbl_80269D84;
extern "C" GameLoop lbl_80269D14;
extern "C" int lbl_802A13E0; // the front end's next mode/screen selector

// NIS (movie) player, global instance lbl_8026A2CC
struct CNisPlayer {
    unsigned char m_pad0[0x38];
};
extern "C" CNisPlayer lbl_8026A2CC;
extern "C" void fn_8004CE64(CNisPlayer* self, int unk);
extern "C" void fn_8004CEFC(CNisPlayer* self, int clip, int unk1, int unk2, int width, int height,
                            int unk3);
extern "C" void fn_8004CF98(CNisPlayer* self, int firstClip, int lastClip, int unk1, int unk2,
                            int width, int height, int unk3);
extern "C" void fn_8004D060(CNisPlayer* self);

struct cRenderEngineNisView {
    struct Unk18 {
        unsigned char m_pad0[0xA4];
        bool m_unkA4; // 0xA4
    };
    unsigned char m_pad0[0x18];
    Unk18* m_unk18;               // 0x18
    unsigned char m_pad1C[0xF0];
    int m_width;                  // 0x10C
    int m_height;                 // 0x110

    Unk18* GetUnk18() { return m_unk18; }
    int GetWidth() { return m_width; }
    int GetHeight() { return m_height; }
};
extern "C" cRenderEngineNisView lbl_8026A700;

struct UnkFrontEndInfoNis {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" UnkFrontEndInfoNis lbl_8026A1E4;

struct UnkNisInfo {
    unsigned char m_pad0[0x24];
    int m_unk24; // 0x24
};
extern "C" UnkNisInfo lbl_8026ADCC;

extern "C" void fn_8006F5B0();
extern "C" void fn_8006F588();
// end TODO(header)

inline int GetGameMode() {
    return *(int*)lbl_80269DA4.m_pad2EC;
}

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector, unknown 8-byte handle
#include "radmath/radmath.hpp"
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

// 0x80032DF8
CGuiScreenBurnsNIS::CGuiScreenBurnsNIS(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreen(screen, parent, 0xC) {
    m_finished = false;
}

// 0x80032E58
CGuiScreenBurnsNIS::~CGuiScreenBurnsNIS() {
}

// 0x80032ED0
void CGuiScreenBurnsNIS::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        switch (message) {
        case 0:
            switch (m_nisState) {
            case 0:
                if (lbl_80269DA4.fn_80017A8C(0x10000000)) {
                    if (m_finished) {
                        m_finished = false;
                        m_clip++;
                        if (m_clip == 0x16) {
                            Exit();
                        } else {
                            fn_8004CEFC(&lbl_8026A2CC, m_clip, 0, 0, m_width, m_height, 0);
                        }
                    }
                } else if (m_finished) {
                    if (GetGameMode() == 3) {
                        fn_8006F5B0();
                        lbl_8026ADCC.m_unk24 = 1;
                        lbl_80269D14.PushState(0x4000, false);
                        m_nisState = 1;
                    } else {
                        Exit();
                    }
                }
                break;
            case 1:
                if (lbl_80269D14.GetState() != 0x4000) {
                    fn_8006F588();
                    Exit();
                }
                break;
            }
            break;
        }
    }
    CGuiScreen::HandleMessage(message, param1, param2);
}

// 0x80033040
void CGuiScreenBurnsNIS::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x40:
        fn_8004D060(&lbl_8026A2CC);
        lbl_8026A700.GetUnk18()->m_unkA4 = false;
        m_finished = true;
        break;
    }
}

// 0x8003309C
void CGuiScreenBurnsNIS::Reset() {
    m_nisState = 0;
    lbl_8026A1E4.m_unk28 = false;
    lbl_80269D84.AddListener(this, 0x40, 0);
    fn_8004CE64(&lbl_8026A2CC, 0);
    m_width = lbl_8026A700.GetWidth();
    m_height = lbl_8026A700.GetHeight();
    if (lbl_80269DA4.fn_80017A8C(0x10000000)) {
        m_clip = 0xB;
        m_finished = true;
    } else {
        m_finished = false;
        if (GetGameMode() == 3) {
            fn_8004CEFC(&lbl_8026A2CC, 0x17, 0, 0, m_width, m_height, 0);
        } else {
            fn_8004CF98(&lbl_8026A2CC, 0xB, 0x16, 0, 0, m_width, m_height, 0);
        }
    }
}

// 0x800331C0
void CGuiScreenBurnsNIS::Show() {
}

// 0x800331C4
void CGuiScreenBurnsNIS::Hide() {
    lbl_80269D84.RemoveAll(this);
}

// 0x800331FC
void CGuiScreenBurnsNIS::Exit() {
    int screen;
    switch (GetGameMode()) {
    case 0:
        lbl_802A13E0 = 2;
        screen = 0x10;
        break;
    case 1:
        screen = 0xD;
        break;
    case 2:
        screen = 0xE;
        break;
    case 3:
        screen = 0x12;
        break;
    }
    m_parent->HandleMessage(0x1E, screen, 0);
}

// @rename 0x8003328C __sinit_CGuiScreenBurnsNIS_cpp
// @rename 0x800332C8 @56@HandleEvent__18CGuiScreenBurnsNISFiPvUi
// @rename 0x800332D0 @56@__dt__18CGuiScreenBurnsNISFv

// (merged from game/CGuiScreenBurnsNIS_3.cpp)
// @rename 0x800332C8 @56@HandleEvent__18CGuiScreenBurnsNISFiPvUi
// @rename 0x800332D0 @56@__dt__18CGuiScreenBurnsNISFv
// @rename 0x8003328C __sinit_CGuiScreenBurnsNIS_cpp
