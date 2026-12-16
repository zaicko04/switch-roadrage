#ifndef PURE3D_TBMPHANDLER_H
#define PURE3D_TBMPHANDLER_H

// pure3d tBMPHandler: the image handler for Windows ".bmp" files (1/4/8/24 bpp accepted, 4/8/24
// actually decoded, no compression). TU .text 0x80140F64-0x80141AF4 (head of the provisional unit
// pure3d/tCamera.cpp), .data 0x8024DD20-0x8024DE40 (message, RTTI glue, vtable 0x8024DDEC),
// .sdata "bmp" 0x802A5600.
#include "pure3d/tImageHandler.h"


// vtable 0x8024DDEC
class tBMPHandler : public tImageHandler {
public:
    virtual ~tBMPHandler();
    virtual int vf18() { return 0; }
    virtual int vf14() { return 1; }
    virtual const char* GetExtension() { return "bmp"; }
    virtual bool CheckFormat(int format);
    virtual void LoadImage(tFile* file, Builder* builder);
    virtual int vf28();
};

#endif
