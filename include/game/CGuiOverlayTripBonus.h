#ifndef GAME_CGUIOVERLAYTRIPBONUS_H
#define GAME_CGUIOVERLAYTRIPBONUS_H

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

// Trip bonus overlay (page "OvBonus"): shows the rated trip bonus, then adds it to the score
// when the hold step finishes.
// size 0x2C
class CGuiOverlayTripBonus : public CGuiOverlay, public IGuiSequencerCallback {
public:
    CGuiOverlayTripBonus(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayTripBonus();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual void OnStepUpdate(float t, int unk, int duration) {}
    virtual void OnStepDone();
};

#endif
