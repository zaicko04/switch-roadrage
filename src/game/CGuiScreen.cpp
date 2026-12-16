// The CGuiScreen TU: .text 0x800320B4-0x80032230, .data 0x80208588-0x80208610.
// UNIT-NOTE: the first two functions of this provisional unit (0x80031E8C, 0x80031F78) are weak
// std::list members of the CGuiSaveLoad TU; the real CGuiScreen TU starts at 0x800320B4.
#include "game/CGuiScreen.h"

// @data 0x80206834 __vt__Q22sr21CArray<P10CGuiWindow>
// CGuiWindow (TU 0x8004BFA8-0x8004C2D0): ctor stores its vtable, dtor/HandleMessage are its slots.
// @rename 0x8004BFA8 __ct__10CGuiWindowFiP10CGuiEntity
// @rename 0x8004C018 __dt__10CGuiWindowFv
// @rename 0x8004C0A0 HandleMessage__10CGuiWindowFiUiUi

// 0x800320B4
CGuiScreen::CGuiScreen(Scrooby::Screen* screen, CGuiEntity* parent, int id) : CGuiWindow(id, parent), m_screen(screen) {
}

// 0x80032120
CGuiScreen::~CGuiScreen() {
}

// 0x800321A0
void CGuiScreen::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    for (int i = 0; i < m_children.Count(); i++) {
        m_children[i]->HandleMessage(message, param1, param2);
    }
    CGuiWindow::HandleMessage(message, param1, param2);
}
