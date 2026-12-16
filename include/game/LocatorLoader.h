#ifndef GAME_LOCATORLOADER_H
#define GAME_LOCATORLOADER_H

#include "game/Locator.h"

#include "pure3d/tChunkHandler.h"

// Loads one locator (chunk 0x1003): its name, a "type=..., key=value ..." data string, its id
// and position. The locator is allocated from the per-type pool, filled from the data string
// (trigger volumes, dropoffs, facing, camera target...) and stored in the "Locators" inventory
// section. vtable 0x8021556C, size 0x10
class LocatorLoader : public tChunkHandler {
public:
    LocatorLoader();
    virtual ~LocatorLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
};

#endif
