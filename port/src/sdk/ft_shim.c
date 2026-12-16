// The game's FreeType entry points (it links FreeType 2.0 statically, 0x801A3F00-), implemented
// on upstream FreeType.
//
// The game reads a few FreeType structures directly, at their 2.0 offsets (pure3d/tTypeFace.h):
// FT_FaceRec::glyph/size, the glyph slot's metrics and bitmap, the size's ascender/descender.
// Upstream's layouts differ, so the face handed to the game is a mirror with those fields, kept
// up to date after every call that changes them; the real FT_Face stays behind it.
// The game's FT_StreamRec is laid out like upstream's (32-bit), so its stream is used as is.
#include <ft2build.h>
#include FT_FREETYPE_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "port/platform.h"

// --- The game's view (FreeType 2.0 offsets) ----------------------------------------------------
typedef struct GcGlyphSlot {
    unsigned char pad0[0x8];
    long width;        // 0x08 metrics, 26.6
    long height;       // 0x0C
    long horiBearingX; // 0x10
    long horiBearingY; // 0x14
    long horiAdvance;  // 0x18
    unsigned char pad1C[0x4C - 0x1C];
    int bitmap_rows;              // 0x4C
    int bitmap_width;             // 0x50
    int bitmap_pitch;             // 0x54
    unsigned char* bitmap_buffer; // 0x58 owned by the game once filled (it frees it)
} GcGlyphSlot;

typedef struct GcSize {
    unsigned char pad0[0x18];
    long ascender;  // 0x18 26.6
    long descender; // 0x1C
} GcSize;

typedef struct GcFace {
    unsigned char pad0[0x1C];
    GcGlyphSlot* glyph; // 0x1C
    GcSize* size;       // 0x20
} GcFace;

typedef struct GcOpenArgs {
    unsigned int flags;         // 0x0
    unsigned char* memory_base; // 0x4
    long memory_size;           // 0x8
    FT_StreamRec* stream;       // 0xC
    void* driver;               // 0x10
} GcOpenArgs;

_Static_assert(offsetof(GcGlyphSlot, horiAdvance) == 0x18, "glyph metrics");
_Static_assert(offsetof(GcGlyphSlot, bitmap_buffer) == 0x58, "glyph bitmap");
_Static_assert(offsetof(GcSize, descender) == 0x1C, "size metrics");
_Static_assert(offsetof(GcFace, size) == 0x20, "face");
_Static_assert(offsetof(FT_StreamRec, read) == 0x14 && offsetof(FT_StreamRec, limit) == 0x24,
               "the game's FT_StreamRec is upstream's");

typedef struct PortFace {
    GcFace gc; // first: the game's FT_FaceRec* is a PortFace*
    GcGlyphSlot glyph;
    GcSize size;
    FT_Face face;
} PortFace;

// The game's FreeType allocation (pure3d/tTypeFace.cpp): it frees the glyph bitmaps itself.
extern int fn_801632E8(void** p, unsigned long size);

static void SyncMetrics(PortFace* f) {
    FT_GlyphSlot slot = f->face->glyph;
    f->glyph.width = slot->metrics.width;
    f->glyph.height = slot->metrics.height;
    f->glyph.horiBearingX = slot->metrics.horiBearingX;
    f->glyph.horiBearingY = slot->metrics.horiBearingY;
    f->glyph.horiAdvance = slot->metrics.horiAdvance;
}

// FT_Face finalizer (called with the face): frees the mirror.
static void FreeMirror(void* object) {
    free(((FT_Face)object)->generic.data);
}

// FT_Init_FreeType
int fn_801A73C8(FT_Library* library) {
    return FT_Init_FreeType(library);
}

// FT_Done_FreeType (also the faces opened through it; their mirrors are freed with them).
void fn_801A6938(FT_Library library) {
    FT_Done_FreeType(library);
}

// FT_Open_Face
int fn_801A5104(FT_Library library, const GcOpenArgs* gcArgs, long index, PortFace** out) {
    FT_Open_Args args;
    memset(&args, 0, sizeof(args));
    args.flags = gcArgs->flags & (FT_OPEN_MEMORY | FT_OPEN_STREAM); // same values in 2.0
    args.memory_base = gcArgs->memory_base;
    args.memory_size = gcArgs->memory_size;
    args.stream = gcArgs->stream;
    if (!(args.flags & FT_OPEN_MEMORY) && args.stream) {
        args.flags |= FT_OPEN_STREAM; // 2.0 used a given stream without the flag (as the game relies on)
    }
    PortFace* f = (PortFace*)calloc(1, sizeof(PortFace));
    int error = FT_Open_Face(library, &args, index, &f->face);
    if (error) {
        port_log("[ft] FT_Open_Face failed: error 0x%02X (stream size %lu, flags 0x%X)", error,
                 args.stream ? args.stream->size : 0, args.flags);
        free(f);
        *out = 0;
        return error;
    }
    f->gc.glyph = &f->glyph;
    f->gc.size = &f->size;
    // Freed with the face (FT_Done_Face or FT_Done_FreeType).
    f->face->generic.data = f;
    f->face->generic.finalizer = FreeMirror;
    *out = f;
    return 0;
}

// FT_Set_Pixel_Sizes
int fn_801A55D8(PortFace* f, unsigned int width, unsigned int height) {
    int error = FT_Set_Pixel_Sizes(f->face, width, height);
    f->size.ascender = f->face->size->metrics.ascender;
    // The game sizes its glyph cells as (ascender + descender) / 64 (tTypeFace::SetSize), which
    // only holds the descenders with a positive descender, as its FreeType gave; upstream's is
    // negative (cells came out ascender-high and the descenders spilled into the next row).
    f->size.descender = -f->face->size->metrics.descender;
    return error;
}

// FT_Get_Char_Index
unsigned int fn_801A5B5C(PortFace* f, unsigned long code) {
    return FT_Get_Char_Index(f->face, code);
}

// FT_Load_Char (metrics only: the font builder measures with it)
int fn_801A5870(PortFace* f, unsigned long code, int flags) {
    int error = FT_Load_Char(f->face, code, flags);
    if (!error) {
        SyncMetrics(f);
    }
    return error;
}

// The game's own addition to its FreeType: load glyph `index` and render it into a new bitmap
// from the game's allocator, 8-bit grey when `grey`, else 1-bit. The caller reads it as
//   grey: bitmap_rows rows of bitmap_pitch bytes
//   mono: (height >> 6) rows of ((width >> 6) + 7) / 8 bytes, from the metrics
// and frees bitmap_buffer itself.
int fn_801A5914(PortFace* f, unsigned int index, int flags, int grey) {
    int error = FT_Load_Glyph(f->face, index, flags);
    if (!error) {
        error = FT_Render_Glyph(f->face->glyph, grey ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO);
    }
    if (error) {
        return error;
    }
    SyncMetrics(f);
    const FT_Bitmap* bm = &f->face->glyph->bitmap;
    int rows, pitch;
    if (grey) {
        rows = (int)bm->rows;
        pitch = (int)bm->width;
    } else {
        rows = (int)(f->glyph.height >> 6);
        pitch = ((int)(f->glyph.width >> 6) + 7) / 8;
    }
    void* buffer = 0;
    fn_801632E8(&buffer, (unsigned long)(rows * pitch > 0 ? rows * pitch : 1));
    memset(buffer, 0, rows * pitch > 0 ? rows * pitch : 1);
    int copyRows = rows < (int)bm->rows ? rows : (int)bm->rows;
    int srcPitch = bm->pitch < 0 ? -bm->pitch : bm->pitch;
    int copyBytes = pitch < srcPitch ? pitch : srcPitch;
    for (int r = 0; r < copyRows; r++) {
        memcpy((unsigned char*)buffer + r * pitch, bm->buffer + r * bm->pitch, copyBytes);
    }
    if (grey) {
        // FreeType 2.0 rendered 128 grey levels (0-127), which the game scales for its palette
        // (>> 3 for 16 colours, << 1 for 256); upstream renders 0-255.
        unsigned char* p = (unsigned char*)buffer;
        for (int i = 0; i < rows * pitch; i++) {
            p[i] >>= 1;
        }
    }
    f->glyph.bitmap_rows = rows;
    f->glyph.bitmap_width = grey ? (int)bm->width : (int)(f->glyph.width >> 6);
    f->glyph.bitmap_pitch = pitch;
    f->glyph.bitmap_buffer = (unsigned char*)buffer;
    return 0;
}
