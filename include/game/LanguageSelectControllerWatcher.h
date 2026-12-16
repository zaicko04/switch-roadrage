#ifndef GAME_LANGUAGESELECTCONTROLLERWATCHER_H
#define GAME_LANGUAGESELECTCONTROLLERWATCHER_H

#include "game/CMappable.h"

// Controller watcher of the language-selection screen: d-pad / left stick cycle the flags, A
// confirms (drives the global LanguageSelect, lbl_8027AD74).
// size 0x68
class LanguageSelectControllerWatcher : public CMappable {
public:
    LanguageSelectControllerWatcher();
    virtual ~LanguageSelectControllerWatcher();
    virtual int OnButton(int controllerId, int buttonId, float value);
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C() { return 0x10000; }

    float m_stickX[12]; // 0x38 last left-stick X per controller
};

#endif
