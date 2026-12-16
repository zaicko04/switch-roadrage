#ifndef GAME_FMVCONTROLLERWATCHER_H
#define GAME_FMVCONTROLLERWATCHER_H

#include "game/CMappable.h"

// Controller watcher active while a movie plays: any press skips the movie.
class FMVControllerWatcher : public CMappable {
public:
    FMVControllerWatcher();
    virtual ~FMVControllerWatcher();
    virtual int OnButton(int controllerId, int buttonId, float value);
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C() { return 0x4002; }
};

#endif
