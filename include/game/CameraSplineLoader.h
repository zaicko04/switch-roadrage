#ifndef GAME_CAMERASPLINELOADER_H
#define GAME_CAMERASPLINELOADER_H

#include "game/CameraSpline.h"

// TODO(header): pure3d tChunkHandler (vtable 0x8020C8B8: { dtor, Load, CheckChunkID })
class tChunkFile;
class tEntityStore;
#ifndef PURE3D_TCHUNKHANDLER_GRID_TODO
#define PURE3D_TCHUNKHANDLER_GRID_TODO
class tChunkHandler : public tEntity {
public:
    tChunkHandler() {}
    virtual ~tChunkHandler() {}
    virtual int Load(tChunkFile* file, tEntityStore* store) = 0;
    virtual bool CheckChunkID(unsigned int id) = 0;
};
#endif
// end TODO(header)

// Loads CameraSpline chunks (0x1007; each control point is a 0x1003 sub-chunk) into the
// "CameraSplines" inventory section. vtable 0x80210CEC, size 0x10
class CameraSplineLoader : public tChunkHandler {
public:
    CameraSplineLoader();
    virtual ~CameraSplineLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
};

#endif
