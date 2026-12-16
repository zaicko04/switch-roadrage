// The CGuiOverlayTripStyle TU: .text 0x80029438-0x80029990, .data 0x80207D10-0x80207E10.
// No __sinit.
#include "game/CGuiOverlayTripStyle.h"

// TODO(header): Scrooby multi-line text (same layout as Scrooby::Text; slot +0x18 selects the
// shown line). Not in the CGuiOverlay.h stand-ins yet.
#ifndef SCROOBY_MULTITEXT_TODO_GUI3
#define SCROOBY_MULTITEXT_TODO_GUI3
#ifdef PORT
#include "port/scrooby_iface.h"
namespace Scrooby {
typedef Text MultiText;
} // namespace Scrooby
#else
namespace Scrooby {
class MultiText : public virtual BoundedDrawable {
public:
    virtual void mvf08();
    virtual void mvf0C();
    virtual void mvf10();
    virtual void mvf14();
    virtual void SetIndex(int index); // +0x18
    virtual void mvf1C();
    virtual void mvf20();
    virtual void mvf24();
    virtual void SetString(int index, const char* str); // +0x28
    virtual void SetColour(int r, int g, int b); // +0x2C
};
} // namespace Scrooby
#endif // PORT
#endif
// end TODO(header)

// TODO(header): sound wrapper (CSoundWrapper_2 unit); TripManager style field
extern "C" void fn_8006F3C8(int sound);
struct TripStyleView {
    int GetStyle() { return m_style; }

    unsigned char m_pad0[0x24];
    int m_style; // 0x24
};
inline TripStyleView& GetTripStyle() {
    return *(TripStyleView*)&lbl_8026A434;
}
// end TODO(header)

static const int kTripStyleId = 0x1A;

// 0x80029438
CGuiOverlayTripStyle::CGuiOverlayTripStyle(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kTripStyleId) {
    m_screen->GetPage("OvTripSt")->SetVisible(false);
}

// 0x800294B4
CGuiOverlayTripStyle::~CGuiOverlayTripStyle() {
}

// 0x80029518
void CGuiOverlayTripStyle::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x80029538
// NONMATCHING: register allocation only (group gets r29 here, r27 in the original).
void CGuiOverlayTripStyle::Reset() {
    Scrooby::Page* page = m_screen->GetPage("OvTripSt");
    page->SetVisible(true);
    Scrooby::Group* group;
    Scrooby::MultiText* text = (Scrooby::MultiText*)page->GetText("mtxtTripStyle");
    Scrooby::MultiText* text2 = (Scrooby::MultiText*)page->GetText("mtxtTripStyle2");
    Scrooby::MultiText* shadow = (Scrooby::MultiText*)page->GetText("mtxtTripStyleShadow");
    Scrooby::MultiText* shadow2 = (Scrooby::MultiText*)page->GetText("mtxtTripStyleShadow2");
    if (GetTripStyle().GetStyle() == 2) {
        text->SetColour(255, 255, 255);
        text2->SetColour(255, 255, 255);
        shadow->SetColour(0, 0, 0);
        shadow2->SetColour(0, 0, 0);
        text->SetIndex(1);
        text2->SetIndex(1);
        shadow->SetIndex(1);
        shadow2->SetIndex(1);
    } else if (GetTripStyle().GetStyle() == 3) {
        text->SetColour(203, 53, 53);
        text2->SetColour(203, 53, 53);
        shadow->SetColour(230, 230, 230);
        shadow2->SetColour(230, 230, 230);
        text->SetIndex(0);
        text2->SetIndex(0);
        shadow->SetIndex(0);
        shadow2->SetIndex(0);
    }
    fn_8006F3C8(0x19);
    group = page->GetGroup("grpTripStyle");
    group->SetVisible(false);
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(group, 200, seq);
    step->SetVisible(true);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 600, seq);
    step->SetVisible(false);
    seq->AddStep(step);
    seq->m_unk24 = 2;
    seq->m_unk20 = 2;
    AddSequencer(seq);
}

// 0x80029908
void CGuiOverlayTripStyle::Show() {
    HandleMessage(0x22, 0, 0);
}

// 0x80029940
void CGuiOverlayTripStyle::Hide() {
    m_screen->GetPage("OvTripSt")->SetVisible(false);
}
