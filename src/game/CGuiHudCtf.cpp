// UNIT-NOTE: this provisional unit (0x8001BF0C-0x8001D4A0) holds two real TUs:
//  - the CGuiEntity TU: .text 0x8001BF0C-0x8001BF74 (ctor, dtor, SetParent), .data
//    0x80205FF0-0x80206010 ("CGuiEntity" + its vtable); no __sinit.
//  - the CGuiHudCtf TU: .text 0x8001BF74-0x8001D4A0, .data 0x80206010-0x80206258, .sdata
//    0x802A0778-0x802A0785 ("CtfHud", "$ %d"), .sdata2 0x802A9CB8-0x802A9CD0; no __sinit (it does
//    not include the header with the usual statics). The last two functions are the
//    EventListener-in-CGuiHudCtf thunks.
// Both are kept in this file because the tool compiles one object per unit.
#include "game/CGameSettings.h"
#include "game/EventListener.h"
#include "game/TextBible.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): CGuiEntity (the CGuiEntity TU is the first part of this unit)
class CGuiEntity {
public:
    CGuiEntity(CGuiEntity* parent);
    virtual ~CGuiEntity();
    void fn_8001BF6C(CGuiEntity* parent);

    CGuiEntity* m_parent; // 0x4
};
// end TODO(header)

// TODO(header): CGuiWindow (implemented at 0x8004BFA8-0x8004C2D0)
class CGuiSequencer;

class CGuiWindow : public CGuiEntity {
public:
    CGuiWindow(int id, CGuiEntity* parent);  // fn_8004BFA8
    virtual ~CGuiWindow();                   // fn_8004C018
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // fn_8004C0A0
    virtual void Update() = 0;
    virtual void vf10() = 0;
    virtual void vf14() = 0;
    void fn_8004C288(CGuiSequencer* sequencer);

    int m_state;                  // 0x8
    unsigned char m_padC[0x18];   // 0xC
};
// end TODO(header)

// TODO(header): Scrooby (front-end library) stand-ins. Page elements use virtual inheritance:
// word 0 is the virtual-base pointer, the element's own vtable pointer is at +4.
#include "radmath/radmath.hpp"
#ifdef PORT
#include "port/scrooby_iface.h"
namespace Scrooby {
struct Colour {
    Colour(int r, int g, int b) { m_value = 0xFF000000 | (r << 16) | (g << 8) | b; }
    operator tColour() const { tColour c; c.c = m_value; return c; }
    unsigned int m_value;
};
typedef rmt::Matrix Matrix;
typedef Screen Project; // GetPage(const char*) at +0x10 is the Screen interface's
} // namespace Scrooby
#else
namespace Scrooby {
struct Colour {
    Colour(int r, int g, int b) { m_value = 0xFF000000 | (r << 16) | (g << 8) | b; }
    unsigned int m_value;
};

typedef rmt::Matrix Matrix; // Identity() is rmt's 0x801A1F58

class Drawable {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Scale(float scale);                 // +0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void SetPosition(int x, int y);          // +0x48
    virtual void SetTransform(const Matrix& m);      // +0x4C
    virtual void vf50();
    virtual void SetVisible(bool visible);           // +0x54
    virtual void Translate(int x, int y);            // +0x58
};

class BoundedDrawable : public virtual Drawable {
public:
    virtual void SetPivot(int x, int y);                         // +0x8
    virtual void vf0C();
    virtual void vf10();
    virtual void GetBoundingBoxSize(int& width, int& height);   // +0x14
};

class Text : public virtual BoundedDrawable {
public:
    virtual void vf08();
    virtual void SetColour(Colour colour);                // +0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void SetString(int index, const char* str);  // +0x28
};

class Sprite : public virtual BoundedDrawable {
public:
    virtual void vf08();
};

class Group : public virtual BoundedDrawable {
public:
    virtual void vf08();
};

class Polygon : public virtual Drawable {
public:
    virtual void vf08();
};

class Layer : public virtual Drawable {
public:
    virtual void vf08();
};

class PageBase {};

class Page : public virtual PageBase {
public:
    virtual void vf08();
    virtual Sprite* GetSprite(const char* name);    // +0xC
    virtual void vf10();
    virtual Text* GetText(const char* name);        // +0x14
    virtual void vf18();
    virtual Group* GetGroup(const char* name);      // +0x1C
    virtual void vf20();
    virtual Polygon* GetPolygon(const char* name);  // +0x24
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual Layer* GetLayer(const char* name);      // +0x40
};

class Project : public virtual PageBase {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual Page* GetPage(const char* name);        // +0x10
};
} // namespace Scrooby
#endif // PORT

// end TODO(header)

// TODO(header): GUI sequencer (0x80048218-0x80048938)
class CGuiSequencer {
public:
    CGuiSequencer(void* owner);
    unsigned char m_pad0[0x29];
    bool m_unk29; // 0x29
    unsigned char m_pad2A[2];
};
extern "C" void fn_80048218(CGuiSequencer* self, void* owner);
extern "C" void fn_80048474(CGuiSequencer* self, void* step); // add step
extern "C" void fn_800484D8(CGuiSequencer* self);             // start

class CGuiSequencerStep {
public:
    CGuiSequencerStep(Scrooby::Drawable* drawable, int duration, CGuiSequencer* sequencer);
    unsigned char m_pad0[0x74];
};
extern "C" void fn_80048758(CGuiSequencerStep* self, Scrooby::Drawable* drawable, int duration,
                            CGuiSequencer* sequencer);
extern "C" void fn_800488A4(CGuiSequencerStep* self, int x, int y, int unk1, int unk2); // move
extern "C" void fn_8004891C(CGuiSequencerStep* self, bool visible);

inline CGuiSequencer::CGuiSequencer(void* owner) {
    fn_80048218(this, owner);
}

// end TODO(header)

// TODO(header): CTF manager (lbl_8026A4B8), sound
struct CtfManagerView {
    unsigned char m_pad0[0x30];
    int m_scores[2];      // 0x30
    bool m_unk38;         // 0x38
    unsigned char m_pad39[7];
    int m_flagCarrier;    // 0x40
};
extern "C" CtfManagerView lbl_8026A4B8;
extern "C" void fn_8006F3C8(int id);
extern "C" EventManager lbl_80269D84;
// end TODO(header)

class CGuiHudCtf : public CGuiWindow, public EventListener {
public:
    CGuiHudCtf(Scrooby::Project* project, CGuiEntity* parent);
    virtual ~CGuiHudCtf();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void Update();
    virtual void vf10();
    virtual void vf14();
    void SetScore(int player, int score);
    void ShowMessage(int player, const char* text, const Scrooby::Colour& colour, bool showIcons);

    Scrooby::Project* m_project;          // 0x2C
    Scrooby::Layer* m_scoreLayer[2];      // 0x30
    Scrooby::Text* m_scoreText[2];        // 0x38
    Scrooby::Text* m_scoreShadow[2];      // 0x40
    Scrooby::Layer* m_flagLayer[2];       // 0x48
    Scrooby::Sprite* m_flagIndicator[2];  // 0x50
    Scrooby::Layer* m_messageLayer[2];    // 0x58
    Scrooby::Text* m_messageText[2];      // 0x60
    Scrooby::Text* m_messageShadow[2];    // 0x68
    Scrooby::Group* m_messageGroup[2];    // 0x70
    Scrooby::Polygon* m_splitterHorz;     // 0x78
    Scrooby::Polygon* m_splitterVert;     // 0x7C
    CGuiSequencer* m_sequencer[2];        // 0x80
    CGuiSequencerStep* m_icons[2][3];     // 0x88
};

// ---- CGuiEntity TU ----

// 0x8001BF0C
CGuiEntity::CGuiEntity(CGuiEntity* parent) : m_parent(parent) {}

// 0x8001BF20
CGuiEntity::~CGuiEntity() {}

// 0x8001BF6C
void CGuiEntity::fn_8001BF6C(CGuiEntity* parent) {
    m_parent = parent;
}

// ---- CGuiHudCtf TU ----

// 0x8001BF74
CGuiHudCtf::CGuiHudCtf(Scrooby::Project* project, CGuiEntity* parent)
    : CGuiWindow(0x24, parent), m_project(project) {
    Scrooby::Page* page = m_project->GetPage("CtfHud");
    m_scoreLayer[0] = page->GetLayer("Player 1 Score");
    m_scoreLayer[1] = page->GetLayer("Player 2 Score");
    m_scoreText[0] = page->GetText("txtPlayerOneScore");
    m_scoreText[1] = page->GetText("txtPlayerTwoScore");
    m_scoreShadow[0] = page->GetText("txtPlayerOneScoreShadow");
    m_scoreShadow[1] = page->GetText("txtPlayerTwoScoreShadow");
    m_flagLayer[0] = page->GetLayer("Player 1 Flag Indicator");
    m_flagLayer[1] = page->GetLayer("Player 2 Flag Indicator");
    m_flagIndicator[0] = page->GetSprite("sptPlayerOneFlagIndicator");
    m_flagIndicator[1] = page->GetSprite("sptPlayerTwoFlagIndicator");
    m_messageLayer[0] = page->GetLayer("Player 1 Message");
    m_messageLayer[1] = page->GetLayer("Player 2 Message");
    m_messageText[0] = page->GetText("txtPlayerOneMessage");
    m_messageShadow[0] = page->GetText("txtPlayerOneMessageShadow");
    m_messageGroup[0] = page->GetGroup("grpPlayerOneMessage");
    m_messageText[1] = page->GetText("txtPlayerTwoMessage");
    m_messageShadow[1] = page->GetText("txtPlayerTwoMessageShadow");
    m_messageGroup[1] = page->GetGroup("grpPlayerTwoMessage");
    m_splitterHorz = page->GetPolygon("plySplitterLineHorz");
    m_splitterVert = page->GetPolygon("plySplitterLineVert");

    if (lbl_80269DA4.fn_80017A8C(0x80)) {
        m_scoreText[0]->SetPosition(230, 430);
        m_scoreText[1]->SetPosition(550, 420);
        m_scoreShadow[0]->SetPosition(232, 428);
        m_scoreShadow[1]->SetPosition(552, 418);
        m_flagIndicator[0]->SetPosition(240, 380);
        m_flagIndicator[1]->SetPosition(560, 368);

        float scale = 0.5f;
        int width;
        int height;
        Scrooby::Matrix m;

        m.Identity();
        m_messageText[0]->GetBoundingBoxSize(width, height);
        m_messageText[0]->SetTransform(m);
        m_messageText[0]->Translate(-width / 2, -height / 2);
        m_messageText[0]->Scale(scale);
        m_messageText[0]->Translate(width / 2, height / 2);
        m_messageText[0]->SetPivot(width * scale, height * scale);
        m_messageText[0]->SetPosition(-75, 215);

        m.Identity();
        m_messageText[1]->GetBoundingBoxSize(width, height);
        m_messageText[1]->SetTransform(m);
        m_messageText[1]->Translate(-width / 2, -height / 2);
        m_messageText[1]->Scale(scale);
        m_messageText[1]->Translate(width / 2, height / 2);
        m_messageText[1]->SetPivot(width * scale, height * scale);
        m_messageText[1]->SetPosition(225, 215);

        m.Identity();
        m_messageShadow[0]->GetBoundingBoxSize(width, height);
        m_messageShadow[0]->SetTransform(m);
        m_messageShadow[0]->Translate(-width / 2, -height / 2);
        m_messageShadow[0]->Scale(scale);
        m_messageShadow[0]->Translate(width / 2, height / 2);
        m_messageShadow[0]->SetPivot(width * scale, height * scale);
        m_messageShadow[0]->SetPosition(-73, 213);

        m.Identity();
        m_messageShadow[1]->GetBoundingBoxSize(width, height);
        m_messageShadow[1]->SetTransform(m);
        m_messageShadow[1]->Translate(-width / 2, -height / 2);
        m_messageShadow[1]->Scale(scale);
        m_messageShadow[1]->Translate(width / 2, height / 2);
        m_messageShadow[1]->SetPivot(width * scale, height * scale);
        m_messageShadow[1]->SetPosition(227, 213);

        m_splitterHorz->SetVisible(false);
        m_splitterVert->SetVisible(true);
    } else {
        m_splitterHorz->SetVisible(true);
        m_splitterVert->SetVisible(false);
    }

    lbl_80269D84.AddListener(this, 0x29, 0);
    lbl_80269D84.AddListener(this, 0x2a, 0);
    lbl_80269D84.AddListener(this, 0x2b, 0);
    lbl_80269D84.AddListener(this, 0x2c, 0);
}

// 0x8001C9D8
CGuiHudCtf::~CGuiHudCtf() {
    lbl_80269D84.RemoveListener(this, 0x29);
    lbl_80269D84.RemoveListener(this, 0x2a);
    lbl_80269D84.RemoveListener(this, 0x2b);
    lbl_80269D84.RemoveListener(this, 0x2c);
}

// 0x8001CACC
void CGuiHudCtf::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiWindow::HandleMessage(message, param1, param2);
}

// 0x8001CAEC
// The named score local gives the original's register assignment; frame fillers for the rest.
void CGuiHudCtf::HandleEvent(int id, void* data, unsigned int userData) {
    int pad[2]; // frame filler
    const Scrooby::Colour green(0, 255, 0);
    const Scrooby::Colour red(223, 33, 33);
    char buf[64];
    int pad2[4]; // frame filler

    switch (id) {
    case 0x29:
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            if (i == lbl_8026A4B8.m_flagCarrier) {
                m_flagIndicator[i]->SetVisible(true);
                if (lbl_8026A4B8.m_unk38) {
                    ShowMessage(i, lbl_8027ADAC.GetString(0x13), green, true);
                } else {
                    ShowMessage(i, lbl_8027ADAC.GetString(0x14), green, false);
                }
            } else {
                if (lbl_8026A4B8.m_unk38) {
                    ShowMessage(i, lbl_8027ADAC.GetString(0x15), red, true);
                } else {
                    ShowMessage(i, lbl_8027ADAC.GetString(0x16), red, false);
                }
            }
        }
        if (lbl_8026A4B8.m_unk38) {
            fn_8006F3C8(0x2e);
        } else {
            fn_8006F3C8(0x31);
        }
        break;
    case 0x2b:
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            if (i == lbl_8026A4B8.m_flagCarrier) {
                m_flagIndicator[i]->SetVisible(true);
                ShowMessage(i, lbl_8027ADAC.GetString(0x17), green, true);
            } else {
                m_flagIndicator[i]->SetVisible(false);
                ShowMessage(i, lbl_8027ADAC.GetString(0x18), red, true);
            }
        }
        fn_8006F3C8(0x2f);
        break;
    case 0x2a:
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            m_flagIndicator[i]->SetVisible(false);
            int score = lbl_8026A4B8.m_scores[i];
            SetScore(i, score);
            int carrier = lbl_8026A4B8.m_flagCarrier;
            if (i == carrier) {
                ShowMessage(i, lbl_8027ADAC.GetString(0x19), green, true);
            } else {
                sprintf(buf, lbl_8027ADAC.GetString(0x1a), carrier + 1);
                ShowMessage(i, buf, red, true);
            }
        }
        fn_8006F3C8(0x30);
        break;
    case 0x2c:
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            m_scoreLayer[i]->SetVisible(false);
            m_flagLayer[i]->SetVisible(false);
            m_messageLayer[i]->SetVisible(false);
        }
        break;
    }
}

// 0x8001CF00
void CGuiHudCtf::Update() {
    const Scrooby::Colour black(0, 0, 0);
    for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        m_scoreLayer[i]->SetVisible(true);
        m_flagLayer[i]->SetVisible(true);
        m_messageLayer[i]->SetVisible(true);
        m_scoreShadow[i]->SetColour(black);
        m_messageShadow[i]->SetColour(black);
        m_flagIndicator[i]->SetVisible(false);
        m_messageGroup[i]->SetVisible(false);
        SetScore(i, 0);
    }
}

// 0x8001D048
// Matches ignoring reloc names with a frame filler (offsets[] at sp+0x10).
void CGuiHudCtf::vf10() {
    CGuiSequencerStep* step;
    int offsets[2] = { 640, -640 };
    int pad; // frame filler
    for (int p = 0; p < 2; p++) {
        m_sequencer[p] = new CGuiSequencer(this);
        m_sequencer[p]->m_unk29 = false;

        step = new CGuiSequencerStep(m_messageGroup[p], 300, m_sequencer[p]);
        fn_800488A4(step, offsets[p], 0, 0, 0);
        fn_80048474(m_sequencer[p], step);

        for (int i = 0; i < 3; i++) {
            step = new CGuiSequencerStep(m_messageGroup[p], 200, m_sequencer[p]);
            fn_8004891C(step, true);
            fn_80048474(m_sequencer[p], step);
            m_icons[p][i] = new CGuiSequencerStep(m_messageGroup[p], 600, m_sequencer[p]);
            fn_8004891C(m_icons[p][i], false);
            fn_80048474(m_sequencer[p], m_icons[p][i]);
        }

        step = new CGuiSequencerStep(m_messageGroup[p], 200, m_sequencer[p]);
        fn_8004891C(step, true);
        fn_80048474(m_sequencer[p], step);

        step = new CGuiSequencerStep(m_messageGroup[p], 300, m_sequencer[p]);
        fn_800488A4(step, 0, -offsets[p], 0, 0);
        fn_80048474(m_sequencer[p], step);

        step = new CGuiSequencerStep(m_messageGroup[p], 1, m_sequencer[p]);
        fn_8004891C(step, false);
        fn_80048474(m_sequencer[p], step);

        fn_8004C288(m_sequencer[p]);
    }
}

// 0x8001D2F8
void CGuiHudCtf::vf14() {}

// 0x8001D2FC
void CGuiHudCtf::SetScore(int player, int score) {
    char buf[32];
    sprintf(buf, "$ %d", score * 1000);
    m_scoreText[player]->SetString(0, buf);
    m_scoreShadow[player]->SetString(0, buf);
}

// 0x8001D384
// NONMATCHING: stack only: the original frame is 0x10 bytes larger and the SetColour copy sits at
// sp+0x20 (12 unused bytes above it, 4 below); fillers get the frame but not the copy's slot.
void CGuiHudCtf::ShowMessage(int player, const char* text, const Scrooby::Colour& colour, bool showIcons) {
    for (int i = 0; i < 3; i++) {
        fn_8004891C(m_icons[player][i], !showIcons);
    }
    m_messageText[player]->SetString(0, text);
    m_messageText[player]->SetColour(colour);
    m_messageShadow[player]->SetString(0, text);
    fn_800484D8(m_sequencer[player]);
    m_sequencer[player]->m_unk29 = true;
    m_messageGroup[player]->SetVisible(true);
}

// @rename 0x8001D490 @36@HandleEvent__10CGuiHudCtfFiPvUi
// @rename 0x8001D498 @36@__dt__10CGuiHudCtfFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
