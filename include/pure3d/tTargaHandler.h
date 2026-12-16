#ifndef PURE3D_TTARGAHANDLER_H
#define PURE3D_TTARGAHANDLER_H

// pure3d tTargaHandler: the image handler for Truevision ".tga" files (uncompressed colour-mapped
// 8 bpp with a 24/32-bit palette, uncompressed true-colour 24/32 bpp, at most 4096x4096).
// TU .text 0x8015E2F0-0x8015E958 (provisional unit pure3d/tTargaHandler.cpp after its first
// function, which is the tail of the sprite TU), .data 0x80251010-0x80251138 (message, RTTI,
// vtable 0x802510E4), .sdata "tga" 0x802A5D38.
#include "pure3d/tImageHandler.h"

// The 18-byte file header, read field by field. size 0x14
struct tTargaHeader {
    unsigned char idLength;        // 0x0
    unsigned char colourMapType;   // 0x1
    unsigned char imageType;       // 0x2: 1 colour mapped, 2 true colour
    unsigned short colourMapStart; // 0x4
    unsigned short colourMapLength; // 0x6
    unsigned char colourMapDepth;  // 0x8
    unsigned short xOrigin;        // 0xA
    unsigned short yOrigin;        // 0xC
    unsigned short width;          // 0xE
    unsigned short height;         // 0x10
    unsigned char bpp;             // 0x12
    unsigned char descriptor;      // 0x13
};

// vtable 0x802510E4
class tTargaHandler : public tImageHandler {
public:
    tTargaHandler() {}
    virtual ~tTargaHandler();                               // 0x8015E8BC
    virtual int vf14() { return 1; }                        // weak 0x8015E948
    virtual int vf18() { return 1; }                        // weak 0x8015E950
    virtual const char* GetExtension() { return "tga"; }    // weak 0x8015E940
    virtual bool CheckFormat(int format);                   // 0x8015E624
    virtual void LoadImage(tFile* file, Builder* builder);  // 0x8015E634
    virtual int vf28();                                     // 0x8015E8B4
};

#endif
