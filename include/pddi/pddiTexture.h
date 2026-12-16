#ifndef PDDI_PDDITEXTURE_H
#define PDDI_PDDITEXTURE_H

// pddiTexture (tTexture +0x10), vtable 0x8025A358 (size 0x60). It has no out-of-line members:
// the vtable, the implicit destructor (0x80199F48) and the two inline virtuals (0x8019AEF4,
// 0x8019AEFC) are emitted weak in the gcTexture TU; every other slot is pure.
// pure3d/tImageConverter.h still carries its own copy (with pddiLockInfo / pddiSurface /
// pddiDisplay); a TU cannot include both until that copy is switched.
#include "pddi/pddiTypes.h"

class pddiTexture : public pddiObject {
public:
    virtual bool Create(int width, int height, int bpp, int alphaDepth, int nMip, int type,
                        int usage) = 0;                    // 0x18
    virtual int vf1C() { return 0; }                       // 0x1C
    virtual int GetPixelFormat() = 0;                      // 0x20
    virtual int GetWidth() = 0;                            // 0x24
    virtual int GetHeight() = 0;                           // 0x28
    virtual int GetDepth() = 0;                            // 0x2C (bits per pixel)
    virtual int GetAlphaDepth() = 0;                       // 0x30
    virtual int GetNumMipMaps() = 0;                       // 0x34
    virtual int GetPaletteSize() = 0;                      // 0x38
    virtual void SetPalette(int count, unsigned int* palette) = 0; // 0x3C
    virtual unsigned int* GetPalette() = 0;                // 0x40
    virtual pddiLockInfo* Lock(int mip, void* rect) = 0;   // 0x44
    virtual void Unlock(int mip) = 0;                      // 0x48
    virtual void vf4C() {}                                 // 0x4C
    virtual void vf50() = 0;                               // 0x50
    virtual void vf54() = 0;                               // 0x54
    virtual void SetPriority(int priority) = 0;            // 0x58
    virtual int vf5C() = 0;                                // 0x5C
};

#endif
