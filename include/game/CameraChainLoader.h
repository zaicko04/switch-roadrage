#ifndef GAME_CAMERACHAINLOADER_H
#define GAME_CAMERACHAINLOADER_H

// The CameraChainLoader TU (src/game/CameraChainLoader.cpp): .text 0x800C0370-0x800C0868
// (__sinit 0x800C07F8, then the weak tSafeEntityCaster<CameraSpline>::Cast).
#include "game/CameraChain.h"

#include "pure3d/tChunkHandler.h"

// Loads camera chain chunks (0x1011) into the "CameraChains" inventory section: the event and
// car/world masks, a car-relative flag and the links (0x1010 sub-chunks naming a CameraLocator
// or a CameraSpline). vtable 0x802173D4, size 0x10
class CameraChainLoader : public tChunkHandler {
public:
    CameraChainLoader();
    virtual ~CameraChainLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
};

#endif
