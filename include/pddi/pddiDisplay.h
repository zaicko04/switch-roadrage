#ifndef PDDI_PDDIDISPLAY_H
#define PDDI_PDDIDISPLAY_H

// pddiDisplay (tContext +0xF0, vtable 0x80259C78) and pddiSurface (vtable 0x80259BC4), plus the
// pddiLockInfo a locked surface / texture hands out. Their implicit (weak) destructors are
// emitted in the gcDisplay TU (0x80196848) and the gcSurface TU (0x80196EE0). The GameCube
// implementations are gcDisplay / gcSurface (pddi/gc/).
// pure3d/tImageConverter.h still carries its own copy of these three; switch it over in a cleanup.
#include "pddi/pddiTypes.h"

struct pddiRect {
    pddiRect() {}
    pddiRect(int l, int t, int r, int b) : left(l), top(t), right(r), bottom(b) {}
    int left;   // 0x0
    int top;    // 0x4
    int right;  // 0x8
    int bottom; // 0xC
};

// A locked texture / surface buffer and its pixel format (size 0x58).
struct pddiLockInfo {
    pddiLockInfo() {
        width = 0;
        height = 0;
        depth = 0;
        m_unkC = 0;
        format = 0;
        native = false;
        pitch = 0;
        m_unk4C = 0;
        bits = 0;
        rPos = gPos = bPos = aPos = 0;
        rShift = gShift = bShift = aShift = 0;
        rMask = gMask = bMask = aMask = 0;
    }

    // pddiColour (A8R8G8B8) -> this buffer's pixel format.
    unsigned int MakePixel(unsigned int c) {
        return (((c & 0x00FF0000) >> rShift) << rPos) | (((c & 0x0000FF00) >> gShift) << gPos) |
               (((c & 0x000000FF) >> bShift) << bPos) | (((c & 0xFF000000) >> aShift) << aPos);
    }

    int width;           // 0x0
    int height;          // 0x4
    int depth;           // 0x8 (bits per pixel)
    int m_unkC;          // 0xC
    int format;          // 0x10
    bool native;         // 0x14 (32-bit buffer already in pddiColour order)
    unsigned int rPos;   // 0x18
    unsigned int gPos;   // 0x1C
    unsigned int bPos;   // 0x20
    unsigned int aPos;   // 0x24
    unsigned int rShift; // 0x28
    unsigned int gShift; // 0x2C
    unsigned int bShift; // 0x30
    unsigned int aShift; // 0x34
    unsigned int rMask;  // 0x38
    unsigned int gMask;  // 0x3C
    unsigned int bMask;  // 0x40
    unsigned int aMask;  // 0x44
    int pitch;           // 0x48 (bytes)
    int m_unk4C;         // 0x4C
    void* bits;          // 0x50
    void* palette;       // 0x54
};

// A lockable off-screen buffer (pddiDisplay::NewSurface).
class pddiSurface : public pddiObject {
public:
    virtual int GetPixelFormat() PDDI_PURE;         // 0x18
    virtual int GetWidth() PDDI_PURE;               // 0x1C
    virtual int GetHeight() PDDI_PURE;              // 0x20
    virtual int GetDepth() PDDI_PURE;               // 0x24
    virtual pddiLockInfo* Lock(int mode) PDDI_PURE; // 0x28
    virtual void Unlock() PDDI_PURE;                // 0x2C
};

class pddiDisplay : public pddiObject {
public:
    // Full init; the GameCube display only accepts displayMode 0.
    virtual int InitDisplay(int xres, int yres, int bpp, int displayMode, int bufferMask,
                            int unk6, int unk7);                          // 0x18
    // InitDisplay(xres, yres, bpp, 0, 2, 1, 0)
    virtual int InitDisplay(int xres, int yres, int bpp);                 // 0x1C
    virtual int GetHeight();                                              // 0x20
    virtual int GetWidth();                                               // 0x24
    virtual int GetDepth();                                               // 0x28
    virtual int GetDisplayMode();                                         // 0x2C
    virtual int GetNumColourBuffer();                                     // 0x30
    virtual int vf34();                                                   // 0x34
    virtual int vf38();                                                   // 0x38
    virtual void SwapBuffers(bool wait);                                  // 0x3C
    virtual int Screenshot(pddiSurface* surface, pddiRect* rect);         // 0x40
    virtual int vf44();                                                   // 0x44
    virtual pddiSurface* NewSurface(int width, int height);               // 0x48
};

#endif
