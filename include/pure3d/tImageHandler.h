#ifndef PURE3D_TIMAGEHANDLER_H
#define PURE3D_TIMAGEHANDLER_H

// pure3d image file handlers: tFileHandler, tImageHandler and its row-by-row Builder interface,
// the two builders (ImageBuilder -> tImage, TextureBuilder -> tTexture) and tImageFactory, which
// owns one handler per file format.
// TU .text 0x8014DF40-0x8014F88C (provisional units game/ImageBuilder.cpp, game/TextureBuilder.cpp,
// game/ImageBuilder_2.cpp, head of game/TextureBuilder_2.cpp), .data 0x8024EC10-0x8024EEE8
// (texture error strings, RTTI lists, vtables tImageHandler 0x8024ED4C, TextureBuilder 0x8024EDBC,
// ImageBuilder 0x8024EE0C, tImageHandler::Builder 0x8024EE40).
#include "pure3d/tImageConverter.h"
#include "pure3d/tFile.h"
#include "pure3d/tFileHandler.h"

class tEntityStore;

// vtable 0x8024ED4C, size 0x18
class tImageHandler : public tFileHandler {
public:
    // Receives a decoded image row by row. vtable 0x8024EE40, size 0x4.
    class Builder {
    public:
        virtual void BeginImage(int width, int height, int bpp, int flip,
                                unsigned int* palette) = 0;        // 0x08
        virtual void AddRow32(void* row) = 0;                      // 0x0C 32-bit pixels
        virtual void AddRow8(void* row) = 0;                       // 0x10 palette indices
        virtual void SetData(void* data, int size) {}             // 0x14 (weak 0x80146D04)
        virtual void* GetData() { return 0; }                      // 0x18 (weak 0x8014F86C) image data buffer
        virtual void* GetPalette() { return 0; }                   // 0x1C (weak 0x8014F874) palette buffer
        virtual void vf20(int unk, void* data, int size) {}        // 0x20 (weak 0x8014F87C) (tIPUHandler: 0, data, size)
        virtual void SetSize(int size) {}                          // 0x24 (weak 0x8014F880)
        virtual int GetSize() { return -1; }                       // 0x28 (weak 0x8014F884)
        virtual void SetType(int type) {}                          // 0x2C (weak 0x80146D08)
        virtual void EndImage() = 0;                               // 0x30
    };

    tImageHandler(); // 0x8014F7B8
    virtual ~tImageHandler() {}                                         // weak 0x8005AEA8
    virtual bool CheckExtension(const char* filename);                  // 0x0C 0x8014EB80
    virtual int Load(tFile* file, tEntityStore* store);                 // 0x10 0x8014EC14
    virtual int vf14() = 0;                                             // 0x14
    virtual int vf18() = 0;                                             // 0x18
    virtual const char* GetExtension() = 0;                             // 0x1C
    virtual bool CheckFormat(int format) = 0;                           // 0x20
    virtual void LoadImage(tFile* file, Builder* builder) = 0;          // 0x24
    virtual int vf28();                                                 // 0x28 0x8014F680
    virtual void SetLoadType(int type) { m_loadType = type; }           // 0x2C (weak 0x8000E484)
    virtual int GetLoadType() { return m_loadType; }                    // 0x30 (weak 0x8000E48C)
    virtual void SetFullPath(bool fullPath) { m_fullPath = fullPath; }  // 0x34 (weak 0x8000E47C)
    virtual bool GetFullPath() { return m_fullPath; }                   // 0x38 (weak 0x80141AEC)

    int m_loadType;  // 0x8: 0 tImage, 1 tTexture, 2 sprite
    bool m_fullPath; // 0xC: name the entity after the full path (else the file name w/o extension)
    int m_width;     // 0x10: display width
    int m_height;    // 0x14: display height
};

// Builds a tImage8 / tImage32. vtable 0x8024EE0C, size 0x1C
class ImageBuilder : public tImageHandler::Builder {
public:
    ImageBuilder() : m_image(0), m_palette(0), m_cursor(0), m_row(0), m_pitch(0), m_depth(0) {}
    virtual void BeginImage(int width, int height, int bpp, int flip, unsigned int* palette);
    virtual void AddRow32(void* row);
    virtual void AddRow8(void* row);
    virtual void EndImage();

    tImage* GetImage() { return m_image; }

    tImage* m_image;         // 0x4
    unsigned int* m_palette; // 0x8
    char* m_cursor;          // 0xC
    int m_row;               // 0x10
    int m_pitch;             // 0x14
    int m_depth;             // 0x18: wanted depth (> 8 forces a tImage32)
};

// Builds (or refills) a tTexture through a pddi lock. vtable 0x8024EDBC, size 0x38
class TextureBuilder : public tImageHandler::Builder {
public:
    TextureBuilder(); // 0x8014E2DC
    virtual void BeginImage(int width, int height, int bpp, int flip, unsigned int* palette);
    virtual void AddRow32(void* row);
    virtual void AddRow8(void* row);
    virtual void SetData(void* data, int size);
    virtual void* GetData();
    virtual void* GetPalette();
    virtual void vf20(int unk, void* data, int size);
    virtual void SetSize(int size) { m_size = size; } // weak 0x8014F864
    virtual int GetSize() { return m_size; }          // weak 0x8014F85C
    virtual void SetType(int type) { m_type = type; } // weak 0x8014F854
    virtual void EndImage();

    tTexture* GetTexture() { return m_texture; }
    void SetDepth(int depth) { m_depth = depth; }
    void SetAlphaDepth(int alphaDepth) { m_alphaDepth = alphaDepth; }
    void SetMips(int mips) { m_mips = mips; }

    tTexture* m_texture;     // 0x4
    unsigned int* m_palette; // 0x8
    pddiLockInfo* m_lock;    // 0xC
    int m_pitch;             // 0x10
    char* m_cursor;          // 0x14
    int m_row;               // 0x18
    int m_mip;               // 0x1C
    int m_alphaDepth;        // 0x20
    int m_mips;              // 0x24
    int m_type;              // 0x28
    int m_usage;             // 0x2C
    int m_depth;             // 0x30
    int m_size;              // 0x34
};

// Owns the image handlers (PNG, BMP, Targa, raw, DXTN) and a tImageConverter.
// Not polymorphic; size 0xA4. (tImageLoader holds one; pure3d/tImage.h calls it
// tImageLoaderBuilder.)
class tImageFactory {
public:
    tImageFactory();  // 0x8014EEB0
    ~tImageFactory(); // 0x8014F020

    void fn_8014F0C8(int alphaDepth, int mips, int type, int usage);
    tImage* fn_8014F0DC(const char* filename, const char* name);
    tImage* fn_8014F204(tFile* file, const char* name, int format);
    tTexture* fn_8014F318(const char* filename, const char* name);
    tTexture* fn_8014F450(tFile* file, const char* name, int size, int format);
    void fn_8014F564(const char* filename, tTexture* texture, int mip);
    void fn_8014F5FC(tFile* file, tTexture* texture, int format, int mip);
    tImageHandler* FindHandler(const char* filename); // 0x8014F688
    tImageHandler* FindHandler(int format);           // 0x8014F710
    void AddHandler(tImageHandler* handler);          // 0x8014F798

    int m_count;                     // 0x0
    tImageHandler* m_handlers[32];   // 0x4
    tImageConverter* m_converter;    // 0x84
    bool m_unk88;                    // 0x88
    bool m_addToInventory;           // 0x89
    bool m_unk8A;                    // 0x8A
    int m_bpp;                       // 0x8C
    int m_unk90;                     // 0x90
    int m_alphaDepth;                // 0x94
    int m_mips;                      // 0x98
    int m_type;                      // 0x9C
    int m_usage;                     // 0xA0
};

#endif
