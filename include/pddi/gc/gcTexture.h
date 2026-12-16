#ifndef PDDI_GC_GCTEXTURE_H
#define PDDI_GC_GCTEXTURE_H

// gcTexture: the GameCube pddiTexture (vtable 0x8025A2F8, size 0x7C). TU game/gcTexture.cpp
// (.text 0x80199864-0x8019AF58, plus the weak pddiLockInfo ctor 0x8019AF58-0x8019AFB4).
// Pixel data lives in GX tile order: Unlock re-tiles the linear buffer Lock handed out.
#include "pddi/pddiTexture.h"
#include "pddi/pddiDisplay.h"
#include "sdk/gx.h"

class gcContext;

class gcTexture : public pddiTexture {
public:
    gcTexture(gcContext* context); // 0x80199ED8
    virtual ~gcTexture();          // 0x14 (0x80199FAC)

    virtual bool Create(int width, int height, int bpp, int alphaDepth, int nMip, int type,
                        int usage);                        // 0x18 (0x80199C8C)
    virtual int GetPixelFormat();                          // 0x20
    virtual int GetWidth();                                // 0x24
    virtual int GetHeight();                               // 0x28
    virtual int GetDepth();                                // 0x2C
    virtual int GetAlphaDepth();                           // 0x30
    virtual int GetNumMipMaps();                           // 0x34
    virtual int GetPaletteSize();                          // 0x38
    virtual void SetPalette(int count, unsigned int* palette); // 0x3C
    virtual unsigned int* GetPalette();                    // 0x40
    virtual pddiLockInfo* Lock(int mip, void* rect);       // 0x44
    virtual void Unlock(int mip);                          // 0x48
    virtual void vf50();                                   // 0x50
    virtual void vf54();                                   // 0x54
    virtual void SetPriority(int priority);                // 0x58
    virtual int vf5C();                                    // 0x5C

    void InitTexObj();               // 0x8019A3B0
    void SetWrapMode(int mode);      // 0x8019A548
    void Select(int texMap);         // 0x8019A56C (loads the TLUT and the texture object)
#ifdef PORT
    void Decode(); // port/src/pddi/gcTexture.cpp: GPU texture creation and upload
    unsigned PortEvict(); // drops the GPU copy (decoded again at the next Select); bytes freed
#endif
    int GetGXFormat();               // 0x8019A5C8
    void SetConvert(bool convert);   // 0x8019A5D0

    // Linear -> GX tile order, in place, per bits-per-pixel.
    void Swizzle32(unsigned char* bits, int width, int height);   // 0x8019A70C (RGBA8)
    void Swizzle16(unsigned char* bits, int width, int height);   // 0x8019A8FC (no-op)
    void Swizzle8(unsigned char* bits, int width, int height);    // 0x8019A900
    void Swizzle4(unsigned char* bits, int width, int height);    // 0x8019AABC
    void SwizzleCMPR(unsigned char* bits, int width, int height); // 0x8019AD1C

    gcContext* m_context;  // 0xC
    GXTexObj m_texObj;     // 0x10
    GXTlutObj m_tlut;      // 0x30
    int m_width;           // 0x3C
    int m_height;          // 0x40
    int m_bpp;             // 0x44
    int m_alphaDepth;      // 0x48
    int m_type;            // 0x4C
    int m_format;          // 0x50 (pddi pixel format)
    int m_gxFormat;        // 0x54
    int m_wrap;            // 0x58 (GX wrap mode; clamp for non-power-of-2 sizes)
    int m_nMip;            // 0x5C
    bool m_convert;        // 0x60 (Unlock re-tiles; Lock hands out a bottom-up buffer)
    unsigned char* m_bits[6]; // 0x64 (mip levels)
};

#endif
