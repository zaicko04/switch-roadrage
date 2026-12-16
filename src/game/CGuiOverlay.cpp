// The CGuiOverlay TU: .text 0x80022CCC-0x80022DA0, vtable 0x80206CFC.
#include "game/CGuiOverlay.h"

// 0x80022CCC
CGuiOverlay::CGuiOverlay(Scrooby::Screen* screen, CGuiEntity* parent, int id) : CGuiWindow(id, parent) {
    m_screen = screen;
}

// 0x80022D1C
CGuiOverlay::~CGuiOverlay() {
}

// 0x80022D80
void CGuiOverlay::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiWindow::HandleMessage(message, param1, param2);
}
