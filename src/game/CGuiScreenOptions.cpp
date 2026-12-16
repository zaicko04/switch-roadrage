// UNIT-NOTE: the CGuiScreenOptions TU: .text 0x8003EED8-0x80042FE4, .data 0x80209BB0-0x80209FD0,
// .rodata 0x801FC910-0x801FCC10 (the current split starts it at 0x801FCA44, but the
// header-level consts at 0x801FC910 belong here: the cheat table sits at .rodata+0x184). game/CGuiScreenOptions_2.cpp (0x80042F64, the __sinit) and
// game/CGuiScreenOptions_3.cpp (0x80042FBC-0x80042FE4: the IGuiSequencerCallback/EventListener
// thunks and the weak GetTitle, emitted after the __sinit) belong to this TU; both #include this
// file. The TU also defines lbl_802A1298 (its first .sdata word).

// TODO(header): pure3d tColour, rmt::Matrix (same guards as CGuiScreen.h)
#ifndef PURE3D_TCOLOUR_TODO_GUI2
#define PURE3D_TCOLOUR_TODO_GUI2
struct tColour {
    tColour() {}
    tColour(unsigned int argb) : c(argb) {}
    unsigned int c;
};
#endif
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): Scrooby stand-ins; fuller than the shared ones in CGuiScreen.h (same guard):
// Drawable +0x44 is SetColour, and the bounding-box getters live in BoundedDrawable's own
// vtable (+0x14 GetBoundingBoxSize, +0x18 GetBoundingBox).
#ifndef SCROOBY_OVERLAY_TODO_GUI2
#define SCROOBY_OVERLAY_TODO_GUI2
#ifdef PORT
#include "port/scrooby_iface.h"
#else
namespace Scrooby {
class Drawable {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual rmt::Matrix* GetMatrix(); // +0x1C (meaning guessed)
    virtual void vf20();
    virtual void ResetTransform(); // +0x24 (meaning guessed)
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Scale(float scale);                  // +0x38
    virtual void SetScale(float x, float y, float z); // +0x3C (meaning guessed)
    virtual void SetAlpha(float alpha);               // +0x40
    virtual void SetColour(tColour colour);           // +0x44
    virtual void vf48();
    virtual void SetTransform(const rmt::Matrix& matrix); // +0x4C
    virtual void SetPosition(int x, int y);               // +0x50 (meaning guessed)
    virtual void SetVisible(bool visible);                // +0x54
    virtual void Translate(int x, int y);                 // +0x58
};

class BoundedDrawable : public virtual Drawable {
public:
    virtual void bvf08();
    virtual void bvf0C();
    virtual void bvf10();
    virtual void GetBoundingBoxSize(int& width, int& height);        // +0x14
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2); // +0x18
};

class Text : public virtual BoundedDrawable {
public:
    virtual void tvf08();
    virtual void SetColour(tColour colour); // +0xC
    virtual void tvf10();
    virtual int GetIndex();                 // +0x14 (current string index)
    virtual void SetIndex(int index);       // +0x18
    virtual void tvf1C();
    virtual void tvf20();
    virtual void tvf24();
    virtual void SetString(int index, const char* str); // +0x28
    virtual void SetColour(int r, int g, int b);        // +0x2C
};

class Sprite : public virtual BoundedDrawable {
public:
    virtual void SetIndex(int index); // +0x8
};

class Group : public virtual BoundedDrawable {
public:
    virtual void gvf08();
};

class Layer : public virtual Drawable {
public:
    virtual void lvf08();
};

class PageBase {};

class Page : public virtual Drawable {
public:
    virtual void pvf08();
    virtual Sprite* GetSprite(const char* name); // +0xC
    virtual void pvf10();
    virtual Text* GetText(const char* name);     // +0x14
    virtual void pvf18();
    virtual Group* GetGroup(const char* name);   // +0x1C
    virtual void pvf20();
    virtual void pvf24();
    virtual void pvf28();
    virtual void pvf2C();
    virtual void pvf30();
    virtual void pvf34();
    virtual void pvf38();
    virtual void pvf3C();
    virtual Layer* GetLayer(const char* name);   // +0x40
};

class Screen : public virtual PageBase {
public:
    virtual void svf08();
    virtual void svf0C();
    virtual Page* GetPage(const char* name); // +0x10
};
} // namespace Scrooby
#endif // PORT
#endif
// end TODO(header)

// TODO(header): IGuiSequencerCallback and the GUI sequencer (CGuiSequencerAction unit,
// 0x80048218-0x80048E68); fuller than the shared stand-in in CGuiScreen.h (same guard).
#ifndef GAME_IGUISEQUENCERCALLBACK_TODO_GUI3
#define GAME_IGUISEQUENCERCALLBACK_TODO_GUI3
class IGuiSequencerCallback {
public:
#ifdef PORT
// PORT: CGuiSequencerAction calls CGuiSequencerCallback::OnUpdate(unsigned elapsed, unsigned duration,
// float progress). PowerPC passes the float in f1 whatever the order; ARM softfp passes all three in
// core registers in order, so the provisional order read `elapsed` as the progress.
    virtual void OnStepUpdate(int unk, int duration, float t) = 0; // +0x8
#else
    virtual void OnStepUpdate(float t, int unk, int duration) = 0; // +0x8
#endif
    virtual void OnStepDone() = 0;                                 // +0xC
};
#endif
#ifndef GAME_CGUISEQUENCER_TODO_GUI2
#define GAME_CGUISEQUENCER_TODO_GUI2
class CGuiWindow;
class CGuiSequencerStep;
class CGuiSequencer {
public:
    CGuiSequencer(CGuiWindow* owner);      // 0x80048218
    void AddStep(CGuiSequencerStep* step); // 0x80048474

    unsigned char m_pad0[0x2C];
};

class CGuiSequencerStep {
public:
    CGuiSequencerStep(Scrooby::Drawable* drawable, int duration, CGuiSequencer* sequencer); // 0x80048758
    // Slides the drawable from (x0, y0) to (x1, y1) offsets (meaning guessed)
    void Move(int x0, int y0, int x1, int y1);          // 0x800488A4
    // Same with the arguments in (x0, x1, y0, y1) order (meaning guessed)
    void MoveXY(int x0, int x1, int y0, int y1);        // 0x800488C4
    void Scale(float x0, float y0, float x1, float y1); // 0x800488E4 (from/to scale; meaning guessed)
    void SetVisible(bool visible);                      // 0x8004891C
    void SetFrame(int frame);                           // 0x8004895C (sprite frame; meaning guessed)
    void SetCallback(IGuiSequencerCallback* callback);  // 0x80048970

    unsigned char m_pad0[0x74];
};
#endif
// end TODO(header)

#include "game/CGuiScreenOptions.h"
#include "game/CGuiMenuScroll.h"
#include "game/CGameSettings.h"
#include "game/GameLoopInfo.h"

// TODO(header): CGuiWindow helpers and globals shared by the screens
#ifndef GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
#define GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
extern "C" void fn_8006F3C8(int sound);           // play a front-end sound
extern "C" void fn_8006F474(int sound);           // stop a front-end sound
extern "C" int lbl_802A1298;                      // id of the screen that asked for "back"
extern "C" int sprintf(char* buf, const char* fmt, ...);
#endif
extern "C" EventManager lbl_80269D84;
extern "C" GameLoop lbl_80269D14;
extern "C" bool lbl_802A8E94;

struct CGuiSystemView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" CGuiSystemView lbl_8026A1E4;

// NIS (movie) player, global instance lbl_8026A2CC
struct CNisPlayer {
    unsigned char m_pad0[0x38];
};
extern "C" CNisPlayer lbl_8026A2CC;
extern "C" void fn_8004CE64(CNisPlayer* self, int unk);
extern "C" void fn_8004CEFC(CNisPlayer* self, int clip, int unk1, int unk2, int width, int height,
                            int unk3);
extern "C" void fn_8004D060(CNisPlayer* self);

struct cRenderEngineOptionsView {
    struct View {
        unsigned char m_pad0[0xA4];
        bool m_active; // 0xA4

        void SetActive(bool active) { m_active = active; }
    };
    unsigned char m_pad0[0xC];
    View* m_unkC;                 // 0xC
    unsigned char m_pad10[0x8];
    View* m_unk18;                // 0x18
    unsigned char m_pad1C[0xF0];
    int m_width;                  // 0x10C
    int m_height;                 // 0x110

    View* GetUnkC() { return m_unkC; }
    View* GetUnk18() { return m_unk18; }
    int GetWidth() { return m_width; }
    int GetHeight() { return m_height; }
};
extern "C" cRenderEngineOptionsView lbl_8026A700;
inline cRenderEngineOptionsView* GetRenderEngine() {
    return &lbl_8026A700;
}

struct UnkNisInfo {
    unsigned char m_pad0[0x24];
    int m_unk24; // 0x24
};
extern "C" UnkNisInfo lbl_8026ADCC;

extern "C" void fn_8006F5B0();
extern "C" void fn_8006F588();

// CGameControllerSystem (game/CGameControllerSystem.h clashes with game/EventListener.h)
class CGameControllerSystem {
public:
    void fn_800064FC(unsigned int index, int vibration); // sets controller vibration
    bool fn_80006548(unsigned int index);                // controller vibration on?

    unsigned char m_unk0[0x10]; // real size unknown (> 8: not in .sbss)
};
extern "C" CGameControllerSystem lbl_8026A11C;
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector, unknown 8-byte handle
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
static tColour s_white(0xFFFFFFFF);
static tColour s_grey(0xFF7F7F7F);
static tColour s_unkColour2(0xFFFFFFFF);
static tColour s_unkColour3(0xFFFFFFFF);

int lbl_802A1298 = 2;

// TODO(header): header-level constants (Scrooby and CGuiScreenBackground headers; also in the
// rodata of the other GUI TUs, e.g. CGuiScreenBackground.cpp). Unused here, but they sit at the
// start of this TU's .rodata (0x801FC910) and the cheat table is addressed relative to it.
static const char s_languageCodes[] = "EFGUDNISRJ";
static const char s_unkBuffer[256] = {0};
static const char kBackgroundPage[] = "Backgrnd";
static const char kCloudFormat[] = "spt_Cloud_%d";
static const char kLogoGlow[] = "LogoGlow";
// end TODO(header)

static const char s_optionPage[] = "Option";
static const char s_truckD[] = "TruckD";
static const char s_truck[] = "Truck";

static const char s_volumeBarNames[9][5] = {
    "Vol1", "Vol2", "Vol3", "Vol4", "Vol5", "Vol6", "Vol7", "Vol8", "Vol9",
};

static const unsigned int s_unkFlags[8] = {
    0x1, 0x4, 0x20, 0x40, 0x800, 0x1000, 0x2000, 0x4000,
};

// Button cheats: four controller messages, then the CGameSettings flag they toggle.
struct CheatCode {
    int buttons[4];
    unsigned int flag;
};
static const CheatCode s_cheats[] = {
    {{8, 8, 10, 9}, 0x1},
    {{8, 8, 10, 10}, 0x20},
    {{8, 8, 10, 11}, 0x40},
    {{9, 8, 10, 11}, 0x2},
    {{11, 11, 11, 11}, 0x8},
    {{10, 10, 10, 10}, 0x80},
    {{9, 9, 9, 9}, 0x100},
    {{8, 8, 8, 8}, 0x10},
    {{11, 9, 8, 10}, 0x200},
    {{8, 11, 11, 11}, 0x410},
    {{8, 8, 11, 11}, 0x08000000},
    {{8, 8, 9, 9}, 0x800},
    {{8, 8, 9, 8}, 0x1000},
    {{8, 8, 9, 10}, 0x2000},
    {{8, 8, 9, 11}, 0x4000},
    {{10, 8, 8, 9}, 0x8000},
    {{11, 8, 8, 11}, 0x10000},
    {{9, 9, 9, 10}, 0x20000},
    {{1, 1, 1, 1}, 0},
};

// TODO(header): CGuiMenuScroll accessors
static inline int GetSelection(CGuiMenuScroll* menu) {
    return menu->m_selection;
}
static inline int GetTop(CGuiMenuScroll* menu) {
    return menu->m_top;
}
// end TODO(header)

// TODO(header): CGameSettings accessors
static inline int GetDifficulty(CGameSettings& settings) {
    return settings.m_unkC;
}
static inline void SetDifficulty(CGameSettings& settings, int difficulty) {
    settings.m_unkC = difficulty;
}
static inline void SetDifficulty(int difficulty) {
    SetDifficulty(lbl_80269DA4, difficulty);
}
static inline int GetControllerConfig(unsigned int controller) {
    return lbl_80269DA4.m_unkF0[controller];
}
static inline void SetControllerConfig(unsigned int controller, int config) {
    lbl_80269DA4.m_unkF0[controller] = config;
}
// end TODO(header)

static inline void ShowElement(Scrooby::Drawable* drawable, bool show) {
    drawable->SetVisible(show);
}

// 0x8003EED8
CGuiScreenOptions::CGuiScreenOptions(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenBackground(screen, parent, 0xF) {
    m_menu = 0;
    m_controller = 0;
    m_config = 0;
    m_animating = false;
    m_page = m_screen->GetPage(s_optionPage);
    Scrooby::Sprite* truckD = m_page->GetSprite(s_truckD);
    Scrooby::Sprite* truck = m_page->GetSprite(s_truck);
    for (int i = 0; i < 9; i++) {
        m_volumeBars[i] = m_page->GetSprite(s_volumeBarNames[i]);
    }
    truckD->SetVisible(false);
    truck->SetVisible(false);
    ShowMainPage(false);
    ShowControllerPage(false);
    ShowControllerConfig1(false);
    ShowControllerConfig2(false);
    ShowDifficultyPage(false);
    ShowHighScoresPage(false);
    ShowMoviesPage(false);
    ShowSoundPage(false);
    ShowPage6(false);
    ShowPage7(false);
    m_volume[0] = lbl_80269DA4.GetVolume1();
    m_volume[1] = lbl_80269DA4.GetVolume0();
    m_volume[2] = lbl_80269DA4.GetVolume2();
    m_stereo = lbl_80269DA4.fn_80018308();
}

// 0x8003F0F4
CGuiScreenOptions::~CGuiScreenOptions() {
    DestroyMenu();
}

// 0x8003F17C
void CGuiScreenOptions::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        if (message > 1 && message < 16 && !UpdateSequencers()) {
            return;
        }
        if (message > 1 && message < 16 && param2 != 0 && !m_animating) {
            m_cheatInput[m_cheatCount] = message;
            m_cheatCount++;
            if (m_cheatCount >= 4) {
                m_cheatCount = 0;
                int i;
                for (i = 0; s_cheats[i].flag != 0; i++) {
                    int j;
                    for (j = 0; j < 4; j++) {
                        if (m_cheatInput[j] != s_cheats[i].buttons[j]) {
                            break;
                        }
                    }
                    if (j == 4) {
                        // TODO(header): CGameSettings::fn_80017AFC returns bool
                        if ((unsigned char)lbl_80269DA4.fn_80017AFC(s_cheats[i].flag, param1)) {
                            fn_8006F3C8(0x14);
                        } else {
                            fn_8006F3C8(0x15);
                        }
                        break;
                    }
                }
                if (s_cheats[i].flag == 0) {
                    fn_8006F3C8(0x15);
                }
            }
        } else {
            switch (message) {
            case 12:
                m_cheatCount = 0;
                break;
            }
            if (m_menu && m_mode != MODE_MOVIE_PLAYING) {
                m_menu->HandleMessage(message, param1, param2);
            }
            switch (m_mode) {
            case MODE_MAIN:
                HandleMainMessage(message, param1, param2);
                break;
            case MODE_CONTROLLER:
                HandleControllerMessage(message, param1, param2);
                break;
            case MODE_DIFFICULTY:
                HandleDifficultyMessage(message, param1, param2);
                break;
            case MODE_HIGHSCORES:
                HandleHighScoresMessage(message, param1, param2);
                break;
            case MODE_MOVIES:
                HandleMoviesMessage(message, param1, param2);
                break;
            case MODE_MOVIE_PLAYING:
                if (message == 8 || message == 6) {
                    fn_8004D060(&lbl_8026A2CC);
                    GetRenderEngine()->GetUnk18()->SetActive(false);
                    GetRenderEngine()->GetUnkC()->SetActive(true);
                    m_mode = MODE_MOVIES;
                }
                break;
            case MODE_SOUND:
                HandleSoundMessage(message, param1, param2);
                break;
            case 6:
                HandlePage6Message(message, param1, param2);
                break;
            case 7:
                HandlePage7Message(message, param1, param2);
                break;
            }
        }
    }
    CGuiScreenBackground::HandleMessage(message, param1, param2);
}

// 0x8003F4AC
void CGuiScreenOptions::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x3F:
        GetRenderEngine()->GetUnkC()->SetActive(false);
        break;
    case 0x40:
        fn_8004D060(&lbl_8026A2CC);
        GetRenderEngine()->GetUnk18()->SetActive(false);
        GetRenderEngine()->GetUnkC()->SetActive(true);
        m_mode = MODE_MOVIES;
        fn_8006F5B0();
        lbl_8026A1E4.m_unk28 = false;
        lbl_8026ADCC.m_unk24 = 3;
        lbl_80269D14.PushState(0x4000, false);
        break;
    case 2:
        if (((unsigned int*)data)[0] == 0x4000 && ((unsigned int*)data)[1] != 0x4000) {
            lbl_8026A1E4.m_unk28 = true;
            fn_8006F588();
        }
        break;
    }
}

// 0x8003F5B0
void CGuiScreenOptions::Reset() {
    lbl_80269D84.AddListener(this, 2, 0);
    lbl_80269D84.AddListener(this, 0x3F, 0);
    lbl_80269D84.AddListener(this, 0x40, 0);
    lbl_8026A1E4.m_unk28 = true;
    m_cheatCount = 0;
    m_animating = false;
    fn_80032CAC(3);
    m_mode = MODE_MAIN;
    m_mainSelection = 0;
    m_mainTop = 0;
    InitColours();
    ShowMainPage(false);
    ShowControllerPage(false);
    ShowControllerConfig1(false);
    ShowControllerConfig2(false);
    ShowDifficultyPage(false);
    ShowHighScoresPage(false);
    ShowMoviesPage(false);
    ShowSoundPage(false);
    ShowPage6(false);
    ShowPage7(false);

    Scrooby::Sprite* truckD = m_page->GetSprite(s_truckD);
    Scrooby::Sprite* truck = m_page->GetSprite(s_truck);
    truckD->SetIndex(0);
    int truckY;
    int truckDY;
    int unused;
    truck->GetBoundingBox(unused, truckY, unused, unused);
    truckD->GetBoundingBox(unused, truckDY, unused, unused);
    int width = lbl_8026A700.GetWidth();
    int truckX = (int)(0.1f * (float)(width - 0x2B)) + 0x106;
    int truckDX = (int)(0.1f * (float)(width - 0x2B)) + 0x2B;
#ifdef PORT
    truck->SetTranslation(width, truckY);
#else
    truck->SetPosition(width, truckY);
#endif
#ifdef PORT
    truckD->SetTranslation(width, truckDY);
#else
    truckD->SetPosition(width, truckDY);
#endif
    truck->SetVisible(true);
    truckD->SetVisible(true);

    CGuiSequencer* sequencer = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(truck, 0x3A9, sequencer);
    step->MoveXY(width + 0xDB, truckX, truckY, truckY);
    sequencer->AddStep(step);
    step = new CGuiSequencerStep(truck, 0x138, sequencer);
    step->MoveXY(truckX, 0x106, truckY, truckY);
    sequencer->AddStep(step);
    AddSequencer(sequencer);

    sequencer = new CGuiSequencer(this);
    step = new CGuiSequencerStep(truckD, 0x3A9, sequencer);
    step->MoveXY(width, truckDX, truckDY, truckDY);
    sequencer->AddStep(step);
    step = new CGuiSequencerStep(truckD, 0x138, sequencer);
    step->MoveXY(truckDX, 0x2B, truckDY, truckDY);
    sequencer->AddStep(step);
    AddSequencer(sequencer);

    fn_8006F3C8(0x10);
    CGuiScreenBackground::Reset();
}

// 0x8003FA34
void CGuiScreenOptions::Show() {
    ShowMainPage(true);
    CreateMainMenu();
    CGuiScreenBackground::Show();
}

// 0x8003FA74
void CGuiScreenOptions::Hide() {
    lbl_80269D84.RemoveAll(this);
    Scrooby::Sprite* truckD = m_page->GetSprite(s_truckD);
    Scrooby::Sprite* truck = m_page->GetSprite(s_truck);
    truckD->SetIndex(0);
    int truckY;
    int truckDY;
    int unused;
    truck->GetBoundingBox(unused, truckY, unused, unused);
    truckD->GetBoundingBox(unused, truckDY, unused, unused);
    int width = lbl_8026A700.m_width;
    int truckX = (int)(0.1f * (float)(width - 0x2B)) + 0x106;
    int truckDX = (int)(0.1f * (float)(width - 0x2B)) + 0x2B;
    truck->SetVisible(true);
    truckD->SetVisible(true);

    CGuiSequencer* sequencer = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(truck, 0x138, sequencer);
    step->MoveXY(0x106, truckX, truckY, truckY);
    sequencer->AddStep(step);
    step = new CGuiSequencerStep(truck, 0x3A9, sequencer);
    step->MoveXY(truckX, width + 0xDB, truckY, truckY);
    sequencer->AddStep(step);
    AddSequencer(sequencer);

    sequencer = new CGuiSequencer(this);
    step = new CGuiSequencerStep(truckD, 0x138, sequencer);
    step->MoveXY(0x2B, truckDX, truckDY, truckDY);
    sequencer->AddStep(step);
    step = new CGuiSequencerStep(truckD, 0x3A9, sequencer);
    step->MoveXY(truckDX, width, truckDY, truckDY);
    sequencer->AddStep(step);
    AddSequencer(sequencer);

    ShowMainPage(false);
    fn_8006F3C8(0x11);
    DestroyMenu();
    CGuiScreenBackground::Hide();
}

// 0x8003FDC8
void CGuiScreenOptions::ShowMainPage(bool show) {
    char buf[256];
    for (int i = 0; i < 5; i++) {
        sprintf(buf, "txt_Menu%d", i + 1);
        ShowElement(m_page->GetText(buf), show);
    }
    ShowElement(m_page->GetSprite("spt_UpArrow"), show);
    ShowElement(m_page->GetSprite("spt_DownArrow"), show);
    ShowElement(m_page->GetText("mtxt_HelpText"), show);
    ShowElement(m_page->GetText("mtxt_HelpText2"), show);
}

#pragma auto_inline off
// 0x8003FF64
void CGuiScreenOptions::ShowControllerPage(bool show) {
    ShowElement(m_page->GetText("Steering"), show);
    ShowElement(m_page->GetText("Gas"), show);
    ShowElement(m_page->GetText("Brake_Reverse"), show);
    ShowElement(m_page->GetText("HandBrake"), show);
    ShowElement(m_page->GetText("Horn"), show);
    ShowElement(m_page->GetText("LookBack"), show);
    ShowElement(m_page->GetText("Reset"), show);
    ShowElement(m_page->GetText("Pause"), show);
    ShowElement(m_page->GetText("Vibration"), show);
    ShowElement(m_page->GetText("VibrationButton"), show);
    ShowElement(m_page->GetSprite("sptVibrationButton"), show);
    ShowElement(m_page->GetText("mtxt_ContTitle"), show);
    ShowElement(m_page->GetSprite("spt_LArrow"), show);
    ShowElement(m_page->GetSprite("spt_RArrow"), show);
    ShowElement(m_page->GetSprite("sptCtrlBackground"), show);
}

// 0x8004032C
void CGuiScreenOptions::ShowControllerConfig1(bool show) {
    ShowElement(m_page->GetGroup("Steering1"), show);
    ShowElement(m_page->GetGroup("Gas1"), show);
    ShowElement(m_page->GetGroup("Brake1"), show);
    ShowElement(m_page->GetGroup("HandBrake1"), show);
    ShowElement(m_page->GetGroup("Horn1"), show);
    ShowElement(m_page->GetGroup("LookBack1"), show);
    ShowElement(m_page->GetGroup("Reset1"), show);
    ShowElement(m_page->GetGroup("Pause1"), show);
    ShowElement(m_page->GetText("mtxt_Vibration1"), show);
}

// 0x8004058C
void CGuiScreenOptions::ShowControllerConfig2(bool show) {
    ShowElement(m_page->GetGroup("Steering2"), show);
    ShowElement(m_page->GetGroup("Gas2"), show);
    ShowElement(m_page->GetGroup("Brake2"), show);
    ShowElement(m_page->GetGroup("HandBrake2"), show);
    ShowElement(m_page->GetGroup("Horn2"), show);
    ShowElement(m_page->GetGroup("LookBack2"), show);
    ShowElement(m_page->GetGroup("Reset2"), show);
    ShowElement(m_page->GetGroup("Pause2"), show);
    ShowElement(m_page->GetText("mtxt_Vibration2"), show);
}

// 0x800407EC
void CGuiScreenOptions::ShowDifficultyPage(bool show) {
    ShowElement(m_page->GetText("Easy"), show);
    ShowElement(m_page->GetText("Medium"), show);
    ShowElement(m_page->GetText("Hard"), show);
    ShowElement(m_page->GetSprite("mspt_Difficulty"), show);
    ShowElement(m_page->GetText("mtxt_OptionHelpText"), show);
}

#pragma auto_inline reset

// 0x80040954
void CGuiScreenOptions::ShowHighScoresPage(bool show) {
    char buf[256];
    for (int i = 0; i < 10; i++) {
        sprintf(buf, "HS%d", i + 1);
        ShowElement(m_page->GetText(buf), show);
    }
}

// 0x800409F0
void CGuiScreenOptions::ShowMoviesPage(bool show) {
    ShowElement(m_page->GetText("Movie1"), show);
    ShowElement(m_page->GetText("Movie2"), show);
}

#pragma auto_inline off
// 0x80040A9C
void CGuiScreenOptions::ShowSoundPage(bool show) {
    ShowElement(m_page->GetGroup("grp_Sound"), show);
    ShowElement(m_page->GetText("txt_Music"), show);
    ShowElement(m_page->GetText("txt_Voice"), show);
    ShowElement(m_page->GetText("txt_Effect"), show);
    ShowElement(m_page->GetGroup("grp_Stereo"), show);
    UpdateVolumeBars();
}

#pragma auto_inline reset

// 0x80040C14
void CGuiScreenOptions::ShowPage6(bool show) {
}

// 0x80040C18
void CGuiScreenOptions::ShowPage7(bool show) {
}

// 0x80040C1C
void CGuiScreenOptions::InitColours() {
    char buf[256];
    char buf2[256];
    Scrooby::Drawable* drawable;
    for (int i = 0; i < 5; i++) {
        sprintf(buf, "txt_Menu%d", i + 1);
        drawable = m_page->GetText(buf);
        drawable->SetColour(s_white);
    }
    drawable = m_page->GetText("Easy");
    drawable->SetColour(s_white);
    drawable = m_page->GetText("Medium");
    drawable->SetColour(s_white);
    drawable = m_page->GetText("Hard");
    drawable->SetColour(s_white);
    for (int i = 0; i < 10; i++) {
        sprintf(buf2, "HS%d", i + 1);
        drawable = m_page->GetText(buf2);
        drawable->SetColour(s_white);
    }
    drawable = m_page->GetText("Movie1");
    drawable->SetColour(s_white);
    drawable = m_page->GetText("Movie2");
    drawable->SetColour(s_white);
    drawable = m_page->GetText("txt_Music");
    drawable->SetColour(s_white);
    drawable = m_page->GetText("txt_Voice");
    drawable->SetColour(s_white);
    drawable = m_page->GetText("txt_Effect");
    drawable->SetColour(s_white);
}

// 0x80040F5C
void CGuiScreenOptions::TruckIn() {
    ClearSequencers();
    Scrooby::Sprite* truckD = m_page->GetSprite(s_truckD);
    CGuiSequencerStep* step;
    CGuiSequencer* sequencer = new CGuiSequencer(this);
    for (int i = 0; i < 5; i++) {
        step = new CGuiSequencerStep(truckD, 0x28, sequencer);
        step->SetFrame(i);
        sequencer->AddStep(step);
    }
    step->SetCallback(this);
    fn_8006F3C8(0x12);
    AddSequencer(sequencer);
    m_animating = true;
}

// 0x80041054
void CGuiScreenOptions::TruckOut() {
    ClearSequencers();
    Scrooby::Sprite* truckD = m_page->GetSprite(s_truckD);
    CGuiSequencerStep* step;
    CGuiSequencer* sequencer = new CGuiSequencer(this);
    for (int i = 0; i < 5; i++) {
        step = new CGuiSequencerStep(truckD, 0x28, sequencer);
        step->SetFrame(4 - i);
        sequencer->AddStep(step);
    }
    fn_8006F3C8(0x12);
    AddSequencer(sequencer);
    m_animating = false;
}

#pragma auto_inline reset

// 0x80041134
void CGuiScreenOptions::HandleMainMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 2:
    case 4:
        if (m_menu) {
            Scrooby::Text* help = m_page->GetText("mtxt_HelpText");
            Scrooby::Text* help2 = m_page->GetText("mtxt_HelpText2");
            int index = GetSelection(m_menu);
            if (index >= 5) {
                index++;
            }
            help->SetIndex(index);
            help2->SetIndex(index);
        }
        break;
    case 11:
        if (m_menu) {
            SelectMainItem(GetSelection(m_menu), param1);
        }
        break;
    case 8:
        fn_8006F3C8(8);
        m_parent->HandleMessage(0x1E, lbl_802A1298, 0);
        break;
    }
}

// 0x8004126C
void CGuiScreenOptions::HandleControllerMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 3:
    case 5: {
        bool config = message == 3;
        SetControllerConfig(config);
        fn_8006F3C8(2);
        break;
    }
    case 9: {
        int index = 0;
        m_vibration = !m_vibration;
        if (m_vibration) {
            index = 1;
        }
        m_page->GetText("mtxt_Vibration1")->SetIndex(index);
        m_page->GetText("mtxt_Vibration2")->SetIndex(index);
        fn_8006F3C8(2);
        break;
    }
    case 11:
        ::SetControllerConfig(m_controller, m_config);
        lbl_8026A11C.fn_800064FC(m_controller, m_vibration);
        ShowControllerPage(false);
        ShowControllerConfig1(false);
        ShowControllerConfig2(false);
        BackToMain();
        break;
    case 8:
        ShowControllerPage(false);
        ShowControllerConfig1(false);
        ShowControllerConfig2(false);
        BackToMain();
        break;
    }
}

// 0x800413FC
void CGuiScreenOptions::HandleDifficultyMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 2:
    case 4:
        UpdateDifficulty();
        break;
    case 11:
        if (m_menu) {
            int difficulty;
            int selection = GetSelection(m_menu);
            switch (selection) {
            case 0:
                difficulty = 0;
                break;
            case 1:
                difficulty = 1;
                break;
            case 2:
                difficulty = 2;
                break;
            default:
                difficulty = 0;
                break;
            }
            SetDifficulty(lbl_80269DA4, difficulty);
            ShowDifficultyPage(false);
            BackToMain();
        }
        break;
    case 8:
        ShowDifficultyPage(false);
        BackToMain();
        break;
    }
}

// 0x800414D8
void CGuiScreenOptions::HandleHighScoresMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 11:
    case 8:
        char buf[256];
        for (int i = 0; i < 10; i++) {
            sprintf(buf, "HS%d", i + 1);
            ShowElement(m_page->GetText(buf), false);
        }
        BackToMain();
        break;
    }
}

// 0x80041588
void CGuiScreenOptions::HandleMoviesMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 11: {
        int selection = GetSelection(m_menu);
        int unused[2]; // frame filler
        if (lbl_80269DA4.fn_80017968() < 1000000 && selection == 1) {
            fn_8006F3C8(6);
        } else {
            fn_8006F3C8(0);
            if (selection == 0) {
                if (lbl_80269D14.GetState() != 0x4000) {
                    fn_8006F5B0();
                    lbl_8026ADCC.m_unk24 = 2;
                    lbl_80269D14.PushState(0x4000, false);
                }
            } else {
                m_mode = MODE_MOVIE_PLAYING;
                fn_8004CE64(&lbl_8026A2CC, 0);
                fn_8004CEFC(&lbl_8026A2CC, 0x17, 0, 0, lbl_8026A700.GetWidth(), lbl_8026A700.m_height, 0);
            }
        }
        break;
    }
    case 8:
        fn_8006F3C8(8);
        ShowElement(m_page->GetText("Movie1"), false);
        ShowElement(m_page->GetText("Movie2"), false);
        BackToMain();
        break;
    }
}

// 0x80041728
void CGuiScreenOptions::HandleSoundMessage(int message, unsigned int param1, unsigned int param2) {
    int selection = GetSelection(m_menu);
    switch (message) {
    case 2:
    case 4: {
        Scrooby::Sprite* right = m_page->GetSprite("spt_Right");
        Scrooby::Sprite* left = m_page->GetSprite("spt_Left");
        if (selection == 3) {
            right->SetVisible(true);
            left->SetVisible(true);
        } else {
            right->SetVisible(false);
            left->SetVisible(false);
            UpdateVolumeBars();
        }
        break;
    }
    case 3:
    case 5:
        if (selection == 3) {
            m_stereo = !m_stereo;
            Scrooby::Text* stereo = m_page->GetText("mtxt_Stereo");
            if (m_stereo == 1) {
                stereo->SetIndex(0);
            } else {
                stereo->SetIndex(1);
            }
            fn_8006F3C8(2);
        } else {
            if (message == 5) {
                m_volume[selection]--;
                if (m_volume[selection] < 0) {
                    m_volume[selection] = 0;
                }
            } else {
                m_volume[selection]++;
                if (m_volume[selection] > 9) {
                    m_volume[selection] = 9;
                }
            }
            if (selection == 0) {
                lbl_80269DA4.SetVolume1(m_volume[0]);
                fn_8006F3C8(3);
            } else if (selection == 1) {
                lbl_80269DA4.SetVolume0(m_volume[1]);
                fn_8006F3C8(4);
            } else if (selection == 2) {
                int voice = lbl_80269DA4.GetVolume0();
                lbl_80269DA4.SetVolume0(m_volume[2]);
                fn_8006F3C8(5);
                lbl_80269DA4.SetVolume0(voice);
                lbl_80269DA4.SetVolume2(m_volume[2]);
            }
            UpdateVolumeBars();
        }
        break;
    case 11:
        lbl_80269DA4.fn_80018340(m_stereo);
        ShowSoundPage(false);
        BackToMain();
        break;
    case 8:
        for (int i = 0; i < 4; i++) {
            if (i == 0) {
                lbl_80269DA4.SetVolume1(m_savedVolume[0]);
            } else if (i == 1) {
                lbl_80269DA4.SetVolume0(m_savedVolume[1]);
            } else if (i == 2) {
                lbl_80269DA4.SetVolume2(m_savedVolume[2]);
            }
        }
        ShowSoundPage(false);
        BackToMain();
        break;
    }
}

// 0x80041A60
void CGuiScreenOptions::HandlePage6Message(int message, unsigned int param1, unsigned int param2) {
}

// 0x80041A64
void CGuiScreenOptions::HandlePage7Message(int message, unsigned int param1, unsigned int param2) {
}

// 0x80041A68
void CGuiScreenOptions::SetControllerConfig(bool config) {
    m_config = config;
    Scrooby::Text* title = m_page->GetText("mtxt_ContTitle");
    title->SetIndex(m_config != 0 ? 1 : 0);
    ShowElement(m_page->GetSprite("spt_LArrow"), config);
    ShowElement(m_page->GetSprite("spt_RArrow"), !config);
    ShowControllerConfig1(!config);
    ShowControllerConfig2(config);
}

// 0x80041B90
void CGuiScreenOptions::UpdateDifficulty() {
    if (m_menu) {
        Scrooby::Sprite* sprite = m_page->GetSprite("mspt_Difficulty");
        sprite->SetIndex(GetSelection(m_menu));
        Scrooby::Text* text = m_page->GetText("mtxt_OptionHelpText");
        text->SetIndex(GetSelection(m_menu));
    }
}

#pragma auto_inline off
// 0x80041C2C
void CGuiScreenOptions::UpdateVolumeBars() {
    int selection;
    if (m_menu && m_mainSelection == 3 && (selection = GetSelection(m_menu)) != 3) {
        int volume = m_volume[selection];
        int i;
        for (i = 0; i < volume; i++) {
            ShowElement(m_volumeBars[i], true);
        }
        for (; i < 9; i++) {
            m_volumeBars[i]->SetVisible(false);
        }
    }
}

#pragma auto_inline reset

// NONMATCHING: frame 0x3B0 vs target 0x3B8 and the vibration index lands in r28 instead of r26; rest identical
// 0x80041D04
void CGuiScreenOptions::SelectMainItem(int item, unsigned int controller) {
    m_mainSelection = GetSelection(m_menu);
    m_mainTop = GetTop(m_menu);
    // Case numbers from the jump table at 0x80209E6C (the code alone does not fix them): the
    // menu lists Load Game, Controls, Game Difficulty, Sound Settings, View High Scores,
    // View Movies, Game Credits (CreateMainMenu).
    switch (item) {
    case 1: {
        DestroyMenu();
        fn_8006F3C8(0);
        ShowControllerPage(true);
        m_mode = MODE_CONTROLLER;
        m_controller = controller;
        if (GetControllerConfig(m_controller) == 0) {
            SetControllerConfig(false);
        } else {
            SetControllerConfig(true);
        }
        int index = 0;
        m_vibration = lbl_8026A11C.fn_80006548(m_controller);
        if (m_vibration) {
            index = 1;
        }
        m_page->GetText("mtxt_Vibration1")->SetIndex(index);
        m_page->GetText("mtxt_Vibration2")->SetIndex(index);
        break;
    }
    case 2:
        DestroyMenu();
        TruckIn();
        CreateDifficultyMenu();
        UpdateDifficulty();
        m_mode = MODE_DIFFICULTY;
        break;
    case 4: {
        DestroyMenu();
        TruckIn();
        char score[256];
        char line[256];
        char buf[256];
        int scores[10];
        char names[10][4];
        lbl_80269DA4.fn_80017F80(names, scores);
        for (int i = 0; i < 10; i++) {
            sprintf(buf, "HS%d", i + 1);
            Scrooby::Text* text = m_page->GetText(buf);
            if (text) {
                fn_80018AF0(scores[i], score, true, ',');
                sprintf(line, "%2d. %3s  %s", i + 1, names[i], score);
                text->SetString(0, line);
            }
        }
        m_mode = MODE_HIGHSCORES;
        break;
    }
    case 6:
        DestroyMenu();
        m_parent->HandleMessage(0x1E, 0x12, 0);
        break;
    case 5:
        DestroyMenu();
        TruckIn();
        CreateMoviesMenu();
        m_mode = MODE_MOVIES;
        break;
    case 3:
        DestroyMenu();
        TruckIn();
        CreateSoundMenu();
        m_mode = MODE_SOUND;
        break;
    case 0:
        fn_8006F3C8(0);
        DestroyMenu();
        lbl_802A8E94 = true;
        m_parent->HandleMessage(0x1E, 0x11, 0);
        break;
    }
}

// 0x80042204
void CGuiScreenOptions::BackToMain() {
    if (m_mode == MODE_CONTROLLER) {
        fn_8006F3C8(0);
    } else {
        TruckOut();
    }
    CreateMainMenu();
    m_mode = MODE_MAIN;
}

// 0x8004225C
void CGuiScreenOptions::CreateMainMenu() {
    DestroyMenu();
    m_menu = new CGuiMenuScroll(this);
    m_menu->SetColour(s_white);
    char buf[256];
    for (int i = 0; i < 5; i++) {
        sprintf(buf, "txt_Menu%d", i + 1);
        Scrooby::Text* text = m_page->GetText(buf);
        if (text) {
            m_menu->AddText(text);
        }
    }
    m_menu->AddString(lbl_8027ADAC.GetString(0), true);
    m_menu->AddString(lbl_8027ADAC.GetString(1), true);
    m_menu->AddString(lbl_8027ADAC.GetString(7), true);
    m_menu->AddString(lbl_8027ADAC.GetString(11), true);
    m_menu->AddString(lbl_8027ADAC.GetString(2), true);
    m_menu->AddString(lbl_8027ADAC.GetString(5), true);
    m_menu->AddString(lbl_8027ADAC.GetString(6), true);
    m_menu->SetArrows(m_page->GetSprite("spt_UpArrow"),
                      m_page->GetSprite("spt_DownArrow"));
    m_menu->SetSelection(m_mainSelection);
    m_menu->SetTop(m_mainTop);
    Scrooby::Text* help = m_page->GetText("mtxt_HelpText");
    Scrooby::Text* help2 = m_page->GetText("mtxt_HelpText2");
    int index = GetSelection(m_menu);
    if (index >= 5) {
        index++;
    }
    help->SetIndex(index);
    help2->SetIndex(index);
}

// NONMATCHING: the s_white SetColour temp sits at sp+0xC instead of sp+0x10 (target has one more 4-byte slot below it); code otherwise identical
// 0x80042544
void CGuiScreenOptions::CreateDifficultyMenu() {
    DestroyMenu();
    m_menu = new CGuiMenuScroll(this);
    m_menu->SetColour(s_white);
    Scrooby::Text* text = m_page->GetText("Easy");
    m_menu->AddText(text);
    m_menu->AddText(m_page->GetText("Medium"));
    m_menu->AddText(m_page->GetText("Hard"));
    m_menu->AddString(lbl_8027ADAC.GetString(8), true);
    m_menu->AddString(lbl_8027ADAC.GetString(9), true);
    m_menu->AddString(lbl_8027ADAC.GetString(10), true);
    m_menu->SetArrows(0, 0);
    int difficulty = lbl_80269DA4.m_unkC;
    switch (difficulty) {
    case 0:
        m_menu->SetSelection(0);
        break;
    case 1:
        m_menu->SetSelection(1);
        break;
    case 2:
        m_menu->SetSelection(2);
        break;
    }
}

// 0x80042744
void CGuiScreenOptions::CreateMoviesMenu() {
    DestroyMenu();
    m_menu = new CGuiMenuScroll(this);
    m_menu->SetColour(s_white);
    Scrooby::Text* text = m_page->GetText("Movie1");
    m_menu->AddText(text);
    m_menu->AddText(m_page->GetText("Movie2"));
    m_menu->AddString(lbl_8027ADAC.GetString(3), true);
    bool unlocked = lbl_80269DA4.fn_80017968() >= 1000000;
    m_menu->AddString(lbl_8027ADAC.GetString(4), unlocked);
    m_menu->SetArrows(0, 0);
    m_menu->SetSelection(0);
}

// 0x800428C0
void CGuiScreenOptions::CreateSoundMenu() {
    DestroyMenu();
    m_menu = new CGuiMenuScroll(this);
    m_menu->SetColour(s_white);
    Scrooby::Text* text = m_page->GetText("txt_Music");
    m_menu->AddText(text);
    m_menu->AddText(m_page->GetText("txt_Effect"));
    m_menu->AddText(m_page->GetText("txt_Voice"));
    m_menu->AddText(m_page->GetText("mtxt_Stereo"));
    m_menu->AddString(lbl_8027ADAC.GetString(12), true);
    m_menu->AddString(lbl_8027ADAC.GetString(13), true);
    m_menu->AddString(lbl_8027ADAC.GetString(14), true);
    m_menu->AddString(lbl_8027ADAC.GetString(15), true);
    m_page->GetSprite("spt_Right")->SetVisible(false);
    m_page->GetSprite("spt_Left")->SetVisible(false);
    m_menu->SetArrows(0, 0);
    m_menu->SetSelection(0);
    m_volume[0] = lbl_80269DA4.GetVolume1();
    m_savedVolume[0] = lbl_80269DA4.GetVolume1();
    UpdateVolumeBars();
    m_menu->SetSelection(1);
    m_volume[1] = lbl_80269DA4.GetVolume0();
    m_savedVolume[1] = lbl_80269DA4.GetVolume0();
    UpdateVolumeBars();
    m_menu->SetSelection(2);
    m_volume[2] = lbl_80269DA4.GetVolume2();
    m_savedVolume[2] = lbl_80269DA4.GetVolume2();
    UpdateVolumeBars();
    m_stereo = lbl_80269DA4.fn_80018308();
    Scrooby::Text* stereo = m_page->GetText("mtxt_Stereo");
    if (m_stereo == 1) {
        stereo->SetIndex(0);
    } else {
        stereo->SetIndex(1);
    }
    m_menu->SetSelection(0);
    UpdateVolumeBars();
}

// NONMATCHING: frame 0x198 vs target 0x1A0 (8 bytes of unknown inline temp); code otherwise identical
// 0x80042C30
void CGuiScreenOptions::DestroyMenu() {
    if (m_mode == MODE_MAIN && m_menu) {
        int selected = GetSelection(m_menu) - GetTop(m_menu);
        for (int i = 0; i < 5; i++) {
            char buf[256];
            sprintf(buf, "txt_Menu%d", i + 1);
            Scrooby::Text* text = m_page->GetText(buf);
            if (text) {
                if (i == selected) {
                    text->SetColour(s_white);
                    int width;
                    int height;
                    text->GetBoundingBoxSize(width, height);
                    rmt::Matrix matrix;
                    matrix.Identity();
                    text->SetTransform(matrix);
                    text->Translate(-width / 2, -height / 2);
                    text->Scale(1.05f);
                    text->Translate(width / 2, height / 2);
                } else {
                    text->SetColour(s_grey);
                }
            }
        }
    }
    if (m_menu) {
        delete m_menu;
    }
    m_menu = 0;
}

// 0x80042E08
void CGuiScreenOptions::OnStepDone() {
    switch (m_mode) {
    case MODE_DIFFICULTY:
        ShowDifficultyPage(true);
        break;
    case MODE_HIGHSCORES:
        char buf[256];
        for (int i = 0; i < 10; i++) {
            sprintf(buf, "HS%d", i + 1);
            ShowElement(m_page->GetText(buf), true);
        }
        break;
    case MODE_MOVIES:
        ShowElement(m_page->GetText("Movie1"), true);
        ShowElement(m_page->GetText("Movie2"), true);
        break;
    case MODE_SOUND:
        ShowSoundPage(true);
        break;
    }
}

// 0x80042F60
#ifdef PORT
void CGuiScreenOptions::OnStepUpdate(int unk, int duration, float t) { // see CGuiScreenOptions.h
#else
void CGuiScreenOptions::OnStepUpdate(float t, int unk, int duration) {
#endif
}

// (merged from game/CGuiScreenOptions_2.cpp)
// @rename 0x80042F64 __sinit_CGuiScreenOptions_cpp
// (merged from game/CGuiScreenOptions_3.cpp)
// @rename 0x80042FBC @64@OnStepDone__17CGuiScreenOptionsFv
// @rename 0x80042FC4 @64@OnStepUpdate__17CGuiScreenOptionsFfii
// @rename 0x80042FCC @68@HandleEvent__17CGuiScreenOptionsFiPvUi
// @rename 0x80042FD4 @68@__dt__17CGuiScreenOptionsFv
// @rename 0x80042FDC GetTitle__17CGuiScreenOptionsFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
