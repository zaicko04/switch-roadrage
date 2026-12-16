#ifndef PDDI_GC_GCSURFACE_H
#define PDDI_GC_GCSURFACE_H

// gcSurface: the GameCube pddiSurface (vtable 0x80259B94, size 0x74), a 32-bit system-memory
// buffer whose lock info is kept permanently filled in. TU game/gcSurface.cpp
// (.text 0x80196D9C-0x80196FF0).
#include "pddi/pddiDisplay.h"

class gcDisplay;

class gcSurface : public pddiSurface {
public:
    gcSurface(int width, int height, gcDisplay* display);
    virtual ~gcSurface();                 // 0x14
    virtual int GetPixelFormat();         // 0x18 (6)
    virtual int GetWidth();               // 0x1C
    virtual int GetHeight();              // 0x20
    virtual int GetDepth();               // 0x24 (32)
    virtual pddiLockInfo* Lock(int mode); // 0x28
    virtual void Unlock();                // 0x2C

    gcDisplay* m_display;       // 0xC
    int m_width;                // 0x10
    int m_height;               // 0x14
    unsigned int* m_pixels;     // 0x18
    pddiLockInfo m_lockInfo;    // 0x1C
};

#endif
