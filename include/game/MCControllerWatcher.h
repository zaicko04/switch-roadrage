#ifndef GAME_MCCONTROLLERWATCHER_H
#define GAME_MCCONTROLLERWATCHER_H

#include "game/CMappable.h"

// Controller watcher used by the boot-time memory card check (BootCheck): A / B answer its
// prompt. vtable __vt__19MCControllerWatcher 0x80217DBC.
class MCControllerWatcher : public CMappable {
public:
    MCControllerWatcher();
    virtual ~MCControllerWatcher();
    virtual int OnButton(int controllerId, int buttonId, float value);
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C() { return 0x8000; }
};

#endif
