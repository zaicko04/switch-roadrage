#ifndef GAME_CGUISCREENCHOOSECHARACTERSINGLEPLAYER_H
#define GAME_CGUISCREENCHOOSECHARACTERSINGLEPLAYER_H

#include "game/CGuiScreenChooseCharacter.h"

// The one-player driver selection screen (id 5, vtable 0x80208BF4).
// TU .text 0x8003623C-0x80036684. size 0x1A38
class CGuiScreenChooseCharacterSinglePlayer : public CGuiScreenChooseCharacter {
public:
    CGuiScreenChooseCharacterSinglePlayer(Scrooby::Screen* screen, CGuiEntity* parent); // 0x8003623C
    virtual ~CGuiScreenChooseCharacterSinglePlayer();                                    // 0x8003627C
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);   // 0x800362E0
    virtual void OnSelect(int character); // 0x800363EC
    virtual void Reset();                 // 0x80036564
    virtual void Show();                  // 0x800365F4
    virtual void Hide();                  // 0x80036614
};

#endif
