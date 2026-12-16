#ifndef GAME_CPROFILER_H
#define GAME_CPROFILER_H

#include "game/GameLoopInfo.h"

// The (stubbed-out) profiler display: every method is empty in the release build.
// vtable 0x8020C38C. size 0x4
class cProfiler : public IRenderable {
public:
    cProfiler();
    virtual ~cProfiler();
    void Update();
    virtual void Display();
};

#endif
