#ifndef PURE3D_TIMAGECONVERTER_H
#define PURE3D_TIMAGECONVERTER_H

// pure3d tImageConverter: converts between tImages, pddi textures/surfaces and pddi lock buffers.
// TU pure3d/tImageConverter.cpp (.text 0x8014CCE0-0x8014DF40, .data 0x8024EA60-0x8024EC10).
// vtable 0x8024EBD4, size 0x4 (vptr only).
#include "pure3d/tImage.h"

#include "pddi/pddiDisplay.h"
#include "pddi/pddiTexture.h"

#include "pure3d/tTexture.h"
// TODO(header): tEntity::SetNameObject (0x80146F24) called with the source entity
extern "C" void fn_80146F24(tEntity* dst, tEntity* src);
// end TODO(header)

class tImageConverter {
public:
    tImageConverter();
    virtual ~tImageConverter();
    // The second argument is unused here (tSprite passes its m_noTiling, others 0).
    virtual tTexture* ImageToTexture(tImage* image, int noTiling = 0);        // 0xC
    virtual void* fn_8014CF88();                                              // 0x10
    virtual void* fn_8014CF80();                                              // 0x14
    virtual pddiSurface* ImageToSurface(tImage* image);                       // 0x18
    virtual tImage* SurfaceToImage(pddiSurface* surface);                     // 0x1C
    virtual tImage* LockToImage(pddiLockInfo* info);                          // 0x20
    virtual tImage* Screenshot();                                             // 0x24
    virtual void UpdateTexture(tImage* image, tTexture* texture, int mip);   // 0x28
    virtual void fn_8014D144();                                               // 0x2C
    virtual void ImageToLock(tImage* image, pddiLockInfo* info);              // 0x30
    virtual void CopyLockToImage(pddiLockInfo* info, tImage* image);          // 0x34

    void Copy8(tImage* image, pddiLockInfo* info);
    static void Copy32(unsigned int* src, unsigned int* dst, pddiLockInfo* info);
    void Convert16(tImage* image, pddiLockInfo* info);
    void Convert32(tImage* image, pddiLockInfo* info);
    void Pack16(unsigned int* src, unsigned short* dst, pddiLockInfo* info);
    void Convert16Slow(tImage* image, unsigned short* dst, pddiLockInfo* info);
    void Convert32Slow(tImage* image, unsigned int* dst, pddiLockInfo* info);
};

#endif
