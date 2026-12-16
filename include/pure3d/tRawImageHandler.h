#ifndef PURE3D_TRAWIMAGEHANDLER_H
#define PURE3D_TRAWIMAGEHANDLER_H

// pure3d tRawImageHandler: the image handler for Pure3D memory-imaged textures (".raw", magic
// 'P3DI' read as the long 0x49443350, formats 0xB..0xE). TU .text 0x8015A268-0x8015A45C (src/pure3d/
// tRawImageHandler.cpp), .data 0x80250A00-0x80250B3C (RTTI glue,
// warning string, vtable), .sdata "raw" 0x802A5C20.
#include "pure3d/tImageHandler.h"

class tRawImageHandler : public tImageHandler {
public:
    virtual ~tRawImageHandler() {}                           // weak 0x8015A3C0
    virtual int vf18() { return 0; }                         // weak 0x8015A454
    virtual int vf14() { return 1; }                         // weak 0x8015A44C
    virtual const char* GetExtension() { return "raw"; }     // weak 0x8015A444
    virtual bool CheckFormat(int format);                    // 0x8015A268
    virtual void LoadImage(tFile* file, Builder* builder);   // 0x8015A28C
};

#endif
