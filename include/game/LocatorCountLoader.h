#ifndef GAME_LOCATORCOUNTLOADER_H
#define GAME_LOCATORCOUNTLOADER_H

#include "game/LocatorLoader.h"

// Loads the locator counts chunk (0x1023): for each locator type its name and the number of
// locators of that type, which sizes the per-type locator pools (fn_800A724C).
// vtable 0x80215624, size 0x10
class LocatorCountLoader : public tChunkHandler {
public:
    LocatorCountLoader();
    virtual ~LocatorCountLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
};

#endif
