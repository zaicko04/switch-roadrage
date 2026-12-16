// UNIT-NOTE: the real TU (CGuiPauseMenu.cpp in the original) runs .text 0x8002A1B0-0x8002CCF4 and
// .data 0x80207F18-0x80208368: CGuiPauseMenu, then the CGuiPM* submenus (MainMenu, SoundSettings,
// Confirmation, ControllerUnplugged), the TU's __sinit at 0x8002CC18 (file-scope Vectors and a
// handle in bss/sbss), the EventListener-in-CGuiPauseMenu thunks @36@HandleEvent 0x8002CC6C and
// @36@__dt__ 0x8002CC74, and the weak inline submenu functions 0x8002CC7C-0x8002CCF4.
#include "game/CGuiPauseMenu.h"
#include "game/CGuiMenuStatic.h"
#include "game/CGameSettings.h"
#include "game/GameLoopInfo.h"

// TODO(header): Scrooby stand-ins with the slots used here (layouts as in CGuiOverlay.h)
#ifndef SCROOBY_PAUSEMENU_TODO_GUI3
#define SCROOBY_PAUSEMENU_TODO_GUI3
#ifdef PORT
#include "port/scrooby_iface.h"
namespace Scrooby {
typedef Text TextC;
typedef Page PageS;
} // namespace Scrooby
#else
namespace Scrooby {
class Sprite : public virtual BoundedDrawable {
public:
    virtual void SetIndex(int index); // +0x8
};
class TextC : public virtual BoundedDrawable {
public:
    virtual void tvf08();
    virtual void SetColour(tColour colour); // +0xC
    virtual void tvf10();
    virtual void tvf14();
    virtual void SetIndex(int index); // +0x18
};
class PageS : public virtual Drawable {
public:
    virtual void pvf08();
    virtual Sprite* GetSprite(const char* name); // +0xC
    virtual void pvf10();
    virtual Text* GetText(const char* name);   // +0x14
    virtual void pvf18();
    virtual Group* GetGroup(const char* name); // +0x1C
    virtual void pvf20();
    virtual void pvf24();
    virtual void pvf28();
    virtual void pvf2C();
    virtual void pvf30();
    virtual void pvf34();
    virtual void pvf38();
    virtual void pvf3C();
    virtual Layer* GetLayer(const char* name); // +0x40
};
} // namespace Scrooby
#endif // PORT
#endif
// end TODO(header)

// TODO(header): globals and helpers used here
extern "C" EventManager lbl_80269D84;
extern "C" GameLoop lbl_80269D14;
extern "C" void fn_8006F3C8(int sound);         // play a front-end sound
// (CGameControllerSystem.h redefines EventListener, so only the two methods used are declared)
class CGameControllerSystem {
public:
    void fn_80006464(int index, bool on); // set vibration (Fib: the second parameter is a bool)
    bool fn_800064B8(int index);        // vibration enabled (bool, unlike the int in its header)
    unsigned char m_pad0[0x54];
};
extern "C" CGameControllerSystem lbl_8026A11C;
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// TODO(header): camera (the player's +0x10 object); camera mode index at +0x9C
struct PMCamera {
    unsigned char m_pad0[0x9C];
    unsigned int m_mode; // 0x9C
};
extern "C" void fn_800A2674(PMCamera* camera);             // next camera mode
extern "C" void fn_800A24C4(PMCamera* camera);             // previous camera mode
extern "C" void fn_800A0458(PMCamera* camera, float time);
// end TODO(header)

// TODO(header): Player (lbl_8026AA48, size 0x30)
struct PMPlayer {
    unsigned char m_pad0[0x10];
    PMCamera* m_camera; // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" PMPlayer lbl_8026AA48[2];
// end TODO(header)

#include "game/PlayList.h"

// TODO(header): message slot of CGuiEntity-derived classes (CGuiSequencer), front-end flow state
struct CGuiPMEntity : public CGuiEntity {
    CGuiPMEntity() : CGuiEntity(0) {}
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // +0xC
};
#ifndef GAME_GUIFLOW_TODO_OVL
#define GAME_GUIFLOW_TODO_OVL
struct GuiFlowView {
    unsigned char m_pad0[0x54];
    int m_nextScreen; // 0x54
};
extern "C" GuiFlowView lbl_8026A1E4;
#endif
// end TODO(header)

// TODO(header): rmt::Vector (radmath) and the 8-byte handle of the header statics
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)

static inline int GetSettingsUnk4() {
    return lbl_80269DA4.m_unk4;
}


static inline int GetSelection(CGuiMenuStatic* menu) {
    return menu->m_selection;
}

static inline void SetTextIndex(Scrooby::Text* text, int index) {
    ((Scrooby::TextC*)text)->SetIndex(index);
}

struct CGuiPMColour : public tColour {
    CGuiPMColour(unsigned int argb) { c = argb; }
};

static const int kPauseMenuId = 0x26;

// 0x8002A1B0
CGuiPauseMenu::CGuiPauseMenu(Scrooby::Screen* project, CGuiEntity* parent)
    : CGuiWindow(kPauseMenuId, parent) {
    m_project = project;
    m_menuTitles = 0;
    m_accept = 0;
    m_back = 0;
    m_acceptBack = 0;
    m_plugged[0] = true;
    m_plugged[1] = true;
    m_unplugged = new CGuiPMControllerUnplugged(this);
    m_mainMenu = new CGuiPMMainMenu(this);
    m_soundSettings = new CGuiPMSoundSettings(this);
    m_confirmation = new CGuiPMConfirmation(this);
    Scrooby::PageS* page = (Scrooby::PageS*)m_project->GetPage("PauzMenu");
    int unused[2]; // unknown 8 bytes of locals (the frame size needs them)
    m_menuTitles = page->GetSprite("msptMenuTitles");
    m_accept = page->GetGroup("grpAccept");
    m_back = page->GetGroup("grpBack");
    m_acceptBack = page->GetGroup("grpAcceptBack");
    page->SetVisible(false);
    lbl_80269D84.AddListener(this, 0x3E, 0);
    lbl_80269D84.AddListener(this, 0x3D, 0);
}

// 0x8002A3C0
CGuiPauseMenu::~CGuiPauseMenu() {
    delete m_unplugged;
    delete m_mainMenu;
    delete m_soundSettings;
    delete m_confirmation;
    lbl_80269D84.RemoveListener(this, 0x3E);
    lbl_80269D84.RemoveListener(this, 0x3D);
}

// 0x8002A4F8
void CGuiPauseMenu::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x3E:
        for (int i = 0; i < 2; i++) {
            if (lbl_80269DA4.fn_80017948(i) == (int)data) {
                m_plugged[i] = false;
                lbl_80269D14.m_unk58 = i;
                SetSubMenu(kUnplugged, 0);
            }
        }
        break;
    case 0x3D: {
        bool allPlugged = true;
        for (int i = 0; i < 2; i++) {
            if (lbl_80269DA4.fn_80017948(i) == (int)data) {
                m_plugged[i] = true;
            }
            if (!m_plugged[i]) {
                lbl_80269D14.m_unk58 = i;
                allPlugged = false;
            }
        }
        if (allPlugged == true) {
            SetSubMenu(kMainMenu, 0);
        } else {
            SetSubMenu(kUnplugged, 0);
        }
        break;
    }
    }
}

// 0x8002A620
void CGuiPauseMenu::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (message > 1 && message < 0x10) {
        int player = lbl_80269D14.m_unk58;
        if ((int)param1 != lbl_80269DA4.fn_80017948(player)) {
            return;
        }
    } else {
        if ((unsigned int)(message - 0x24) <= 1) {
            return;
        }
        if (message == 0x28) {
            ((CGuiWindow*)m_parent)->HandleMessage(0x28, 0, 0);
        } else if (message == 0x1A) {
            ((CGuiWindow*)m_parent)->HandleMessage(0x1A, 0, 0);
        }
    }
    if (m_state == 2) {
        if (message == 6) {
            fn_8006F3C8(0x25);
            lbl_80269D14.PopState(true);
        } else {
            switch (m_subMenu) {
            case kUnplugged:
                m_unplugged->HandleMessage(message, param1, param2);
                break;
            case kMainMenu:
                m_mainMenu->HandleMessage(message, param1, param2);
                break;
            case kSoundSettings:
                m_soundSettings->HandleMessage(message, param1, param2);
                break;
            case kConfirmRestart:
            case kConfirmQuit:
                m_confirmation->HandleMessage(message, param1, param2);
                break;
            }
        }
    }
    if (message == 0x22) {
        if (m_state == 4 || m_state == 0) {
            return;
        }
        Hide();
        ClearSequencers();
        m_state = 0;
    } else {
        CGuiWindow::HandleMessage(message, param1, param2);
    }
}

// 0x8002A844
void CGuiPauseMenu::Reset() {
    m_unplugged->Reset();
    m_mainMenu->Reset();
    m_soundSettings->Reset();
    m_confirmation->Reset();
    SetSubMenu(kMainMenu, 0);
    Scrooby::PageS* page = (Scrooby::PageS*)m_project->GetPage("PauzMenu");
    page->GetLayer("Background")->SetVisible(true);
    page->SetVisible(true);
}

// 0x8002A934
void CGuiPauseMenu::Show() {
}

// 0x8002A938
void CGuiPauseMenu::Hide() {
    m_project->GetPage("PauzMenu")->SetVisible(false);
}

// 0x8002A988
// Matches with a frame filler (8 bytes of unused locals in the target).
void CGuiPauseMenu::SetSubMenu(int subMenu, int unused) {
    m_subMenu = subMenu;
    int pad[2]; // frame filler
    m_unplugged->Hide();
    m_mainMenu->Hide();
    m_soundSettings->Hide();
    m_confirmation->Hide();
    switch (m_subMenu) {
    case kUnplugged:
        m_menuTitles->SetIndex(lbl_80269D14.m_unk58);
        m_unplugged->Show();
        break;
    case kMainMenu:
        m_menuTitles->SetIndex(lbl_80269D14.m_unk58);
        m_mainMenu->Show();
        break;
    case kSoundSettings:
        m_menuTitles->SetIndex(2);
        m_soundSettings->Show();
        break;
    case kConfirmRestart:
        m_menuTitles->SetIndex(3);
        m_confirmation->SetRestart();
        m_confirmation->Show();
        break;
    case kConfirmQuit:
        m_menuTitles->SetIndex(4);
        m_confirmation->SetQuit();
        m_confirmation->Show();
        break;
    }
}

// 0x8002AB40
CGuiPMMainMenu::CGuiPMMainMenu(CGuiPauseMenu* parent) : CGuiPMSubMenu(parent) {
    m_layer = 0;
    m_cameraArrows = 0;
    m_camera = 0;
    m_vibrationArrows = 0;
    m_vibration = 0;
    m_help = 0;
    m_menu = 0;
    Scrooby::PageS* page = (Scrooby::PageS*)parent->m_project->GetPage("PauzMenu");
    m_layer = page->GetLayer("MainMenu");
    m_help = page->GetText("mtxtMainMenuHelp");
    m_cameraArrows = page->GetGroup("grpCameraArrows");
    m_vibrationArrows = page->GetGroup("grpVibrationArrows");
    m_menu = new CGuiMenuStatic(this);
    Scrooby::Text* item = page->GetText("txtContinue");
    m_menu->AddItem(item);
    m_menu->AddItem(page->GetText("txtSoundSettings"));
    m_camera = page->GetText("mtxtCamera");
    m_menu->AddItem(m_camera);
    m_vibration = page->GetText("mtxtVibration");
    m_menu->AddItem(m_vibration);
    m_menu->AddItem(page->GetText("txtRestart"));
    m_menu->AddItem(page->GetText("txtQuit"));
    CGuiPMColour white(0xFFFFFFFF);
    m_menu->SetColour(white);
    CGuiPMColour yellow(0xFFF6DA00);
    m_menu->SetSelectedColour(yellow);
    CGuiPMColour black(0xFF000000);
    ((Scrooby::TextC*)m_help)->SetColour(black);
}

// 0x8002AE28
CGuiPMMainMenu::~CGuiPMMainMenu() {
    delete m_menu;
}

// 0x8002AEC0
void CGuiPMMainMenu::Reset() {
    m_menu->SetSelection(0);
    UpdateHelp();
    UpdateCamera();
    m_cameraArrows->SetVisible(false);
    UpdateVibration();
    m_vibrationArrows->SetVisible(false);
}

// 0x8002AF4C
void CGuiPMMainMenu::Show() {
    UpdateHelp();
    m_layer->SetVisible(true);
}

// 0x8002AF94
void CGuiPMMainMenu::Hide() {
    m_layer->SetVisible(false);
}

static inline PMCamera* GetPlayerCamera(int player) {
    return lbl_8026AA48[player].m_camera;
}

static inline unsigned int GetActivePlayer() {
    return lbl_80269D14.m_unk58;
}

inline void CGuiPMMainMenu::NextCamera() {
    PMCamera* camera = GetPlayerCamera(lbl_80269D14.m_unk58);
    fn_800A2674(camera);
    fn_800A0458(camera, 0.0f);
    UpdateCamera();
    fn_8006F3C8(0x24);
}

inline void CGuiPMMainMenu::PreviousCamera() {
    PMCamera* camera = GetPlayerCamera(lbl_80269D14.m_unk58);
    fn_800A24C4(camera);
    fn_800A0458(camera, 0.0f);
    UpdateCamera();
    fn_8006F3C8(0x24);
}

inline void CGuiPMMainMenu::ToggleVibration() {
    int player = GetActivePlayer();
    lbl_8026A11C.fn_80006464(player, !lbl_8026A11C.fn_800064B8(player));
    UpdateVibration();
    fn_8006F3C8(0x24);
}

// 0x8002AFCC
// NONMATCHING: register allocation only (selection and camera swap r29/r30); the
// fn_80006464 relocation is Fib here (its second parameter is a bool) vs Fii in symbols.txt
void CGuiPMMainMenu::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_menu) {
        m_menu->HandleMessage(message, param1, param2);
    }
    switch (message) {
    case 0xB:
        Select();
        break;
    case 2:
    case 4:
        UpdateHelp();
        break;
    case 5: {
        int selection = GetSelection(m_menu);
        if (selection == 2) {
            NextCamera();
        }
        if (selection == 3) {
            ToggleVibration();
        }
        break;
    }
    case 3: {
        int selection = GetSelection(m_menu);
        if (selection == 2) {
            PreviousCamera();
        }
        if (selection == 3) {
            ToggleVibration();
        }
        break;
    }
    }
}

// 0x8002B1BC
void CGuiPMMainMenu::UpdateHelp() {
    int selection = GetSelection(m_menu);
    m_cameraArrows->SetVisible(false);
    m_vibrationArrows->SetVisible(false);
    CGuiPauseMenu* parent = (CGuiPauseMenu*)m_parent;
    switch (selection) {
    case 0:
    case 1:
    case 4:
    case 5:
        parent->m_accept->SetVisible(false);
        parent->m_back->SetVisible(false);
        parent->m_acceptBack->SetVisible(false);
        parent->m_accept->SetVisible(true);
        break;
    case 2:
        m_cameraArrows->SetVisible(true);
        parent->m_accept->SetVisible(false);
        parent->m_back->SetVisible(false);
        parent->m_acceptBack->SetVisible(false);
        break;
    case 3:
        m_vibrationArrows->SetVisible(true);
        parent->m_accept->SetVisible(false);
        parent->m_back->SetVisible(false);
        parent->m_acceptBack->SetVisible(false);
        break;
    }
    SetTextIndex(m_help, selection);
    fn_8006F3C8(0x24);
}

// 0x8002B410
void CGuiPMMainMenu::Select() {
    CGuiPauseMenu* parent = (CGuiPauseMenu*)m_parent;
    switch (m_menu->m_selection) {
    case 0:
        fn_8006F3C8(0x25);
        lbl_80269D14.PopState(true);
        break;
    case 1:
        fn_8006F3C8(0x25);
        parent->SetSubMenu(CGuiPauseMenu::kSoundSettings, 0);
        break;
    case 4:
        fn_8006F3C8(0x25);
        parent->SetSubMenu(CGuiPauseMenu::kConfirmRestart, 0);
        break;
    case 5:
        fn_8006F3C8(0x25);
        parent->SetSubMenu(CGuiPauseMenu::kConfirmQuit, 0);
        break;
    }
}

// 0x8002B4DC
void CGuiPMMainMenu::UpdateCamera() {
    // Case numbers from the jump table at 0x80207FE8 (the code alone does not fix them).
    switch (lbl_8026AA48[lbl_80269D14.m_unk58].m_camera->m_mode) {
    case 1:
        SetTextIndex(m_camera, 0);
        break;
    case 0:
        SetTextIndex(m_camera, 1);
        break;
    case 2:
        SetTextIndex(m_camera, 2);
        break;
    case 3:
        SetTextIndex(m_camera, 3);
        break;
    case 4:
        SetTextIndex(m_camera, 4);
        break;
    case 5:
        SetTextIndex(m_camera, 5);
        break;
    case 6:
        SetTextIndex(m_camera, 6);
        break;
    default:
        SetTextIndex(m_camera, 7);
        break;
    }
}

// 0x8002B618
void CGuiPMMainMenu::UpdateVibration() {
    if (!lbl_8026A11C.fn_800064B8(lbl_80269D14.m_unk58)) {
        SetTextIndex(m_vibration, 0);
    } else {
        SetTextIndex(m_vibration, 1);
    }
}

// 0x8002B698
CGuiPMSoundSettings::CGuiPMSoundSettings(CGuiPauseMenu* parent) : CGuiPMSubMenu(parent) {
    m_levelLights = 0;
    m_rightArrow = 0;
    m_leftArrow = 0;
    m_songTitle = 0;
    m_help = 0;
    PlayList::GetInstance(&m_playList, 0);
    Scrooby::PageS* page = (Scrooby::PageS*)parent->m_project->GetPage("PauzMenu");
    m_layer = page->GetLayer("SoundSettings");
    m_levelLights = page->GetGroup("grpLevelLights");
    const char* lights[9] = {"Gre1", "Gre2", "Gre3", "Yel1", "Yel2", "Yel3", "Red1", "Red2", "Red3"};
    for (int i = 0; i < 9; i++) {
        m_lights[i] = 0;
        m_lights[i] = page->GetSprite(lights[i]);
    }
    m_rightArrow = page->GetSprite("msptRightArrow");
    m_leftArrow = page->GetSprite("msptLeftArrow");
    m_songTitle = page->GetText("txtSongTitle");
    m_help = page->GetText("mtxtSoundSettingsHelp");
    m_menu = new CGuiMenuStatic(this);
    Scrooby::Text* item = page->GetText("txtMusicVolume");
    m_menu->AddItem(item);
    m_menu->AddItem(page->GetText("txtEffectVolume"));
    m_menu->AddItem(page->GetText("txtDialogueVolume"));
    Scrooby::Text* selectSong = page->GetText("txtSelectSong");
    if (GetSettingsUnk4() == 3) {
        selectSong->SetVisible(false);
    } else {
        m_menu->AddItem(selectSong);
    }
    CGuiPMColour white(0xFFFFFFFF);
    m_menu->SetColour(white);
    CGuiPMColour yellow(0xFFF6DA00);
    m_menu->SetSelectedColour(yellow);
    CGuiPMColour black(0xFF000000);
    ((Scrooby::TextC*)m_help)->SetColour(black);
}

// 0x8002BA14
CGuiPMSoundSettings::~CGuiPMSoundSettings() {
    m_playList->Release();
    delete m_menu;
}

// 0x8002BAC0
void CGuiPMSoundSettings::Reset() {
    m_layer->SetVisible(false);
    m_menu->SetSelection(0);
    UpdateHelp();
    m_playList->Pause();
}

// 0x8002BB20
void CGuiPMSoundSettings::Show() {
    UpdateSongTitle();
    UpdateHelp();
    CGuiPauseMenu* parent = (CGuiPauseMenu*)m_parent;
    parent->m_accept->SetVisible(false);
    parent->m_back->SetVisible(false);
    parent->m_acceptBack->SetVisible(false);
    parent->m_back->SetVisible(true);
    m_layer->SetVisible(true);
}

// 0x8002BBFC
void CGuiPMSoundSettings::Hide() {
    m_layer->SetVisible(false);
}

// 0x8002BC34
void CGuiPMSoundSettings::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_menu) {
        m_menu->HandleMessage(message, param1, param2);
    }
    // Case numbers from the jump table at 0x802080B0 (the code alone does not fix them):
    // message 5 (left) lowers the selected setting, 3 (right) raises it.
    switch (message) {
    case 0:
        m_songTimer += param1;
        break;
    case 8:
        m_playList->Stop();
        fn_8006F3C8(0x26);
        ((CGuiPauseMenu*)m_parent)->SetSubMenu(CGuiPauseMenu::kMainMenu, 0);
        break;
    case 2:
    case 4:
        UpdateHelp();
        break;
    case 5:
        DecreaseSelected();
        break;
    case 3:
        IncreaseSelected();
        break;
    }
}

// 0x8002BD0C
void CGuiPMSoundSettings::UpdateHelp() {
    int selection = GetSelection(m_menu);
    m_levelLights->SetVisible(false);
    m_songTitle->SetVisible(false);
    switch (selection) {
    case 0:
        m_playList->Play();
        ShowLevel(lbl_80269DA4.GetVolume1());
        m_levelLights->SetVisible(true);
        break;
    case 1:
        m_playList->Stop();
        ShowLevel(lbl_80269DA4.GetVolume0());
        m_levelLights->SetVisible(true);
        break;
    case 2:
        m_playList->Stop();
        ShowLevel(lbl_80269DA4.GetVolume2());
        m_levelLights->SetVisible(true);
        break;
    case 3:
        m_songTimer = 0;
        UpdateSongTitle();
        m_playList->Play();
        m_songTitle->SetVisible(true);
        m_leftArrow->SetIndex(1);
        m_rightArrow->SetIndex(1);
        break;
    default:
        m_playList->Stop();
        break;
    }
    SetTextIndex(m_help, selection);
    fn_8006F3C8(0x24);
}

// 0x8002BF0C
void CGuiPMSoundSettings::DecreaseSelected() {
    switch (m_menu->m_selection) {
    case 0: {
        int volume = lbl_80269DA4.GetVolume1();
        if (volume > 0) {
            lbl_80269DA4.SetVolume1(--volume);
            ShowLevel(volume);
            fn_8006F3C8(0x27);
        }
        break;
    }
    case 1: {
        int volume = lbl_80269DA4.GetVolume0();
        if (volume > 0) {
            lbl_80269DA4.SetVolume0(--volume);
            ShowLevel(volume);
            fn_8006F3C8(0x28);
        }
        break;
    }
    case 2: {
        int volume = lbl_80269DA4.GetVolume2();
        if (volume > 0) {
            lbl_80269DA4.SetVolume2(--volume);
            int saved = lbl_80269DA4.GetVolume0();
            lbl_80269DA4.SetVolume0(volume);
            ShowLevel(volume);
            fn_8006F3C8(0x29);
            lbl_80269DA4.SetVolume0(saved);
        }
        break;
    }
    case 3:
        if (m_songTimer > 750) {
            m_songTimer = 0;
            fn_8006F3C8(0x2A);
            m_playList->Stop();
            m_playList->Prev();
            m_playList->Play();
            UpdateSongTitle();
        }
        break;
    }
}

// 0x8002C09C
void CGuiPMSoundSettings::IncreaseSelected() {
    switch (m_menu->m_selection) {
    case 0: {
        int volume = lbl_80269DA4.GetVolume1();
        if (volume < 9) {
            lbl_80269DA4.SetVolume1(volume + 1);
            ShowLevel(volume + 1);
            fn_8006F3C8(0x27);
        }
        break;
    }
    case 1: {
        int volume = lbl_80269DA4.GetVolume0();
        if (volume < 9) {
            lbl_80269DA4.SetVolume0(volume + 1);
            ShowLevel(volume + 1);
            fn_8006F3C8(0x28);
        }
        break;
    }
    case 2: {
        int volume = lbl_80269DA4.GetVolume2();
        if (volume < 9) {
            lbl_80269DA4.SetVolume2(volume + 1);
            int saved = lbl_80269DA4.GetVolume0();
            lbl_80269DA4.SetVolume0(volume + 1);
            ShowLevel(volume + 1);
            fn_8006F3C8(0x29);
            lbl_80269DA4.SetVolume0(saved);
        }
        break;
    }
    case 3:
        if (m_songTimer > 750) {
            m_songTimer = 0;
            fn_8006F3C8(0x2A);
            m_playList->Stop();
            m_playList->Next();
            m_playList->Play();
            UpdateSongTitle();
        }
        break;
    }
}

// 0x8002C22C
void CGuiPMSoundSettings::ShowLevel(int level) {
    for (int i = 0; i < 9; i++) {
        bool visible = false;
        if (i < level) {
            visible = true;
        }
        m_lights[i]->SetVisible(visible);
    }
    if (level > 0) {
        m_leftArrow->SetIndex(1);
    } else {
        m_leftArrow->SetIndex(0);
    }
    if (level < 9) {
        m_rightArrow->SetIndex(1);
    } else {
        m_rightArrow->SetIndex(0);
    }
}

// 0x8002C330
void CGuiPMSoundSettings::UpdateSongTitle() {
    char title[64];
    sprintf(title, "%s", m_playList->GetTrackName());
    m_songTitle->SetString(0, title);
}

// 0x8002C390
CGuiPMConfirmation::CGuiPMConfirmation(CGuiPauseMenu* parent) : CGuiPMSubMenu(parent) {
    m_layer = 0;
    m_line1 = 0;
    m_line2 = 0;
    m_bulb = 0;
    CGuiPauseMenu* pauseMenu = GetPauseMenu();
    Scrooby::PageS* page = (Scrooby::PageS*)pauseMenu->m_project->GetPage("PauzMenu");
    m_layer = page->GetLayer("Confirmation");
    m_menu = new CGuiMenuStatic(this);
    m_menu->m_vertical = false;
    Scrooby::Text* item = page->GetText("txtConfirmNo");
    m_menu->AddItem(item);
    m_menu->AddItem(page->GetText("txtConfirmYes"));
    CGuiPMColour white(0xFFFFFFFF);
    m_menu->SetColour(white);
    CGuiPMColour yellow(0xFFF6DA00);
    m_menu->SetSelectedColour(yellow);
    m_line1 = page->GetText("mtxtConfirmLine1");
    m_line2 = page->GetText("mtxtConfirmLine2");
    m_bulb = page->GetSprite("sptErrorLightBulb");
    m_sequencer = new CGuiSequencer((CGuiWindow*)this);
    CGuiSequencerStep* step = new CGuiSequencerStep(m_bulb, 600, m_sequencer);
    step->SetVisible(false);
    m_sequencer->AddStep(step);
    step = new CGuiSequencerStep(m_bulb, 300, m_sequencer);
    step->SetVisible(true);
    m_sequencer->AddStep(step);
    CGuiSequencer* seq = m_sequencer;
    seq->m_unk24 = -1;
    seq->m_unk20 = -1;
}

// 0x8002C664
CGuiPMConfirmation::~CGuiPMConfirmation() {
    delete m_menu;
    delete (CGuiEntity*)m_sequencer; // CGuiSequencer is a CGuiEntity (RTTI)
}

// 0x8002C71C
void CGuiPMConfirmation::Reset() {
    m_layer->SetVisible(false);
}

// 0x8002C754
void CGuiPMConfirmation::Show() {
    m_bulb->SetIndex(0);
    if (m_quit == true) {
        SetTextIndex(m_line1, 0);
        SetTextIndex(m_line2, 0);
    } else {
        SetTextIndex(m_line1, 1);
        SetTextIndex(m_line2, 1);
    }
    m_menu->SetSelection(0);
    CGuiPauseMenu* parent = (CGuiPauseMenu*)m_parent;
    parent->m_accept->SetVisible(false);
    parent->m_back->SetVisible(false);
    parent->m_acceptBack->SetVisible(false);
    parent->m_acceptBack->SetVisible(true);
    m_layer->SetVisible(true);
}

// 0x8002C8B8
void CGuiPMConfirmation::Hide() {
    m_layer->SetVisible(false);
}

// 0x8002C8F0
void CGuiPMConfirmation::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_menu) {
        m_menu->HandleMessage(message, param1, param2);
    }
    if (m_sequencer) {
        ((CGuiPMEntity*)m_sequencer)->HandleMessage(message, param1, param2);
    }
    switch (message) {
    case 8:
        fn_8006F3C8(0x26);
        ((CGuiPauseMenu*)m_parent)->SetSubMenu(CGuiPauseMenu::kMainMenu, 0);
        break;
    case 0xB:
        switch (GetSelection(m_menu)) {
        case 0:
            fn_8006F3C8(0x26);
            ((CGuiPauseMenu*)m_parent)->SetSubMenu(CGuiPauseMenu::kMainMenu, 0);
            break;
        case 1:
            fn_8006F3C8(0x25);
            if (m_quit == true) {
                lbl_8026A1E4.m_nextScreen = 2;
                ((CGuiWindow*)m_parent)->HandleMessage(0x1A, 0, 0);
            } else {
                ((CGuiWindow*)m_parent)->HandleMessage(0x28, 0, 0);
            }
            break;
        }
        break;
    case 3:
    case 5:
        fn_8006F3C8(0x24);
        break;
    }
}

// 0x8002CA7C
void CGuiPMConfirmation::SetRestart() {
    m_quit = false;
}

// 0x8002CA88
void CGuiPMConfirmation::SetQuit() {
    m_quit = true;
}

// 0x8002CA94
CGuiPMControllerUnplugged::CGuiPMControllerUnplugged(CGuiPauseMenu* parent) : CGuiPMSubMenu(parent) {
    m_layer = 0;
    m_layer = parent->m_project->GetPage("PauzMenu")->GetLayer("ControllerUnplugged");
}

// 0x8002CB30
CGuiPMControllerUnplugged::~CGuiPMControllerUnplugged() {
}

// 0x8002CBA4
void CGuiPMControllerUnplugged::Reset() {
}

// 0x8002CBA8
void CGuiPMControllerUnplugged::Show() {
    m_layer->SetVisible(true);
}

// 0x8002CBE0
void CGuiPMControllerUnplugged::Hide() {
    m_layer->SetVisible(false);
}

// Header-level statics seen in many game TUs (each TU has its own copy); their constructors
// are this TU's __sinit.
// 0x8002CC18
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

// @rename 0x8002CC6C @36@HandleEvent__13CGuiPauseMenuFiPvUi
// @rename 0x8002CC74 @36@__dt__13CGuiPauseMenuFv
// @rename 0x8002CC7C HandleMessage__25CGuiPMControllerUnpluggedFiUiUi
// @rename 0x8002CC80 __dt__13CGuiPMSubMenuFv
// @rename 0x8002CCE4 vf14__25CGuiPMControllerUnpluggedFv
// @rename 0x8002CCE8 vf14__18CGuiPMConfirmationFv
// @rename 0x8002CCEC vf14__19CGuiPMSoundSettingsFv
// @rename 0x8002CCF0 vf14__14CGuiPMMainMenuFv
