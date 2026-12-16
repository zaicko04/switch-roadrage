#ifndef PURE3D_TFILEHANDLER_H
#define PURE3D_TFILEHANDLER_H

// pure3d tFileHandler: the load manager's per-file-type handler interface (tP3DFileHandler,
// tImageHandler, tTypeFaceHandler, tSEQFileHandler, ...). vtable 0x8020D3D0
// { dtor, CheckExtension, Load }; the weak dtor 0x8005BA28 is first emitted by game/cRenderEngine.
// Real slots in the image handler TU: tImageHandler::CheckExtension 0x8014EB80, Load 0x8014EC14.
#include "pure3d/tRefCounted.h"

class tFile;
class tEntityStore;

class tFileHandler : public tRefCounted {
public:
    virtual ~tFileHandler() {}
    virtual bool CheckExtension(const char* filename) = 0; // 0x0C
    virtual int Load(tFile* file, tEntityStore* store) = 0; // 0x10 (a tLoadStatus)
};

#endif
