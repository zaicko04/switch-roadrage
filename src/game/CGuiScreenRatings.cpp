// The CGuiScreenRatings TU: .text 0x80044C40-0x800452D8, .data 0x8020A240-0x8020A360.
// UNIT-NOTE: game/CGuiScreenRatings_2.cpp (0x8004528C, the __sinit) and
// game/CGuiScreenRatings_3.cpp (0x800452C8-0x800452D8, the EventListener-in-CGuiScreenRatings
// thunks, emitted after the __sinit) belong to this TU; both #include this file.
#include "game/CGuiScreenRatings.h"
#include "game/CGameSettings.h"

// TODO(header): EventManager instance, NIS player and NIS view (see CGuiScreenBurnsNIS.cpp)
extern "C" EventManager lbl_80269D84;

struct CNisPlayer {
    unsigned char m_pad0[0x38];
};
extern "C" CNisPlayer lbl_8026A2CC;
extern "C" void fn_8004CE64(CNisPlayer* self, int unk);
extern "C" void fn_8004CEFC(CNisPlayer* self, int clip, int unk1, int unk2, int width, int height,
                            int unk3);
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
// end TODO(header)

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

// The money needed for each rating.
// @data 0x801FCC10 s_ratingThresholds
static const int s_ratingThresholds[10] = {0, 1, 1000, 3000, 5000, 7000, 10000, 12500, 15000, 0};

// 0x80044C40
CGuiScreenRatings::CGuiScreenRatings(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenBackground(screen, parent, 9) {
    m_rating = m_screen->GetPage("Rating")->GetText("mtxt_Rating");
}

// 0x80044CCC
CGuiScreenRatings::~CGuiScreenRatings() {
}

// 0x80044D44
void CGuiScreenRatings::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        switch (message) {
        case 0:
            if (m_waiting) {
                m_time += param1;
                if (m_time > 1900) {
                    m_rating->SetVisible(true);
                    m_waiting = false;
                }
            }
            if (m_nisDone && m_state == 2) {
                m_parent->HandleMessage(0x1E, 10, 0);
            }
            break;
        }
    }
    CGuiScreenBackground::HandleMessage(message, param1, param2);
}

// 0x80044E48
void CGuiScreenRatings::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x40:
        fn_8004D060(&lbl_8026A2CC);
        lbl_8026A700.GetUnk18()->m_unkA4 = false;
        m_nisDone = true;
        break;
    }
}

// 0x80044EA4
Scrooby::Drawable* CGuiScreenRatings::GetTitle() {
    return m_screen->GetPage("Rating")->GetSprite("TxtRatig");
}

// 0x80044F00
void CGuiScreenRatings::Reset() {
    fn_80032CAC(0);
    m_rating->SetVisible(false);
    m_rating->SetIndex(GetRating() - 1);
    m_waiting = false;
    m_nisDone = false;
    CGuiScreenBackground::Reset();
}

// 0x80044F88
void CGuiScreenRatings::Show() {
    lbl_80269D84.AddListener(this, 0x40, 0);
    Scrooby::Drawable* tv = m_screen->GetPage("Rating")->GetSprite("TVScreen");
    int x1;
    int y1;
    int x2;
    int y2;
    tv->GetBoundingBox(x1, y1, x2, y2);
    y1 *= 1.1f;
    y2 *= 1.1f;
    float top = 480.0f * y1 / lbl_8026A700.GetHeight();
    float bottom = 480.0f * y2 / lbl_8026A700.GetHeight();
    fn_8004CE64(&lbl_8026A2CC, 0);
    fn_8004CEFC(&lbl_8026A2CC, GetRating(), x1, top, x2, bottom, 0);
    m_waiting = true;
    m_time = 0;
    CGuiScreenBackground::Show();
}

// 0x80045184
void CGuiScreenRatings::Hide() {
    fn_8004D060(&lbl_8026A2CC);
    lbl_80269D84.RemoveAll(this);
    CGuiScreenBackground::Hide();
}

// 0x800451E0
int CGuiScreenRatings::GetRating() {
    int money = lbl_80269DA4.m_unk1C;
    int i;
    for (i = 0; i < 9; i++) {
        if (s_ratingThresholds[i] > money) {
            break;
        }
    }
    return i;
}

// @rename 0x8004528C __sinit_CGuiScreenRatings_cpp

// (merged from game/CGuiScreenRatings_2.cpp)
// @rename 0x8004528C __sinit_CGuiScreenRatings_cpp
// (merged from game/CGuiScreenRatings_3.cpp)
// @rename 0x800452C8 @64@HandleEvent__17CGuiScreenRatingsFiPvUi
// @rename 0x800452D0 @64@__dt__17CGuiScreenRatingsFv
