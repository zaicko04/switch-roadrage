#ifndef PURE3D_TCAMERALOADER_H
#define PURE3D_TCAMERALOADER_H

// pure3d tCameraLoader: chunk 0x2200, builds a tVectorCamera. vtable 0x8024DF70, size 0x18.
// Same TU as tCamera (ctor 0x801423D0, LoadObject 0x8014242C, dtor 0x801426FC).
#include "pure3d/tChunkHandler.h"

class tCameraLoader : public tSimpleChunkHandler {
public:
    tCameraLoader();
    virtual ~tCameraLoader();
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);
};

#endif
