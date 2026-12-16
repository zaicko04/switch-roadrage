#ifndef PURE3D_TPNGHANDLER_H
#define PURE3D_TPNGHANDLER_H

// pure3d tPNGHandler: the image handler for ".png" files, decoded with libpng 1.0.3 (palette 4/8
// bpp -> 8-bit rows, RGB/RGBA -> 32-bit rows). TU .text 0x8015491C-0x80155774 (libpng callbacks,
// CheckFormat, LoadImage, vf28, the three row loaders, dtor, weak inlines), .data
// 0x8024F8B8-0x8024F980 (RTTI names/records, vtable 0x8024F92C), .sdata 0x802A5B10-0x802A5B40
// ("1.0.3", RTTI, "png"). Its ctor is inline (tImageFactory / cRenderEngine construct it).
#include "pure3d/tImageHandler.h"

// vtable 0x8024F92C
class tPNGHandler : public tImageHandler {
public:
    tPNGHandler() {}
    virtual ~tPNGHandler();                                 // 0x801556D8
    virtual int vf14() { return 1; }                        // weak 0x80155764
    virtual int vf18() { return 0; }                        // weak 0x8015576C
    virtual const char* GetExtension() { return "png"; }    // weak 0x8015575C
    virtual bool CheckFormat(int format);                   // 0x80154A28
    virtual void LoadImage(tFile* file, Builder* builder);  // 0x80154A38
    virtual int vf28();                                     // 0x80154C78
};

#endif
