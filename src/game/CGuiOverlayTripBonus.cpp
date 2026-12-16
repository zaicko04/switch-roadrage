// The CGuiOverlayTripBonus TU: .text 0x80028B74-0x80029438, .data 0x80207C08-0x80207D10,
// .sdata 0x802A0CE8-0x802A0D18, .sdata2 0x802A9DC0-0x802A9DC8.
// UNIT-NOTE: the provisional unit CGuiOverlayTripBonus_2.cpp (0x80029424-0x80029438) is this
// TU's tail: the two IGuiSequencerCallback-in-CGuiOverlayTripBonus thunks and the weak inline
// OnStepUpdate they lead to. It #includes this file.
#include "game/CGuiOverlayTripBonus.h"
#include "game/CGameSettings.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): Scrooby::Drawable slot +0x58 (missing from the CGuiOverlay.h stand-ins). These
// mirror Group's layout (Group -> BoundedDrawable -> Drawable, all virtual bases).
#ifndef SCROOBY_TRANSLATE_TODO_GUI3
#define SCROOBY_TRANSLATE_TODO_GUI3
#ifdef PORT
#include "port/scrooby_iface.h"
namespace Scrooby {
typedef Drawable DrawableT;
typedef BoundedDrawable BoundedDrawableT;
typedef Group GroupT;
} // namespace Scrooby
#else
namespace Scrooby {
class DrawableT : public Drawable {
public:
    virtual void Translate(int x, int y); // +0x58
};
class BoundedDrawableT : public virtual DrawableT {
public:
    virtual void bvf08();
};
class GroupT : public virtual BoundedDrawableT {
public:
    virtual void gvf08();
};
} // namespace Scrooby
#endif // PORT
#endif
// end TODO(header)

// TODO(header): GUI sequencer step setters (0x800488A4-0x80048984)
#ifndef GAME_CGUISEQUENCERSTEP_EXT_TODO_GUI3
#define GAME_CGUISEQUENCERSTEP_EXT_TODO_GUI3
extern "C" void fn_800488A4(CGuiSequencerStep* step, int x0, int y0, int x1, int y1); // move
extern "C" void fn_800488E4(CGuiSequencerStep* step, float a, float b, float c, float d);
extern "C" void fn_80048930(CGuiSequencerStep* step, float from, float to); // fade
extern "C" void fn_80048948(CGuiSequencerStep* step, int flags);
extern "C" void fn_80048970(CGuiSequencerStep* step, IGuiSequencerCallback* callback);
#endif
// end TODO(header)

// TODO(header): TripManager fields not yet in CGuiOverlay.h; render engine (lbl_8026A700);
// CGuiHudScore::fn_8001F540 (static)
#ifndef GAME_TRIPMANAGER_EXT_TODO_GUI3
#define GAME_TRIPMANAGER_EXT_TODO_GUI3
struct TripManagerView {
    int GetStyle() { return m_style; }
    int GetRating() { return m_rating; }
    int GetBonus() { return m_bonus; }
    int GetUnk30() { return m_unk30; }
    int GetTimeBonus() { return m_timeBonus; }

    unsigned char m_pad0[0x24];
    int m_style;     // 0x24
    int m_rating;    // 0x28
    int m_bonus;     // 0x2C
    int m_unk30;     // 0x30
    int m_timeBonus; // 0x34
};
inline TripManagerView& GetTrip() {
    return *(TripManagerView*)&lbl_8026A434;
}
struct cRenderEngineView {
    unsigned char m_pad0[0x10C];
    int m_unk10C; // 0x10C (screen width?)
};
extern "C" cRenderEngineView lbl_8026A700;
#endif
class CGuiHudScore {
public:
    static void fn_8001F540(int points, int durationMs); // animate the HUD score by +points
};
extern "C" void fn_8006F3C8(int sound); // play a front-end sound
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector (radmath); unknown 8-byte type whose ctor sets its first word to -1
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

static const int kTripBonusId = 0x1B;

// 0x80028B74
CGuiOverlayTripBonus::CGuiOverlayTripBonus(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kTripBonusId) {
    m_screen->GetPage("OvBonus")->SetVisible(false);
}

// 0x80028C00
CGuiOverlayTripBonus::~CGuiOverlayTripBonus() {
}

// 0x80028C6C
void CGuiOverlayTripBonus::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x80028C8C
// NONMATCHING: register allocation only (the original gives this/page/text/shadow/bonus
// r31/r29/r28/r27/r26 in order of first assignment; here text/shadow/bonus outrank this).
void CGuiOverlayTripBonus::Reset() {
    Scrooby::Page* page = m_screen->GetPage("OvBonus");
    page->SetVisible(true);
    Scrooby::Text* text = page->GetText("txtBonus");
    Scrooby::Text* shadow = page->GetText("txtBonusShadow");
    CGuiSequencer* seq;
    int x;
    char buf[64];
    int bonus = GetTrip().GetBonus();
    int sound = 0x1A;
    switch (GetTrip().GetRating()) {
    case 1:
        sprintf(buf, lbl_8027ADAC.GetString(0x1F), bonus);
        text->SetColour(203, 53, 53);
        shadow->SetColour(230, 230, 230);
        sound = 0x1E;
        break;
    case 2:
        sprintf(buf, lbl_8027ADAC.GetString(0x20), bonus);
        text->SetColour(255, 255, 255);
        shadow->SetColour(16, 16, 16);
        sound = 0x1D;
        break;
    case 3:
        sprintf(buf, lbl_8027ADAC.GetString(0x21), bonus);
        text->SetColour(0, 255, 0);
        shadow->SetColour(16, 16, 16);
        sound = 0x1C;
        break;
    case 4:
        sprintf(buf, lbl_8027ADAC.GetString(0x22), bonus);
        text->SetColour(255, 255, 0);
        shadow->SetColour(16, 16, 16);
        sound = 0x1B;
        break;
    case 5:
        sprintf(buf, lbl_8027ADAC.GetString(0x23), bonus);
        text->SetColour(203, 53, 53);
        shadow->SetColour(230, 230, 230);
        sound = 0x1A;
        break;
    }
    text->SetString(0, buf);
    shadow->SetString(0, buf);
    fn_8006F3C8(sound);

    Scrooby::GroupT* group = (Scrooby::GroupT*)page->GetGroup("grpTripBonus");
    group->ResetTransform();
    group->SetAlpha(1.0f);
    x = lbl_8026A700.m_unk10C;
    group->Translate(x, 0);

    seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(group, 200, seq);
    fn_800488A4(step, x, 0, 0, 0);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 100, seq);
    fn_800488A4(step, 0, 25, 0, 0);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 100, seq);
    fn_800488A4(step, 25, 0, 0, 0);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 50, seq);
    fn_800488A4(step, 0, 10, 0, 0);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 50, seq);
    fn_800488A4(step, 10, 0, 0, 0);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 1500, seq);
    fn_80048970(step, this);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 500, seq);
    fn_800488E4(step, 1.0f, 0.0f, 1.0f, 0.0f);
    fn_800488A4(step, 0, -180, 0, 45);
    fn_80048930(step, 1.0f, 0.0f);
    fn_80048948(step, 0x1F);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x80029320
void CGuiOverlayTripBonus::OnStepDone() {
    int bonus = GetTrip().GetBonus();
    lbl_80269DA4.m_unk1C += bonus;
    CGuiHudScore::fn_8001F540(bonus, 500);
}

// 0x80029364
void CGuiOverlayTripBonus::Show() {
    HandleMessage(0x22, 0, 0);
}

// 0x8002939C
void CGuiOverlayTripBonus::Hide() {
    m_screen->GetPage("OvBonus")->SetVisible(false);
}

// 0x800293E8
// (the __sinit: header-level statics above)

// (merged from game/CGuiOverlayTripBonus_2.cpp)
// @rename 0x80029424 @40@OnStepDone__20CGuiOverlayTripBonusFv
// @rename 0x8002942C @40@OnStepUpdate__20CGuiOverlayTripBonusFfii
// @rename 0x80029434 OnStepUpdate__20CGuiOverlayTripBonusFfii
