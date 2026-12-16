// The CGuiOverlayTripTimer TU: .text 0x80029990-0x8002A1B0 (ending with the two
// IGuiSequencerCallback-in-CGuiOverlayTripTimer thunks and the weak inline OnStepUpdate),
// .data 0x80207E10-0x80207F18, .sdata 0x802A0D38, .sbss 0x802A8DD8, .sdata2 0x802A9DC8-0x802A9DD8.
// No __sinit. The provisional symbol fn_8002A1A4 (size 0xC) covers both the OnStepUpdate thunk
// and the weak inline OnStepUpdate after it, so match.py pairs the thunk at 65% (layout is exact).
#include "game/CGuiOverlayTripTimer.h"
#include "game/CGameSettings.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): Scrooby::Drawable slot +0x58 (missing from the CGuiOverlay.h stand-ins). These
// mirror Group's layout (Group -> BoundedDrawable -> Drawable, all virtual bases).
#ifndef SCROOBY_TRANSLATE_TODO_GUI3B
#define SCROOBY_TRANSLATE_TODO_GUI3B
#ifdef PORT
#include "port/scrooby_iface.h"
namespace Scrooby {
typedef Drawable DrawableT;
typedef BoundedDrawable BoundedDrawableT;
typedef Group GroupT;
typedef Drawable DrawableS;
typedef BoundedDrawable BoundedDrawableS;
typedef Group GroupS;
} // namespace Scrooby
#else
namespace Scrooby {
class DrawableT : public Drawable {
public:
    virtual void Translate(int x, int y); // +0x58
};
// Drawable with slot +0x3C known (same vtable as Drawable)
class DrawableS {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void ResetTransform(); // +0x24
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void SetScale(float x, float y, float z); // +0x3C (meaning guessed)
    virtual void SetAlpha(float alpha); // +0x40
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void SetVisible(bool visible); // +0x54
};
class BoundedDrawableS : public virtual DrawableS {
public:
    virtual void bvf08();
};
class GroupS : public virtual BoundedDrawableS {
public:
    virtual void gvf08();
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
extern "C" float lbl_802A917C; // seconds left on the current fare (Passenger unit)
// end TODO(header)

static const int kTripTimerId = 0x15;

bool CGuiOverlayTripTimer::s_noBonus;
#ifdef PORT
// CPresentationManager sets this through its GameCube name (extern "C" lbl_802A8DD8).
PORT_ALIAS("lbl_802A8DD8", "_ZN20CGuiOverlayTripTimer9s_noBonusE");
#endif

// 0x80029990
CGuiOverlayTripTimer::CGuiOverlayTripTimer(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kTripTimerId) {
    m_text = 0;
    m_flashing = false;
    s_noBonus = false;
    Scrooby::Page* page = m_screen->GetPage("TripTime");
    page->SetVisible(false);
    m_text = page->GetText("txtTripTimer");
}

// 0x80029A5C
CGuiOverlayTripTimer::~CGuiOverlayTripTimer() {
}

// 0x80029AC8
void CGuiOverlayTripTimer::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 2) {
        switch (message) {
        case 0:
            Update();
            break;
        }
    }
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x80029B48
void CGuiOverlayTripTimer::Reset() {
    m_shownSecs = -1;
    Scrooby::Page* page = m_screen->GetPage("TripTime");
    Scrooby::Group* group = page->GetGroup("grpTripTimer");
    m_text->SetColour(0, 128, 255);
    ((Scrooby::GroupS*)group)->ResetTransform();
    ((Scrooby::GroupS*)group)->SetAlpha(1.0f);
    ((Scrooby::GroupS*)group)->SetScale(0.0f, 0.0f, 0.0f);
    group->SetVisible(true);
    page->SetVisible(true);
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(group, 200, seq);
    fn_800488E4(step, 0.0f, 1.0f, 0.0f, 1.0f);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x80029D00
void CGuiOverlayTripTimer::Show() {
}

// 0x80029D04
void CGuiOverlayTripTimer::Hide() {
    Scrooby::Group* group = m_screen->GetPage("TripTime")->GetGroup("grpTripTimer");
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step;
    if (s_noBonus == true) {
        step = new CGuiSequencerStep(group, 200, seq);
        fn_800488E4(step, 1.0f, 0.0f, 1.0f, 0.0f);
        seq->AddStep(step);
    } else {
        step = new CGuiSequencerStep(group, 1500, seq);
        fn_80048970(step, this);
        seq->AddStep(step);
        step = new CGuiSequencerStep(group, 500, seq);
        fn_800488E4(step, 1.0f, 0.0f, 1.0f, 0.0f);
        fn_800488A4(step, 0, -95, 0, -50);
        fn_80048930(step, 1.0f, 0.0f);
        fn_80048948(step, 0x1F);
        seq->AddStep(step);
    }
    AddSequencer(seq);
}

// 0x80029EF4
void CGuiOverlayTripTimer::OnStepDone() {
    int bonus = GetTrip().GetUnk30();
    lbl_80269DA4.m_unk1C += bonus;
    CGuiHudScore::fn_8001F540(bonus, 500);
}

// 0x80029F38
void CGuiOverlayTripTimer::Update() {
    float secsLeft = lbl_802A917C;
    int secs = (int)secsLeft;
    if (m_shownSecs != secs) {
        char buf[40];
        int unused; // unknown 4-byte local (the frame size needs it)
        sprintf(buf, "%d", secs);
        m_text->SetString(0, buf);
        m_shownSecs = secs;
    }
    int ms = (int)(1000.0f * secsLeft);
    bool flash = false;
    if (ms < 11000 && ms > 5999) {
        int frac = ms % 1000;
        if (frac > 900 || (frac < 500 && frac > 400)) {
            flash = true;
        }
    } else if (ms < 6000 && ms > 2999) {
        int frac = ms % 1000;
        if (frac > 900 || (frac < 666 && frac > 566) || (frac < 333 && frac > 233)) {
            flash = true;
        }
    } else if (ms < 3000 && ms > 150) {
        int frac = ms % 1000;
        if (frac > 900 || (frac < 750 && frac > 650) || (frac < 500 && frac > 400) ||
            (frac < 250 && frac > 150)) {
            flash = true;
        }
    } else if (ms < 150) {
        flash = true;
    }
    if (flash != m_flashing) {
        if (flash == true) {
            m_flashing = true;
            m_text->SetColour(203, 53, 53);
            if ((unsigned int)lbl_8026A41C.m_timeMs > 11000) {
                fn_8006F3C8(0x2D);
            }
        } else {
            m_flashing = false;
            m_text->SetColour(0, 128, 255);
        }
    }
}

// @rename 0x8002A19C @40@OnStepDone__20CGuiOverlayTripTimerFv
// @rename 0x8002A1A4 @40@OnStepUpdate__20CGuiOverlayTripTimerFfii
// @rename 0x8002A1AC OnStepUpdate__20CGuiOverlayTripTimerFfii
