// Two TUs share this unit file.
// UNIT-NOTE: CGuiManager TU: .text 0x8001F5A8-0x8001F9A8 (.data 0x802067B0-0x80206850, .sdata
// 0x802A0910-0x802A0920); it has no __sinit. 0x8001F7A0 (sr::CArray<CGuiWindow*> dtor) and
// 0x8001F800 (CArray::Insert) are its weak template instantiations.
// UNIT-NOTE: CGuiManagerFrontEnd TU: .text 0x8001F9A8-0x80020650 (.data 0x80206850-0x80206A58,
// .sdata 0x802A0920-0x802A09E0). CGuiManagerFrontEnd_2.cpp (0x800205D4) is its __sinit and
// CGuiManagerFrontEnd_3.cpp (0x80020638-0x80020650) holds its MI thunks, emitted after the
// __sinit; both #include this file.
#include "game/CGuiManagerFrontEnd.h"
#include "game/CGameSettings.h"

// ---------------------------------------------------------------------------------------------
// CGuiManager.cpp
// ---------------------------------------------------------------------------------------------

// 0x8001F5A8
CGuiManager::CGuiManager(Scrooby::Project* project, CGuiManagerUnk24* unk, CGuiEntity* parent)
    : CGuiEntity(parent), m_project(project), m_unk24(unk) {}

// 0x8001F63C
CGuiManager::~CGuiManager() {
    m_windows.DeleteAll();
}

// 0x8001F720
CGuiWindow* CGuiManager::FindWindow(int id) {
    for (int i = 0; i < m_windows.m_count; i++) {
        if (m_windows.m_data[i]->m_id == id) {
            return m_windows.m_data[i];
        }
    }
    return 0;
}

// 0x8001F76C
void CGuiManager::AddWindow(CGuiWindow* window) {
    m_windows.Add(window);
}

// @rename 0x8001F7A0 __dt__Q22sr21CArray<P10CGuiWindow>Fv
// @rename 0x8001F800 Insert__Q22sr21CArray<P10CGuiWindow>FRCP10CGuiWindowi

// ---------------------------------------------------------------------------------------------
// CGuiManagerFrontEnd.cpp
// ---------------------------------------------------------------------------------------------

#include "game/CGuiScreenSplash.h"
#include "game/CGuiScreenMainMenu.h"
#include "game/CGuiScreenGameLength.h"
#include "game/CGuiScreenChooseCharacterSinglePlayer.h"
#include "game/CGuiScreenChooseCharacterTwoPlayers.h"
#include "game/CGuiScreenChooseLocation.h"
#include "game/CGuiScreenMissions.h"
#include "game/CGuiScreenRatings.h"
#include "game/CGuiScreenHighScores.h"
#include "game/CGuiScreenProgress.h"
#include "game/CGuiScreenBurnsNIS.h"
#include "game/CGuiScreenUnlock.h"
#include "game/CGuiScreenUnlockNeighborhood.h"
#include "game/CGuiScreenSave.h"
#include "game/CGuiScreenLoad.h"
#include "game/CGuiScreenOptions.h"
#include "game/CGuiScreenCredits.h"

// TODO(header): globals used here
extern "C" EventManager lbl_80269D84;
extern "C" void fn_8006E300(void* self);
extern "C" unsigned char lbl_8026A0A0[];
struct UnkFrontEndInfo {
    unsigned char m_pad0[0x54];
    int m_unk54; // 0x54
};
extern "C" UnkFrontEndInfo lbl_8026A1E4;
struct UnkFrontEndState {
    unsigned char m_pad0[0x38];
    int m_unk38;  // 0x38
    int m_unk3C;  // 0x3C
    bool m_unk40; // 0x40
};
extern "C" UnkFrontEndState lbl_8026A11C;
extern "C" int lbl_802A0ED0;
extern "C" bool lbl_802A8E25;
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector, unknown 8-byte handle, 32-bit colour
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
struct UnkColour {
    UnkColour(unsigned int c) : m_c(c) {}
    unsigned int m_c;
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static UnkColour s_unkColour0(0xFFFFFFFF);
static UnkColour s_unkColour1(0xFFFFFFFF);
static UnkColour s_unkColour2(0xFFFFFFFF);
static UnkColour s_unkColour3(0xFF7F7F7F);
static UnkColour s_unkColour4(0xFF000000);
static UnkColour s_unkColour5(0xFFFFFFFF);

// (Separate TU in the original: keep the CGuiManager functions above from being inlined.)
#pragma push
#pragma dont_inline on

// @rename 0x80020518 GetScreenName__19CGuiManagerFrontEndFi
// (inline; its out-of-line copy is emitted at 0x80020518, after HandleEvent)
// NONMATCHING: code identical; reloc names only (short names stay pooled literals)
// The original pools GetScreenName's long names ahead of Populate's, without string reuse
// (both "saveload"s kept); a file-scope table reproduces that .data layout.
static char s_screenNames[8][12] = {
    "MainMenu", "GmLength", "1ChusCha", "2ChusCha", "Progress", "saveload", "saveload", "BurnsNIS",
};

inline const char* CGuiManagerFrontEnd::GetScreenName(int screen) {
    switch (screen) {
    case 1:
        return "Splash";
    case 2:
        return s_screenNames[0];
    case 3:
        return s_screenNames[1];
    case 4:
        return "ChusLoc";
    case 5:
        return s_screenNames[2];
    case 6:
        return s_screenNames[3];
    case 7:
        return "Demo";
    case 8:
        return "Mission";
    case 9:
        return "Rating";
    case 10:
        return "HiScore";
    case 11:
        return s_screenNames[4];
    case 13:
        return "Unlock";
    case 14:
        return "ChusLoc";
    case 15:
        return "Options";
    case 18:
        return "Credits";
    case 17:
        return s_screenNames[5];
    case 16:
        return s_screenNames[6];
    case 12:
        return s_screenNames[7];
    }
    return 0;
}

// 0x8001F9A8
CGuiManagerFrontEnd::CGuiManagerFrontEnd(Scrooby::Project* project, CGuiManagerUnk24* unk, CGuiEntity* parent)
    : CGuiManager(project, unk, parent), m_currentScreen(0), m_nextScreen(0), m_state(0), m_unk3C(false) {}

// 0x8001FA18
CGuiManagerFrontEnd::~CGuiManagerFrontEnd() {}

// 0x8001FA98
// NONMATCHING: code identical; reloc names only
void CGuiManagerFrontEnd::Populate() {
    CGuiWindow* window;
    Scrooby::Screen* screen;

    screen = m_project->GetScreen("Splash");
    window = new CGuiScreenSplash(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("MainMenu");
    window = new CGuiScreenMainMenu(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("GmLength");
    window = new CGuiScreenGameLength(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("1ChusCha");
    window = new CGuiScreenChooseCharacterSinglePlayer(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("2ChusCha");
    window = new CGuiScreenChooseCharacterTwoPlayers(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("ChusLoc");
    window = new CGuiScreenChooseLocation(screen, this, 4);
    AddWindow(window);
    screen = m_project->GetScreen("Mission");
    window = new CGuiScreenMissions(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("Rating");
    window = new CGuiScreenRatings(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("HiScore");
    window = new CGuiScreenHighScores(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("Progress");
    window = new CGuiScreenProgress(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("BurnsNIS");
    window = new CGuiScreenBurnsNIS(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("Unlock");
    window = new CGuiScreenUnlock(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("Demo");
    window = new CGuiScreenChooseCharacterDemo(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("ChusLoc");
    window = new CGuiScreenUnlockNeighborhood(screen, this, 0xE);
    AddWindow(window);
    screen = m_project->GetScreen("saveload");
    window = new CGuiScreenSave(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("saveload");
    window = new CGuiScreenLoad(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("Options");
    window = new CGuiScreenOptions(screen, this);
    AddWindow(window);
    screen = m_project->GetScreen("Credits");
    window = new CGuiScreenCredits(screen, this);
    AddWindow(window);
}

// 0x8001FFF8
void CGuiManagerFrontEnd::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    int msg = message;
    switch (msg) {
    case 0x14: {
        lbl_80269DA4.fn_80017EEC();
        *(int*)lbl_80269DA4.m_pad2EC = 0;
        fn_8006E300(lbl_8026A0A0);
        m_nextScreen = 1;
        m_state = 2;
        m_project->GotoScreen(GetScreenName(m_nextScreen), this);
        break;
    }
    case 0x15: {
        lbl_80269DA4.fn_80017EEC();
        *(int*)lbl_80269DA4.m_pad2EC = 0;
        fn_8006E300(lbl_8026A0A0);
        m_state = 2;
        m_nextScreen = lbl_8026A1E4.m_unk54;
        m_project->GotoScreen(GetScreenName(m_nextScreen), this);
        break;
    }
    case 0x1E:
        if ((int)param1 != m_currentScreen) {
            m_nextScreen = param1;
            m_state = 2;
            FindWindow(m_currentScreen)->HandleMessage(0x22, 0, 0);
        }
        break;
    case 0x23:
        if (m_state == 2) {
            m_currentScreen = m_nextScreen;
            m_project->GotoScreen(GetScreenName(m_nextScreen), this);
        } else if (m_state == 3) {
            m_state = 1;
            FindWindow(m_currentScreen)->HandleMessage(0x25, 0, 0);
        } else if (m_state == 4) {
            m_state = 5;
            m_parent->HandleMessage(0x1B, 0, 0);
        }
        break;
    case 0x19:
        m_state = 4;
        FindWindow(m_currentScreen)->HandleMessage(0x22, 0, 0);
        break;
    default:
        if (m_state != 0 && m_currentScreen != 0) {
            FindWindow(m_currentScreen)->HandleMessage(message, param1, param2);
        }
        break;
    }
}

// 0x800202C4
void CGuiManagerFrontEnd::OnGotoScreenComplete() {
    if (m_unk24) {
        m_unk24->vf08(0);
    }
    m_state = 1;
    m_currentScreen = m_nextScreen;
    FindWindow(m_currentScreen)->HandleMessage(0x21, 0, 0);
}

// 0x80020344
void CGuiManagerFrontEnd::RegisterEvents() {
    lbl_80269D84.AddListener(this, 0x3B, 0);
    lbl_80269D84.AddListener(this, 0x3C, 0);
    lbl_80269D84.AddListener(this, 0x3D, 0);
    lbl_80269D84.AddListener(this, 0x3E, 0);
}

// 0x800203F8
void CGuiManagerFrontEnd::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x3B:
        m_unk3C = true;
        if (m_currentScreen == 1 || (unsigned int)(m_currentScreen - 2) <= 4 || m_currentScreen == 8) {
            if (m_currentScreen == 1) {
                lbl_802A0ED0 = 1;
            } else {
                lbl_802A0ED0 = 2;
            }
            HandleMessage(0x1E, 7, 0);
        } else {
            m_unk3C = false;
            lbl_8026A11C.m_unk40 = false;
            lbl_8026A11C.m_unk38 = 0;
        }
        break;
    case 0x3C:
    case 0x3D:
    case 0x3E:
        m_unk3C = false;
        if (m_currentScreen == 7) {
            int screen = lbl_802A0ED0;
            HandleMessage(0x1E, screen, 0);
        }
        if (m_nextScreen == 7) {
            lbl_802A8E25 = true;
        }
        lbl_8026A11C.m_unk40 = false;
        lbl_8026A11C.m_unk38 = 0;
        break;
    }
}

#pragma pop

// @rename 0x800205D4 __sinit_CGuiManagerFrontEnd_cpp
// @rename 0x80020638 @8@OnGotoScreenComplete__19CGuiManagerFrontEndFv
// @rename 0x80020640 @40@HandleEvent__19CGuiManagerFrontEndFiPvUi
// @rename 0x80020648 @40@__dt__19CGuiManagerFrontEndFv

// (merged from game/CGuiManagerFrontEnd_2.cpp)
// @rename 0x800205D4 __sinit_CGuiManagerFrontEnd_cpp
// (merged from game/CGuiManagerFrontEnd_3.cpp)
// @rename 0x80020638 @8@OnGotoScreenComplete__19CGuiManagerFrontEndFv
// @rename 0x80020640 @40@HandleEvent__19CGuiManagerFrontEndFiPvUi
// @rename 0x80020648 @40@__dt__19CGuiManagerFrontEndFv
