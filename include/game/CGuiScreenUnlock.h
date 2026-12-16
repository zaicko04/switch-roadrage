#ifndef GAME_CGUISCREENUNLOCK_H
#define GAME_CGUISCREENUNLOCK_H

#include "game/CGuiScreenChooseCharacter.h"

// Front-end screen 0xD: the character grid used to pick a driver to unlock (sign frame 2), or,
// after a mission run that advanced the story (lbl_802A8F1C), to show clip 0x15 (sign frame 4).
// Choosing plays the driver's clip; when the clip ends (event 0x40) the screen moves on to
// screen 0x10. When only one character is left it is chosen automatically.
// TU .text 0x800478B0-0x80047EC4, vtable 0x8020A8C8 (EventListener-in part at +0x44). size 0x1A44
class CGuiScreenUnlock : public CGuiScreenChooseCharacter, public EventListener {
public:
    CGuiScreenUnlock(Scrooby::Screen* screen, CGuiEntity* parent); // 0x800478B0
    virtual ~CGuiScreenUnlock();                                    // 0x80047908
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80047980
    virtual void Reset(); // 0x80047BA0
    virtual void Show();  // 0x80047E08
    virtual void Hide();  // 0x80047E28
    virtual void OnSelect(int character); // 0x80047A4C
    virtual void HandleEvent(int id, void* data, unsigned int userData); // 0x80047B58

    // 0x1A38 EventListener
    bool m_playing;      // 0x1A40 a clip was started
    bool m_clipDone;     // 0x1A41 the clip has finished (event 0x40)
    bool m_autoSelect;   // 0x1A42 only one character was left: chosen without input
};

// Set by the mission-over overlay before switching to this screen (defined in this TU).
extern "C" bool lbl_802A8F1C;

#endif
