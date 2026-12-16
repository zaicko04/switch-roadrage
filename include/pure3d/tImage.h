#ifndef PURE3D_TIMAGE_H
#define PURE3D_TIMAGE_H

// pure3d tImage (abstract bitmap), tImage8 (palettised), tImage32 (ARGB) and tImageLoader.
// The image TU is .text 0x8014B9E4-0x8014CCE0 (provisional units pure3d/tImage.cpp, tImage8.cpp,
// tImage_2.cpp, tImage32.cpp, tImageLoader.cpp, tImage8_2.cpp), .data 0x8024E890-0x8024EA60
// (vtables tImageLoader 0x8024E960, tImage32 0x8024E9B8, tImage8 0x8024E9E4, tImage 0x8024EA30).
#include "pure3d/tChunkHandler.h"

typedef unsigned long size_t;

#include "pure3d/utility.h"

// vtable 0x8024EA30, size 0x30
class tImage : public tEntity {
public:
    // The allocator choice is stored in the object itself (m_newArray) before construction.
    static void* operator new(size_t size, int alloc = 0); // 0x8014BA54
    static void operator delete(void* p);              // 0x8014BA9C

    tImage() {
        m_data = 0;
        m_width = 0;
        m_height = 0;
        m_bpp = 0;
        m_colourKey = 0;
        m_useColourKey = false;
        m_unk24 = 8;
        m_unk2C = false;
    }
    virtual ~tImage();                                   // 0x8014B9E4
    virtual void Create(int width, int height) = 0;      // 0x0C
    virtual void Create(int width, int height, void* data) = 0; // 0x10
    virtual void Resize(int width, int height) = 0;      // 0x14
    virtual int vf18() = 0;                              // 0x18
    virtual unsigned int GetPixel(int x, int y) = 0;     // 0x1C
    virtual void SetPixel(int x, int y, unsigned int colour) = 0; // 0x20
    virtual void Fill(unsigned int colour) = 0;          // 0x24
    virtual void Blit(tImage* src, int sx, int sy, int w, int h, int dx, int dy) = 0; // 0x28

    void Free(void* p); // 0x8014BAD0
    int GetWidth() { return m_width; }
    int GetHeight() { return m_height; }
    int GetBpp() { return m_bpp; }
    void* GetData() { return m_data; }
    void* Alloc(int size) {
        if (m_newArray) {
            return new char[size];
        }
        return fn_801634D8(size);
    }

    bool m_newArray;           // 0x10: allocated with new[] (else fn_801634D8)
    int m_width;               // 0x14
    int m_height;              // 0x18
    int m_bpp;                 // 0x1C
    unsigned int m_colourKey;  // 0x20
    int m_unk24;               // 0x24
    void* m_data;              // 0x28
    bool m_unk2C;              // 0x2C
    bool m_useColourKey;       // 0x2D
#ifdef PORT
    // 0x2E-0x30 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail2E[2];
#endif
};

// vtable 0x8024E9E4, size 0x438
class tImage8 : public tImage {
public:
    tImage8();          // 0x8014BB0C
    virtual ~tImage8(); // 0x8014BBA8
    virtual void Create(int width, int height);
    virtual void Create(int width, int height, void* data);
    virtual void Resize(int width, int height);
    virtual int vf18() { return 0; }
    virtual unsigned int GetPixel(int x, int y);
    virtual void SetPixel(int x, int y, unsigned int colour);
    virtual void Fill(unsigned int colour);
    virtual void Blit(tImage* src, int sx, int sy, int w, int h, int dx, int dy);
    virtual void SetNumColours(int n) { m_numColours = n; } // 0x2C
    virtual int GetNumColours();                               // 0x30
    virtual void SetPaletteEntry(int i, unsigned int colour);  // 0x34
    virtual void SetPalette(unsigned int* colours, int n);     // 0x38
    virtual unsigned int GetPaletteEntry(int i);               // 0x3C
    virtual unsigned int* GetPalette();                        // 0x40
    virtual void SetIndex(int x, int y, int index);            // 0x44
    virtual unsigned int GetIndex(int x, int y);               // 0x48 (tSprite uses the result without a clrlwi)

    unsigned int m_palette[256]; // 0x30
    int m_numColours;            // 0x430
    int m_unk434;                // 0x434 (size 0x438: new tImage8 in the sprite TU)
};

// vtable 0x8024E9B8, size 0x30
class tImage32 : public tImage {
public:
    tImage32();          // 0x8014C048
    virtual ~tImage32(); // 0x8014C0C0
    virtual void Create(int width, int height);
    virtual void Create(int width, int height, void* data);
    virtual void Resize(int width, int height);
    virtual int vf18() { return 0; }
    virtual unsigned int GetPixel(int x, int y);
    virtual void SetPixel(int x, int y, unsigned int colour);
    virtual void Fill(unsigned int colour);
    virtual void Blit(tImage* src, int sx, int sy, int w, int h, int dx, int dy);
};

class tImageFactory; // pure3d/tImageHandler.h

// vtable 0x8024E960, size 0x20
class tImageLoader : public tSimpleChunkHandler {
public:
    tImageLoader();          // 0x8014C97C
    virtual ~tImageLoader(); // 0x8014CA04
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8014CA98

    tImage* LoadImage(tChunkFile* file, int bpp); // 0x8014CABC

    tImageFactory* m_builder;       // 0x18
    int m_bpp;                      // 0x1C
};

#endif
