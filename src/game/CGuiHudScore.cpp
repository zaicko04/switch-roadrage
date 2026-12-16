// The CGuiHudScore TU: .text 0x8001EBE0-0x8001F5A8, .sdata 0x802A0860-0x802A08B5,
// .data 0x802065C0-0x80206648.
// UNIT-NOTE: the provisional units CGuiHudScore.cpp (0x8001EBE0-0x8001F56C) and
// unk_8001F56C.cpp (0x8001F56C-0x8001F5A8, this TU's __sinit: the header-level statics below)
// are this one TU. unk_8001F56C.cpp includes this file so the tool can check its range.
// The tSafeEntityCaster vtables and tSafeEntityCasterBase ctor it calls are the weak copies kept
// from the CGuiHudTimer TU.
#include "game/CGameSettings.h"
#include "game/CGuiHudIcon.h"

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
    CGuiWindow(int id, CGuiEntity* parent);     // fn_8004BFA8
    virtual ~CGuiWindow();                      // fn_8004C018
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // fn_8004C0A0
    virtual void Update() = 0;
    virtual void vf10() = 0;
    virtual void vf14() = 0;

    int m_state;                  // 0x8
    unsigned char m_padC[0x18];   // 0xC
};
extern "C" void fn_8004C288(CGuiWindow* window, void* sequencer);
// end TODO(header)

// TODO(header): Scrooby (front-end library) stand-ins: the objects returned by a page keep a
// pointer to their drawable first and their vtable at +4.
#ifdef PORT
#include "port/scrooby_iface.h"
namespace Scrooby {
struct Colour {
    Colour(int r, int g, int b, int a = 255) { m_value = (a << 24) | (r << 16) | (g << 8) | b; }
    operator tColour() const { tColour c; c.c = m_value; return c; }
    unsigned int m_value;
};
} // namespace Scrooby
#else
namespace Scrooby {
struct Colour {
    Colour(int r, int g, int b, int a = 255) { m_value = (a << 24) | (r << 16) | (g << 8) | b; }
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
    virtual void SetColour(Colour colour); // +0x44
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void SetVisible(bool visible); // +0x54
};

struct DrawableRef {
    Drawable* m_drawable; // 0x0
};

struct ElementBase {
    DrawableRef* m_ref; // 0x0
};

class Group : public ElementBase {
public:
    virtual void vf08();
};

class Sprite : public ElementBase {
public:
    virtual void SetIndex(int index); // +0x8
};

struct Pure3dObject {
    void* m_object; // 0x0
};
inline void* GetObject(Pure3dObject* p) {
    void* r = p;
    if (p) {
        r = p->m_object;
    }
    return r;
}

// A layer keeps its drawable pointer first.
class Layer {
public:
    Drawable* m_drawable; // 0x0
};

class Page : public ElementBase {
public:
    virtual void vf08();
    virtual Sprite* GetSprite(const char* name);         // +0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual Group* vf1C(const char* name);               // +0x1C
    virtual void vf20();
    virtual Pure3dObject* vf24(const char* name);        // +0x24
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual Layer* GetLayer(const char* name);           // +0x40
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

#define PURE3D_SAFECASTER_CTOR_OUTOFLINE
#include "pure3d/tEntityStore.h"
#include "pure3d/tMultiController.h"
#include "pure3d/scenegraph.h"

template <class T>
inline T* p3dFind(const char* name) {
    return tPlatform::Get()->GetContext()->GetInventory()->tEntityStore::Find<T>(name);
}

// TODO(header): render engine (global lbl_8026A700) / game timer (global lbl_8026A41C)
struct cRenderLayer;
extern "C" int fn_8005EA30(cRenderLayer* layer, IRenderable* renderable, int pass, int priority);
extern "C" void fn_8005EAAC(cRenderLayer* layer, int handle);
struct cRenderEngineView {
    unsigned char m_pad0[0x10];
    cRenderLayer* m_layer; // 0x10
};
extern "C" cRenderEngineView lbl_8026A700;
struct CGameTimerView {
    unsigned char m_pad0[0x5];
    bool m_unk5;   // 0x5
    unsigned char m_pad6[0x2];
    int m_timeMs;  // 0x8
};
extern "C" CGameTimerView lbl_8026A41C;
// end TODO(header)

// TODO(header): GUI sequencer (CGuiSequencerAction unit, 0x80048218-0x80048944)
extern "C" void fn_80048218(void* self, CGuiWindow* window);                    // ctor, size 0x2C
extern "C" void fn_80048474(void* self, void* action);                         // add action
extern "C" void fn_80048758(void* self, void* object, int durationMs, void* sequencer); // ctor, size 0x74
extern "C" void fn_8004891C(void* self, int unk);
extern "C" void fn_80048930(void* self, float from, float to);
// end TODO(header)

extern "C" void fn_8006F3C8(int sound); // play a front-end sound

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector (radmath); unknown 8-byte type whose ctor sets its first word to -1
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

static float s_iconX = -0.398f;
static float s_iconY = 0.194f;
static float s_iconZ = 0.1f;
static float s_iconScale = 0.028f;
static float s_iconSpeed = 0.67f;

static inline void SetIconPosition(CGuiHudIcon* icon, float x, float y, float z) {
    icon->m_x = x;
    icon->m_y = y;
    icon->m_z = z;
}

// HUD element showing the player's money (six digit sprites) plus a spinning coin icon.
// size 0x48
class CGuiHudScore : public CGuiWindow {
public:
    CGuiHudScore(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiHudScore();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Update();
    virtual void vf10();
    virtual void vf14();
    void fn_8001F164(unsigned int elapsedMs);
    void SetScore(unsigned int score);
    static void fn_8001F540(int amount, int durationMs);

    static int s_shown;     // lbl_802A8D5C
    static int s_start;     // lbl_802A8D60
    static int s_target;    // lbl_802A8D64
    static int s_unk68;     // lbl_802A8D68
    static int s_unk6C;     // lbl_802A8D6C
    static int s_duration;  // lbl_802A8D70
    static int s_elapsed;   // lbl_802A8D74

    Scrooby::Screen* m_screen;    // 0x24
    Scrooby::Sprite* m_digits[6]; // 0x28
    CGuiHudIcon* m_icon;          // 0x40
    int m_iconHandle;             // 0x44
};

int CGuiHudScore::s_shown;
int CGuiHudScore::s_start;
int CGuiHudScore::s_target;
int CGuiHudScore::s_unk68;
int CGuiHudScore::s_unk6C;
int CGuiHudScore::s_duration;
int CGuiHudScore::s_elapsed;

// 0x8001EBE0
// Matches ignoring reloc names: p3dFind goes through the GetContext()/GetInventory() accessors
// (the slots below the casters); the 8 bytes above the names array and 0x10 between it and the
// casters are still unexplained (frame fillers). Same as the CGuiHudTimer ctor.
CGuiHudScore::CGuiHudScore(Scrooby::Screen* screen, CGuiEntity* parent) : CGuiWindow(0x23, parent) {
    m_screen = screen;
    m_icon = 0;
    m_iconHandle = -1;
    s_shown = 0;
    s_start = 0;
    s_target = 0;
    s_unk68 = 0;
    s_unk6C = 0;
    s_duration = 0;
    s_elapsed = 0;
    Scrooby::Page* page = m_screen->GetPage("HUD");
    page->GetLayer("Score");
    int pad2[2]; // frame filler
    const char* names[6] = {"digit_0", "digit_1", "digit_2", "digit_3", "digit_4", "digit_5"};
    for (int i = 0; i < 6; i++) {
        m_digits[i] = page->GetSprite(names[i]);
    }
    int pad[4]; // frame filler
    Scenegraph::Scenegraph* drawable = p3dFind<Scenegraph::Scenegraph>("coin");
    tMultiController* controller = p3dFind<tMultiController>("coinMasterController");
    if (lbl_80269DA4.fn_80017A8C(2)) {
        m_icon = 0;
    } else {
        m_icon = new CGuiHudIcon(drawable, controller);
        m_iconHandle = fn_8005EA30(lbl_8026A700.m_layer, m_icon, 4, 0x13F0);
        SetIconPosition(m_icon, s_iconX, s_iconY, s_iconZ);
        m_icon->m_scale = s_iconScale;
        m_icon->m_speed = s_iconSpeed;
    }
}

// Weak copy, deduplicated against the CGuiHudTimer TU's.
inline tSafeEntityCasterBase::tSafeEntityCasterBase() {}

// 0x8001EE5C
CGuiHudScore::~CGuiHudScore() {
    if (m_icon) {
        fn_8005EAAC(lbl_8026A700.m_layer, m_iconHandle);
        delete m_icon;
        m_icon = 0;
    }
}

// 0x8001EF08
void CGuiHudScore::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    int unused; // CW still reserves a stack slot for this dead local
    if (lbl_80269DA4.m_unk4 == 2 && m_state == 2) {
        switch (message) {
        case 0:
            fn_8001F164(param1);
            break;
        }
    }
    CGuiWindow::HandleMessage(message, param1, param2);
}

// 0x8001EFA0
// NONMATCHING: stack offsets only (colour at 0x1C and its by-value copies at 0x18/0x14 in the
// original; ours 0x18/0x10/0xC with the same frame). Same residual as CGuiHudTimer::Update; a
// GetDrawable() accessor in the digit loop fixes the stack but changes the loop's induction setup.
void CGuiHudScore::Update() {
    Scrooby::Page* page = m_screen->GetPage("HUD");
    Scrooby::Layer* layer = page->GetLayer("Score");
    if (lbl_80269DA4.m_unk4 == 2 || lbl_80269DA4.fn_80017A8C(2)) {
#ifdef PORT
        layer->SetVisible(true);
#else
        layer->m_drawable->SetVisible(true);
#endif
        Scrooby::Sprite* dollar = page->GetSprite("sptDollar");
        const Scrooby::Colour colour(248, 195, 32);
#ifdef PORT
        dollar->SetColour(colour);
#else
        dollar->m_ref->m_drawable->SetColour(colour);
#endif
        if (lbl_80269DA4.fn_80017A8C(2)) {
#ifdef PORT
            dollar->SetVisible(false);
#else
            dollar->m_ref->m_drawable->SetVisible(false);
#endif
        }
        for (int i = 0; i < 6; i++) {
#ifdef PORT
            m_digits[i]->SetColour(colour);
#else
            m_digits[i]->m_ref->m_drawable->SetColour(colour);
#endif
        }
        SetScore(0);
    } else {
        int unused; // dead local: CW still reserves a stack slot for it
#ifdef PORT
        layer->SetVisible(false);
#else
        layer->m_drawable->SetVisible(false);
#endif
        if (m_icon) {
            m_icon->m_visible = false;
        }
    }
}

// 0x8001F15C
void CGuiHudScore::vf10() {}

// 0x8001F160
void CGuiHudScore::vf14() {}

// 0x8001F164
void CGuiHudScore::fn_8001F164(unsigned int elapsedMs) {
    int t;
    if (s_shown < s_target) {
        s_elapsed += elapsedMs;
        float ratio = (float)s_elapsed / (float)s_duration;
        float delta = ratio * ratio * (float)(s_target - s_start);
        t = (int)(s_start + delta);
        if (t > s_target) {
            t = s_target;
        }
        SetScore(t);
        s_shown = t;
    } else {
        int unused1; // dead locals: CW still reserves stack slots for them
        int unused2;
        int now = lbl_80269DA4.m_unk1C;
        if (s_shown != now) {
            SetScore(now);
            s_shown = now;
        }
    }
    if (m_icon) {
        m_icon->Update(elapsedMs);
    }
}

// 0x8001F2A4
void CGuiHudScore::SetScore(unsigned int score) {
    if (lbl_80269DA4.fn_80017A8C(2)) {
        for (int i = 5; i >= 0; i--) {
#ifdef PORT
            m_digits[i]->SetVisible(false);
#else
            m_digits[i]->m_ref->m_drawable->SetVisible(false);
#endif
        }
        return;
    }
    int digits[6];
    for (int i = 0; i < 6; i++) {
        if (score == 0 && i != 0) {
            digits[i] = -1;
        } else {
            digits[i] = score % 10;
            score /= 10;
        }
    }
    int j = 0;
    for (int i = 5; i >= 0; i--) {
        if (digits[i] == -1) {
#ifdef PORT
            m_digits[i]->SetVisible(false);
#else
            m_digits[i]->m_ref->m_drawable->SetVisible(false);
#endif
        } else {
            m_digits[j]->SetIndex(digits[i]);
#ifdef PORT
            m_digits[j]->SetVisible(true);
#else
            m_digits[j]->m_ref->m_drawable->SetVisible(true);
#endif
            j++;
        }
    }
}

// 0x8001F540
// NONMATCHING: register allocation only (original keeps 0 in r0 and s_start in r5, summing into
// r3); tried a cached s_shown, chained assignment, operand orders. Same as CGuiHudTimer::fn_8001EB0C.
void CGuiHudScore::fn_8001F540(int amount, int durationMs) {
    s_unk6C = 0;
    s_start = s_shown;
    s_unk68 = s_shown;
    amount = s_start + amount;
    s_target = amount;
    s_elapsed = 0;
    s_duration = durationMs;
}

// (0x8001F56C: the __sinit, checked via unk_8001F56C.cpp)

// (merged from game/unk_8001F56C.cpp)
// @rename 0x8001F56C __sinit_CGuiHudScore_cpp
