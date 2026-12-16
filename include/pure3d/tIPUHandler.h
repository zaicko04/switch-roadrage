#ifndef PURE3D_TIPUHANDLER_H
#define PURE3D_TIPUHANDLER_H

// pure3d tIPUHandler: the image handler for GameCube ".ipu" images. TU .text 0x8015099C-0x80150CD8
// (tail of the provisional unit pure3d/tIPUHandler.cpp), .data 0x8024F10C-0x8024F1D8 (RTTI glue,
// vtable 0x8024F184), .sdata "ipu" 0x802A5990.
#include "pure3d/tImageHandler.h"


// vtable 0x8024F184
class tIPUHandler : public tImageHandler {
public:
    tIPUHandler();
    virtual ~tIPUHandler() {}
    virtual int vf14();
    virtual int vf18() { return 0; }
    virtual const char* GetExtension() { return "ipu"; }
    virtual bool CheckFormat(int format);
    virtual void LoadImage(tFile* file, Builder* builder);
    virtual int vf28();
};

#endif
