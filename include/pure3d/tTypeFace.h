#ifndef PURE3D_TTYPEFACE_H
#define PURE3D_TTYPEFACE_H

// pure3d tTypeFace: FreeType-backed fonts. TU .text 0x80161C50-0x801633CC (two static helpers,
// ~tFreeTypeHandle, tTypeFaceHandler, tFreeTypeGlyphRetriever, tTypeFace, the FreeType stream and
// memory hooks, then the tTypeFaceHandler dtor 0x80163358); .data 0x802515F0-0x80251748 (vtables
// tTypeFace 0x80251658, tFreeTypeGlyphRetriever 0x802516A0, tTypeFaceHandler 0x802516F4,
// tFreeTypeHandle 0x80251738), .sdata "ttf" 0x802A5E10, .sdata2 1.0f 0x802AB928.
// pure3d/tImageHandler.h carries the (unguarded) tFileHandler that tTypeFaceHandler derives from.
#include "pure3d/tImageHandler.h"
#include "pure3d/tGlyphArray.h"
#include "pure3d/tFont.h"

class tImage;
class tEntityStore;
class tShader;
class tTextureFont;

// TODO(header): FreeType 2 (the library is linked in; only the fields used here; older 2.0-era
// layout)
struct FT_StreamRec;
typedef unsigned long (*FT_Stream_IoFunc)(FT_StreamRec* stream, unsigned long offset,
                                          unsigned char* buffer, unsigned long count);
typedef void (*FT_Stream_CloseFunc)(FT_StreamRec* stream);
struct FT_StreamRec {
    unsigned char* base;       // 0x0
    unsigned long size;        // 0x4
    unsigned long pos;         // 0x8
    void* descriptor;          // 0xC (here: the tFile** of the tFreeTypeHandle)
    const char* pathname;      // 0x10
    FT_Stream_IoFunc read;     // 0x14
    FT_Stream_CloseFunc close; // 0x18
    void* memory;              // 0x1C
    unsigned char* cursor;     // 0x20
    unsigned char* limit;      // 0x24
};
struct FT_Open_Args {
    unsigned int flags;         // 0x0
    unsigned char* memory_base; // 0x4
    long memory_size;           // 0x8
    FT_StreamRec* stream;       // 0xC
    void* driver;               // 0x10
};
struct FT_Size_Metrics {
    unsigned char m_pad0[0x18];
    long ascender;  // 0x18
    long descender; // 0x1C
};
struct FT_SizeRec {
    FT_Size_Metrics metrics; // 0x0 (only ascender/descender used)
};
struct FT_GlyphSlotRec {
    unsigned char m_pad0[0x8];
    long width;        // 0x8 metrics.width (26.6)
    long height;       // 0xC metrics.height (26.6)
    long horiBearingX; // 0x10 metrics.horiBearingX (26.6)
    long horiBearingY; // 0x14 metrics.horiBearingY (26.6)
    long horiAdvance;  // 0x18 metrics.horiAdvance (26.6)
    unsigned char m_pad1C[0x4C - 0x1C];
    int bitmap_rows;              // 0x4C bitmap.rows
    int bitmap_width;             // 0x50 bitmap.width
    int bitmap_pitch;             // 0x54 bitmap.pitch
    unsigned char* bitmap_buffer; // 0x58 bitmap.buffer
};
struct FT_FaceRec {
    unsigned char m_pad0[0x1C];
    FT_GlyphSlotRec* glyph; // 0x1C
    FT_SizeRec* size;       // 0x20
};
struct FT_MemoryRec;
typedef void* (*FT_Alloc_Func)(FT_MemoryRec* memory, long size);
typedef void (*FT_Free_Func)(FT_MemoryRec* memory, void* block);
typedef void* (*FT_Realloc_Func)(FT_MemoryRec* memory, long cur_size, long new_size, void* block);
struct FT_MemoryRec {
    void* user;              // 0x0
    FT_Alloc_Func alloc;     // 0x4
    FT_Free_Func free;       // 0x8
    FT_Realloc_Func realloc; // 0xC
};
extern "C" int fn_801A73C8(void** library); // FT_Init_FreeType
// end TODO(header)

// TODO(header): tBitmapGlyphRetriever (pure3d/tFont.cpp; pure3d/tTextureFont.cpp has the same
// block under the same guard)
#ifndef PURE3D_TBITMAPGLYPHRETRIEVER_TODO
#define PURE3D_TBITMAPGLYPHRETRIEVER_TODO
// vtable 0x8024E4E8: renders glyph i of a font into an image (the font-image packer uses it).
class tBitmapGlyphRetriever {
public:
    tBitmapGlyphRetriever();          // 0x801493FC
    virtual ~tBitmapGlyphRetriever(); // 0x80149424
    virtual bool RenderGlyph(int index, tImage* image, int x, int y) = 0; // 0x0C

    int m_minWidth;        // 0x4
    int m_maxWidth;        // 0x8
    int m_height;          // 0xC
    int* m_widths;         // 0x10
    tGlyphArray* m_glyphs; // 0x14
};
#endif
// end TODO(header)

// The FreeType library, face and stream of a tTypeFace. vtable 0x80251738, size 0x3C
class tFreeTypeHandle : public tRefCounted {
public:
    tFreeTypeHandle(tFile* file) {
        m_file = file;
        fn_801A73C8(&m_library);
        InitStream(&m_file, &m_stream);
    }
    virtual ~tFreeTypeHandle(); // 0x80161D04

    static void InitStream(tFile** file, FT_StreamRec* stream); // 0x80163188

    void* m_library;       // 0x8
    FT_FaceRec* m_face;    // 0xC
    FT_StreamRec m_stream; // 0x10
    tFile* m_file;         // 0x38
};

// Loads .ttf files (tFileHandler, see pure3d/tLoadManager.h). vtable 0x802516F4
class tTypeFaceHandler : public tFileHandler {
public:
    virtual ~tTypeFaceHandler(); // 0x80163358 (weak in the original)
    virtual bool CheckExtension(const char* filename);        // 0x80161D70
    virtual int LoadObject(tFile* file, tEntityStore* store); // 0x80161DCC
#ifdef PORT
    // On the GameCube LoadObject is tFileHandler::Load's slot (0x10); under its decompiled name
    // GCC gives it a new slot and leaves Load pure.
    virtual int Load(tFile* file, tEntityStore* store) { return LoadObject(file, store); }
#endif
};

// Renders the glyphs of a FreeType face. vtable 0x802516A0, size 0x824
class tFreeTypeGlyphRetriever : public tBitmapGlyphRetriever {
public:
    tFreeTypeGlyphRetriever(tGlyphArray* glyphs); // 0x80161E48
    virtual ~tFreeTypeGlyphRetriever();           // 0x801620A8
    virtual bool RenderGlyph(int index, tImage* image, int x, int y); // 0x801622A4

    // Rebuilds the 1-bit -> 8 colour-index expansion table (15 or 255 for set bits).
    void SetLowColour(bool low); // 0x8016214C
    void SetHandle(tFreeTypeHandle* handle) {
        if (handle) {
            handle->AddRef();
        }
        if (m_handle) {
            m_handle->Release();
        }
        m_handle = handle;
    }

    unsigned char m_bits[256][8]; // 0x18
    bool m_antialias;             // 0x818 render grey bitmaps
    bool m_lowColour;             // 0x819 16-level indices
    int m_baseLine;               // 0x81C
    tFreeTypeHandle* m_handle;    // 0x820
};

// A FreeType font face entity. vtable 0x80251658, size 0x30
class tTypeFace : public tEntity {
public:
    tTypeFace(tFile* file, int size, float scale); // 0x801624E8
    virtual ~tTypeFace();                          // 0x801626C0
    void SetSize(int size, float scale);           // 0x80162764
    void SetCharacters(const char* chars);         // 0x80162868
    void SetCharacters(const unsigned short* chars); // 0x801628FC
    void SetShader(tShader* shader);               // 0x80162990
    tTextureFont* CreateTextureFont(const char* name, int unk10, int scale, int spacing,
                                    bool antiAlias, bool lowColour); // 0x801629E8

    int m_height;              // 0x10
    int m_baseline;            // 0x14
    tColour m_colour1;         // 0x18 (palette end)
    tColour m_colour0;         // 0x1C (palette start)
    unsigned short* m_chars;   // 0x20 sorted
    int m_numChars;            // 0x24
    tShader* m_shader;         // 0x28
    tFreeTypeHandle* m_handle; // 0x2C
};

#endif
