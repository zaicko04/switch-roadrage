#ifndef PDDI_GC_GCDISPLAY_H
#define PDDI_GC_GCDISPLAY_H

// gcDisplay: the GameCube pddiDisplay (vtable 0x80259C2C, size 0x2C). Owns the GX FIFO and the
// single 640x528 external frame buffer (PAL). TU game/gcDisplay.cpp (.text 0x801967E0-0x80196D9C).
#include "pddi/pddiDisplay.h"
#include "sdk/gx.h"

class gcDisplay : public pddiDisplay {
public:
    gcDisplay();
    virtual ~gcDisplay();                                                 // 0x14
    virtual int InitDisplay(int xres, int yres, int bpp, int displayMode, int bufferMask,
                            int unk6, int unk7);                          // 0x18
    virtual int InitDisplay(int xres, int yres, int bpp);                 // 0x1C
    virtual int GetHeight();                                              // 0x20 (528)
    virtual int GetWidth();                                               // 0x24 (640)
    virtual int GetDepth();                                               // 0x28 (32)
    virtual int GetDisplayMode();                                         // 0x2C
    virtual int GetNumColourBuffer();                                     // 0x30 (2)
    virtual int vf34();                                                   // 0x34 (-1)
    virtual int vf38();                                                   // 0x38 (-1)
    virtual void SwapBuffers(bool wait);                                  // 0x3C
    virtual int Screenshot(pddiSurface* surface, pddiRect* rect);         // 0x40 (unsupported)
    virtual int vf44();                                                   // 0x44
    virtual pddiSurface* NewSurface(int width, int height);               // 0x48

    // 0x80196D68 (FMVPlayer): blank the video output; the next SwapBuffers re-configures VI.
    void fn_80196D68();

    int m_displayMode;          // 0xC
    int m_unk10;                // 0x10
    GXFifoObj* m_fifo;          // 0x14
    void* m_fifoBuffer;         // 0x18
    unsigned int m_fifoSize;    // 0x1C
    void* m_frameBuffer;        // 0x20
    unsigned int m_frameBufferSize; // 0x24
    bool m_reconfigure;         // 0x28 (set by fn_80196D68)
};

#endif
