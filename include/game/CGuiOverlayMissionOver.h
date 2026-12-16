#ifndef GAME_CGUIOVERLAYMISSIONOVER_H
#define GAME_CGUIOVERLAYMISSIONOVER_H

// (shared TODO(header) stand-ins for the overlays)
#include "game/CGuiOverlayCtfDestination.h"
#include "game/CGuiMenuStatic.h"
#include "game/GameLoopInfo.h"

extern "C" GameLoop lbl_80269D14;

// TODO(header): Mission (vtable 0x802147CC). Mission derives from two bases (the second at
// +0x10); its own virtuals follow the second base's part of the vtable, so seen from a Mission*
// IsComplete is at +0x1C and IsFailed at +0x20. Both are inline: their weak copies are emitted
// in the CGuiOverlayMissionOver TU (0x800273A8, 0x80027404).
#ifndef GAME_MISSION_TODO_OVL
#define GAME_MISSION_TODO_OVL
class Mission {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
#ifndef PORT // CodeWarrior's embedded secondary vtable groups (not in GCC's layout)
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
#endif
    virtual bool IsComplete() {
        if (!IsFailed() && m_completed >= m_total) {
            return true;
        }
        return false;
    }
    virtual bool IsFailed() { return m_failed; }

    unsigned char m_pad4[0x1C];
    unsigned int m_completed; // 0x20
    unsigned int m_total;     // 0x24
    unsigned char m_pad28[8];
    bool m_failed;            // 0x30
};
struct MissionManagerView {
    unsigned char m_pad0[0xC];
    Mission* m_mission; // 0xC
};
extern "C" MissionManagerView lbl_8026A538;
#endif
// end TODO(header)

// TODO(header): misc globals used by the mission-over menu
extern "C" void fn_800C7584(void* self, int unk);  // on lbl_8027ACC0
extern "C" void fn_8006E4F8(void* self, int unk);  // on lbl_8026A0A0
extern "C" unsigned char lbl_8027ACC0[];
extern "C" unsigned char lbl_8026A0A0[];
extern "C" int lbl_802A13E0;
extern "C" bool lbl_802A8F1C;
// end TODO(header)

// Mission result overlay (page "MissOver"): shows "completed"/"failed"/"finished" and the
// matching menu (play next / quit, retry / quit / skip).
// size 0x64
class CGuiOverlayMissionOver : public CGuiWindow, public EventListener {
public:
    CGuiOverlayMissionOver(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayMissionOver();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    void OnSelect();

    Scrooby::Screen* m_screen;          // 0x2C
    Scrooby::Layer* m_resultLayer;      // 0x30
    Scrooby::Group* m_resultGroup;      // 0x34
    Scrooby::Text* m_result;            // 0x38
    Scrooby::Text* m_resultShadow;      // 0x3C
    Scrooby::Layer* m_background;       // 0x40
    Scrooby::Layer* m_unplugged;        // 0x44
    Scrooby::Layer* m_completedLayer;   // 0x48
    Scrooby::Layer* m_failedLayer;      // 0x4C
    Scrooby::Layer* m_finishedLayer;    // 0x50
    CGuiMenuStatic* m_completedMenu;    // 0x54
    CGuiMenuStatic* m_failedMenu;       // 0x58
    int m_mode;                         // 0x5C (1 controller unplugged, 2 completed, 3 failed, 4 finished)
    int m_savedMode;                    // 0x60
};

#endif
