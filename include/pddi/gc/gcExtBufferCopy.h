#ifndef PDDI_GC_GCEXTBUFFERCOPY_H
#define PDDI_GC_GCEXTBUFFERCOPY_H

// pddiExtBufferCopy: the pddi "copy the frame buffer into a texture" extension
// (pddiRenderContext::GetExtension), and its GameCube implementation gcExtBufferCopy.
// TU game/gcExtBufferCopy.cpp: .text 0x8019AFB4-0x8019B7D4,
// .data 0x8025A3FC-0x8025A4A0 (RTTI names, both vtables), .sdata 0x802A6F40-0x802A6F50 (RTTI).
// Slot names are guesses from the code (CPrimGroupShadow uses slots 0x20 and 0x2C).
#include "pddi/pddiTypes.h"

class gcContext;

// vtable 0x8025A470 (slots 0x18-0x2C pure)
class pddiExtBufferCopy : public pddiObject {
public:
    virtual ~pddiExtBufferCopy() {} // 0x14 (weak 0x8019B01C)

    // New render-target textures, locked and unlocked once so their memory exists.
    virtual pddiTexture* CreateTexture(int width, int height, int bpp) = 0;      // 0x18
    virtual pddiTexture* CreateAlphaTexture(int width, int height, int bpp,
                                            bool alpha) = 0;                     // 0x1C
    virtual pddiTexture* CreateDepthTexture(int width, int height, int bpp) = 0; // 0x20

    // Copy the frame buffer into `texture` (GXCopyTex); `clear` clears the EFB afterwards.
    virtual bool CopyBuffer(pddiTexture* texture, bool clear) = 0;               // 0x24
    virtual bool CopyBufferNative(pddiTexture* texture, bool clear) = 0;         // 0x28
    virtual bool CopyDepth(pddiTexture* texture, bool clear, int bits,
                           int usedBits) = 0;                                    // 0x2C
};

// vtable 0x8025A440. size 0x14
class gcExtBufferCopy : public pddiExtBufferCopy {
public:
    gcExtBufferCopy(gcContext* context, pddiDevice* device); // 0x8019AFB4
    // ~gcExtBufferCopy: implicit (weak 0x8019B080)

    virtual pddiTexture* CreateTexture(int width, int height, int bpp);              // 0x18 0x8019B0F4
    virtual pddiTexture* CreateAlphaTexture(int width, int height, int bpp, bool alpha); // 0x1C 0x8019B204
    virtual pddiTexture* CreateDepthTexture(int width, int height, int bpp);         // 0x20 0x8019B31C
    virtual bool CopyBuffer(pddiTexture* texture, bool clear);                       // 0x24 0x8019B42C
    virtual bool CopyBufferNative(pddiTexture* texture, bool clear);                 // 0x28 0x8019B58C
    virtual bool CopyDepth(pddiTexture* texture, bool clear, int bits, int usedBits); // 0x2C 0x8019B68C

    gcContext* m_context; // 0xC
    pddiDevice* m_device; // 0x10
};

#endif
