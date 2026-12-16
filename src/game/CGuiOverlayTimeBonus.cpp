// The CGuiOverlayTimeBonus TU: .text 0x80028444-0x80028B74, .data 0x80207AE8-0x80207C08,
// .sdata 0x802A0CC0-0x802A0CF0 (RTTI), .sdata2 0x802A9DB8-0x802A9DC0.
// UNIT-NOTE: the provisional unit CGuiOverlayTimeBonus_2.cpp (0x80028B60-0x80028B74) is this
// TU's tail: the two IGuiSequencerCallback-in-CGuiOverlayTimeBonus thunks and the weak inline
// OnStepUpdate they lead to. It #includes this file.
#include "game/CGuiOverlayTimeBonus.h"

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
// CGuiHudTimer::fn_8001EB0C (static)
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
class CGuiHudTimer {
public:
    static void fn_8001EB0C(int seconds, int durationMs); // animate the HUD timer by +seconds
};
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

static const int kTimeBonusId = 0x1C;

// 0x80028444
CGuiOverlayTimeBonus::CGuiOverlayTimeBonus(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kTimeBonusId) {
    m_screen->GetPage("TimePlus")->SetVisible(false);
}

// 0x800284D4
CGuiOverlayTimeBonus::~CGuiOverlayTimeBonus() {
}

// 0x80028540
void CGuiOverlayTimeBonus::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x80028560
void CGuiOverlayTimeBonus::Reset() {
    int bonus = GetTrip().GetTimeBonus();
    if (bonus != 0) {
        Scrooby::Page* page = m_screen->GetPage("TimePlus");
        page->SetVisible(true);
        CGuiSequencer* seq;
        int x;
        Scrooby::Text* text = page->GetText("txtTimeBonus");
        Scrooby::Text* shadow = page->GetText("txtTimeBonusShadow");
        char buf[64];
        int unused; // unknown 4-byte local (the buf offset needs it)
        if (bonus == 1) {
            sprintf(buf, lbl_8027ADAC.GetString(0x1D), bonus);
        } else {
            sprintf(buf, lbl_8027ADAC.GetString(0x1E), bonus);
        }
        text->SetString(0, buf);
        shadow->SetString(0, buf);
        text->SetColour(255, 255, 255);
        shadow->SetColour(0, 0, 0);
        Scrooby::GroupT* group = (Scrooby::GroupT*)page->GetGroup("grpTimeBonus");
        group->SetVisible(true);
        group->SetAlpha(1.0f);
        x = -lbl_8026A700.m_unk10C;
        group->Translate(x, 0);

        seq = new CGuiSequencer(this);
        CGuiSequencerStep* step = new CGuiSequencerStep(group, 200, seq);
        fn_800488A4(step, x, 0, 0, 0);
        seq->AddStep(step);
        step = new CGuiSequencerStep(group, 100, seq);
        fn_800488A4(step, 0, -25, 0, 0);
        seq->AddStep(step);
        step = new CGuiSequencerStep(group, 100, seq);
        fn_800488A4(step, -25, 0, 0, 0);
        seq->AddStep(step);
        step = new CGuiSequencerStep(group, 50, seq);
        fn_800488A4(step, 0, -10, 0, 0);
        seq->AddStep(step);
        step = new CGuiSequencerStep(group, 50, seq);
        fn_800488A4(step, -10, 0, 0, 0);
        seq->AddStep(step);
        step = new CGuiSequencerStep(group, 2000, seq);
        fn_80048970(step, this);
        seq->AddStep(step);
        step = new CGuiSequencerStep(group, 500, seq);
        fn_800488E4(step, 1.0f, 0.0f, 1.0f, 0.0f);
        fn_800488A4(step, 0, -180, 0, 150);
        fn_80048930(step, 1.0f, 0.0f);
        fn_80048948(step, 0x1F);
        seq->AddStep(step);
        AddSequencer(seq);
    }
}

// 0x80028A48
void CGuiOverlayTimeBonus::OnStepDone() {
    int bonus = GetTrip().GetTimeBonus();
    if (bonus != 0) {
        lbl_8026A41C.m_timeMs += bonus * 1000;
        CGuiHudTimer::fn_8001EB0C(bonus, 500);
    }
}

// 0x80028A9C
void CGuiOverlayTimeBonus::Show() {
    HandleMessage(0x22, 0, 0);
}

// 0x80028AD4
void CGuiOverlayTimeBonus::Hide() {
    m_screen->GetPage("TimePlus")->SetVisible(false);
}

// 0x80028B24
// (the __sinit: header-level statics above)

// (merged from game/CGuiOverlayTimeBonus_2.cpp)
// @rename 0x80028B60 @40@OnStepDone__20CGuiOverlayTimeBonusFv
// @rename 0x80028B68 @40@OnStepUpdate__20CGuiOverlayTimeBonusFfii
// @rename 0x80028B70 OnStepUpdate__20CGuiOverlayTimeBonusFfii
