#ifndef GAME_CGAMECONTROLLERWATCHER_H
#define GAME_CGAMECONTROLLERWATCHER_H

#include "game/CMappable.h"

class CGameControllerWatcher : public CMappable {
public:
    CGameControllerWatcher();
    virtual int OnButton(int controllerId, int buttonId, float value);
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C() { return -1; }
    // no user-declared dtor: the original's is compiler-generated (0x80006DB4)
};

#endif
