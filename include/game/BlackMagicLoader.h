#ifndef GAME_BLACKMAGICLOADER_H
#define GAME_BLACKMAGICLOADER_H

// The BlackMagicLoader TU (src/game/BlackMagicLoader.cpp): .text 0x800C5960-0x800C5AE0
// (ctor, dtor, Load, CheckChunkID, __sinit 0x800C5AA4), .data from 0x80217BA0.

#include "game/CameraChainLoader.h"

// Chunk handler for chunk 0x1025. Loading it does nothing with the chunk: at most every 500 ms
// it calls GameLoop::fn_80014514(0), otherwise it runs the GCNManager update (disc / reset /
// controller checks). vtable 0x80217C0C, size 0x10
class BlackMagicLoader : public tChunkHandler {
public:
    BlackMagicLoader();
    virtual ~BlackMagicLoader() {}
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
};

#endif
