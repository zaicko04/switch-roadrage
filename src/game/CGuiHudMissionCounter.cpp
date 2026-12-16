// The CGuiHudMissionCounter TU: .text 0x8001D834-0x8001DEF8, .data 0x802062A0-0x802063A0,
// .sdata 0x802A07B8-0x802A07D4.
// UNIT-NOTE: the provisional units CGuiHudMissionCounter.cpp (0x8001D834-0x8001DEBC) and
// unk_8001DEBC.cpp (0x8001DEBC-0x8001DEF8, this TU's __sinit: the header-level statics below)
// are this one TU. unk_8001DEBC.cpp includes this file so the tool can check its range.
#include "game/CGameSettings.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): CGuiEntity / CGuiWindow (CGuiWindow is implemented at 0x8004BFA8-0x8004C288)
class CGuiEntity {
public:
#ifdef PORT
    // (CGuiHudCtf.cpp's; inline copies here clash with them under GCC)
    CGuiEntity(CGuiEntity* parent);
    virtual ~CGuiEntity();
#else
    CGuiEntity(CGuiEntity* parent) : m_parent(parent) {}
    virtual ~CGuiEntity() {}
#endif
    CGuiEntity* m_parent; // 0x4
};

class CGuiWindow : public CGuiEntity {
public:
#ifdef PORT
    CGuiWindow(int id, CGuiEntity* parent); // fn_8004BFA8
#else
    CGuiWindow(int id); // fn_8004BFA8
#endif
    virtual ~CGuiWindow();                      // fn_8004C018
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // fn_8004C0A0
    virtual void Update() = 0;
    virtual void vf10() = 0;
    virtual void vf14() = 0;

    int m_state;                  // 0x8
    unsigned char m_padC[0x18];   // 0xC
};
// end TODO(header)

// TODO(header): Scrooby (front-end library) stand-ins: the objects returned by a page keep a
// pointer to their drawable first and their vtable at +4.
#ifdef PORT
#include "port/scrooby_iface.h"
namespace Scrooby {
struct Colour {
    Colour(unsigned int value) { m_value = value; }
    operator tColour() const { tColour c; c.c = m_value; return c; }
    unsigned int m_value;
};
} // namespace Scrooby
#else
namespace Scrooby {
struct Colour {
    Colour(unsigned int value) { m_value = value; }
    unsigned int m_value;
};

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
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void SetVisible(bool visible); // +0x54
};

struct ElementBase {
    Drawable* m_drawable; // 0x0
};

class Group : public ElementBase {
public:
    virtual void vf08();
};

class Text : public ElementBase {
public:
    virtual void vf08();
    virtual void SetColour(Colour colour);         // +0xC
    virtual void vf10();
    virtual void vf14();
    virtual void SetIndex(int index);              // +0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void SetString(int index, const char* str); // +0x28
};

class Page : public ElementBase {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual Text* GetText(const char* name); // +0x14
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual Group* GetGroup(const char* name); // +0x40
};

class Screen : public ElementBase {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual Page* GetPage(const char* name); // +0x10
};
} // namespace Scrooby
#endif // PORT
// end TODO(header)

// TODO(header): MissionManager (global lbl_8026A538) / its current mission
struct CMissionInfo {
    unsigned char m_pad0[0x20];
    int m_completed; // 0x20
    int m_total;     // 0x24
};
struct CMissionManagerView {
    unsigned char m_pad0[0xC];
    CMissionInfo* m_mission; // 0xC
};
extern "C" CMissionManagerView lbl_8026A538;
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

// HUD element showing the mission objective and "completed / total" mission count.
// size 0x44
class CGuiHudMissionCounter : public CGuiWindow {
public:
#ifdef PORT
    // CGuiManagerInGame::Populate builds it as (screen, parent) like the other windows; the
    // GameCube constructor ignores the parent but leaves it in r5 for CGuiWindow(int, CGuiEntity*).
    CGuiHudMissionCounter(Scrooby::Screen* screen, CGuiEntity* parent);
#else
    CGuiHudMissionCounter(Scrooby::Screen* screen);
#endif
    virtual ~CGuiHudMissionCounter();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Update();
    virtual void vf10();
    virtual void vf14();
    void UpdateCount();

    Scrooby::Screen* m_screen;       // 0x24
#ifdef PORT
    Scrooby::Layer* m_group;         // 0x28 (Page +0x40 is GetLayer)
#else
    Scrooby::Group* m_group;         // 0x28
#endif
    Scrooby::Text* m_objective;      // 0x2C
    Scrooby::Text* m_objectiveShadow; // 0x30
    Scrooby::Text* m_count;          // 0x34
    Scrooby::Text* m_countShadow;    // 0x38
    bool m_active;                   // 0x3C
    int m_lastCount;                 // 0x40
};

// 0x8001D834
// NONMATCHING: stack offsets only: the original's locals sit 4 bytes higher (black at sp+0x1C,
// the by-value copies at 0x18/0x14); with `const` and no copy ctor the code is otherwise identical.
// An int filler after `black` lifts black to 0x1C but lands above the copies; before it, no effect.
#ifdef PORT
CGuiHudMissionCounter::CGuiHudMissionCounter(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiWindow(0x25, parent), m_screen(screen), m_group(0), m_objective(0), m_objectiveShadow(0), m_count(0),
      m_countShadow(0), m_active(false), m_lastCount(-1) {
#else
CGuiHudMissionCounter::CGuiHudMissionCounter(Scrooby::Screen* screen)
    : CGuiWindow(0x25), m_screen(screen), m_group(0), m_objective(0), m_objectiveShadow(0), m_count(0),
      m_countShadow(0), m_active(false), m_lastCount(-1) {
#endif
    Scrooby::Page* page = m_screen->GetPage("HUD");
#ifdef PORT
    m_group = page->GetLayer("MissionCounter");
#else
    m_group = page->GetGroup("MissionCounter");
#endif
    m_objective = page->GetText("mtxtMissionObjective");
    m_objectiveShadow = page->GetText("mtxtMissionObjectiveShadow");
    m_count = page->GetText("txtMissionCount");
    m_countShadow = page->GetText("txtMissionCountShadow");
#ifdef PORT
    m_group->SetVisible(false);
#else
    m_group->m_drawable->SetVisible(false);
#endif
    const Scrooby::Colour black(0xFF000000);
    m_objectiveShadow->SetColour(black);
    m_countShadow->SetColour(black);
}

// 0x8001D9C4
CGuiHudMissionCounter::~CGuiHudMissionCounter() {}

// 0x8001DA28
void CGuiHudMissionCounter::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 2) {
        switch (message) {
        case 0:
            if (m_active) {
                UpdateCount();
            }
            break;
        }
    }
    CGuiWindow::HandleMessage(message, param1, param2);
}

// 0x8001DAB4
void CGuiHudMissionCounter::Update() {
    if (lbl_80269DA4.m_unk4 == 5) {
        switch (lbl_80269DA4.fn_800183D0()) {
        case 0:
            m_objective->SetIndex(0);
            m_objectiveShadow->SetIndex(0);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        case 2:
            m_objective->SetIndex(1);
            m_objectiveShadow->SetIndex(1);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        case 3:
            m_objective->SetIndex(2);
            m_objectiveShadow->SetIndex(2);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        case 4:
            m_objective->SetIndex(3);
            m_objectiveShadow->SetIndex(3);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        case 5:
            m_objective->SetIndex(4);
            m_objectiveShadow->SetIndex(4);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        case 7:
            m_objective->SetIndex(5);
            m_objectiveShadow->SetIndex(5);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        case 8:
            m_objective->SetIndex(6);
            m_objectiveShadow->SetIndex(6);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        case 9:
            m_objective->SetIndex(7);
            m_objectiveShadow->SetIndex(7);
            m_active = true;
#ifdef PORT
            m_group->SetVisible(true);
#else
            m_group->m_drawable->SetVisible(true);
#endif
            UpdateCount();
            break;
        }
    }
}

// 0x8001DE14
void CGuiHudMissionCounter::vf10() {}

// 0x8001DE18
void CGuiHudMissionCounter::vf14() {}

// 0x8001DE1C
void CGuiHudMissionCounter::UpdateCount() {
    char buf[64];
    char unused[20]; // unknown 0x14-byte local (the frame and buf offset need it)
    int completed = lbl_8026A538.m_mission->m_completed;
    if (completed != m_lastCount) {
        m_lastCount = completed;
        sprintf(buf, "%d / %d", completed, lbl_8026A538.m_mission->m_total);
        m_count->SetString(0, buf);
        m_countShadow->SetString(0, buf);
    }
}

// (0x8001DEBC: the __sinit, checked via unk_8001DEBC.cpp)

// (merged from game/unk_8001DEBC.cpp)
// @rename 0x8001DEBC __sinit_CGuiHudMissionCounter_cpp
