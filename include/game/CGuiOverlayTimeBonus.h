#ifndef GAME_CGUIOVERLAYTIMEBONUS_H
#define GAME_CGUIOVERLAYTIMEBONUS_H

#include "game/CGuiOverlay.h"

// TODO(header): IGuiSequencerCallback (interface, no out-of-line members; its vtable copy that
// survived linking is 0x802072C0). Called by a sequencer step (fn_80048984): slot +0x8 every
// update while flag 0x400 is set, slot +0xC when the step finishes.
#ifndef GAME_IGUISEQUENCERCALLBACK_TODO_GUI3
#define GAME_IGUISEQUENCERCALLBACK_TODO_GUI3
class IGuiSequencerCallback {
public:
    virtual void OnStepUpdate(float t, int unk, int duration) = 0; // +0x8
    virtual void OnStepDone() = 0;                                 // +0xC
};
#endif
// end TODO(header)

// "+N seconds" overlay (page "TimePlus"): flies the time bonus text in, then adds the bonus
// to the game timer when the hold step finishes.
// size 0x2C
class CGuiOverlayTimeBonus : public CGuiOverlay, public IGuiSequencerCallback {
public:
    CGuiOverlayTimeBonus(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayTimeBonus();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual void OnStepUpdate(float t, int unk, int duration) {}
    virtual void OnStepDone();
};

#endif
