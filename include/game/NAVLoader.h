#ifndef GAME_NAVLOADER_H
#define GAME_NAVLOADER_H

#include "game/NAVGraph.h"

#include "pure3d/tChunkHandler.h"

// Loads the navigation graph (chunk 0x1006) into the "NAV" inventory section.
// vtable 0x80210BC0, size 0x10
class NAVLoader : public tChunkHandler {
public:
    NAVLoader();
    virtual ~NAVLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
};

#endif
