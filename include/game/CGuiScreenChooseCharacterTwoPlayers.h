#ifndef GAME_CGUISCREENCHOOSECHARACTERTWOPLAYERS_H
#define GAME_CGUISCREENCHOOSECHARACTERTWOPLAYERS_H

#include "game/CGuiScreenChooseCharacter.h"

// The head-to-head driver selection screen (id 6, vtable 0x80208D40): player 1 picks, then
// player 2 picks from the remaining drivers.
// TU .text 0x80036684-0x80036F04. size 0x1A3C
class CGuiScreenChooseCharacterTwoPlayers : public CGuiScreenChooseCharacter {
public:
    CGuiScreenChooseCharacterTwoPlayers(Scrooby::Screen* screen, CGuiEntity* parent); // 0x80036684
    virtual ~CGuiScreenChooseCharacterTwoPlayers();                                    // 0x800366CC
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80036730
    virtual void OnSelect(int character); // 0x800368D0
    virtual void Reset();                 // 0x80036DDC
    virtual void Show();                  // 0x80036E74
    virtual void Hide();                  // 0x80036E94

    int m_firstChoice; // 0x1A38 player 1's driver (26 = not chosen yet)
};

#endif
