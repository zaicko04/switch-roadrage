// The game's libpng entry points (it links libpng 1.0.3 statically, ~0x801BDCB0-), implemented
// on upstream libpng. Only pure3d/tPNGHandler.cpp uses them.
//
// png_struct stays opaque to the game, so it gets upstream's. png_info is read directly
// (pure3d's loader checks info->pixel_depth), so the game's png_info is a mirror with the 1.0.3
// layout, refreshed after png_read_info and png_read_update_info; the real one stays behind it.
#include <png.h>

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "port/platform.h"

static void FreeSource(png_structp png);

// --- The game's view (libpng 1.0.3 layout) -----------------------------------------------------
typedef struct GcPngInfo {
    png_uint_32 width;              // 0x00
    png_uint_32 height;             // 0x04
    png_uint_32 valid;              // 0x08
    png_uint_32 rowbytes;           // 0x0C
    png_colorp palette;             // 0x10
    png_uint_16 num_palette;        // 0x14
    png_uint_16 num_trans;          // 0x16
    png_byte bit_depth;             // 0x18
    png_byte color_type;            // 0x19
    png_byte compression_type;      // 0x1A
    png_byte filter_type;           // 0x1B
    png_byte interlace_type;        // 0x1C
    png_byte channels;              // 0x1D
    png_byte pixel_depth;           // 0x1E
} GcPngInfo;
_Static_assert(offsetof(GcPngInfo, pixel_depth) == 0x1E, "png_info");

typedef struct PortPngInfo {
    GcPngInfo gc; // first: the game's png_info* is a PortPngInfo*
    png_infop info;
} PortPngInfo;

static void Sync(png_structp png, PortPngInfo* p) {
    GcPngInfo* gc = &p->gc;
    png_infop info = p->info;
    gc->width = png_get_image_width(png, info);
    gc->height = png_get_image_height(png, info);
    gc->valid = png_get_valid(png, info, 0xFFFFFFFFu);
    gc->rowbytes = (png_uint_32)png_get_rowbytes(png, info);
    gc->bit_depth = png_get_bit_depth(png, info);
    gc->color_type = png_get_color_type(png, info);
    gc->compression_type = png_get_compression_type(png, info);
    gc->filter_type = png_get_filter_type(png, info);
    gc->interlace_type = png_get_interlace_type(png, info);
    gc->channels = png_get_channels(png, info);
    gc->pixel_depth = (png_byte)(gc->channels * gc->bit_depth);
    int count = 0;
    gc->palette = 0;
    if (png_get_PLTE(png, info, &gc->palette, &count)) {
        gc->num_palette = (png_uint_16)count;
    }
    png_bytep trans = 0;
    count = 0;
    if (png_get_tRNS(png, info, &trans, &count, 0)) {
        gc->num_trans = (png_uint_16)count;
    }
}

// The game's error handler logs and returns; libpng needs it not to return, and the loader has
// no recovery anyway.
static png_error_ptr s_gameError;
static void Error(png_structp png, png_const_charp message) {
    if (s_gameError) {
        s_gameError(png, message);
    }
    port_fatal("libpng: %s", message);
}

// png_create_read_struct_2 (the game asks for "1.0.3"; upstream checks the version it was built
// as, so its own is passed)
png_structp fn_801BE228(const char* version, void* errorPtr, png_error_ptr error,
                        png_error_ptr warning, void* memPtr, png_malloc_ptr mallocFn,
                        png_free_ptr freeFn) {
    (void)version;
    s_gameError = error;
    return png_create_read_struct_2(PNG_LIBPNG_VER_STRING, errorPtr, Error, warning, memPtr,
                                    mallocFn, freeFn);
}

// png_create_info_struct
PortPngInfo* fn_801BD7AC(png_structp png) {
    PortPngInfo* p = (PortPngInfo*)calloc(1, sizeof(PortPngInfo));
    p->info = png_create_info_struct(png);
    return p;
}

// png_destroy_info_struct
void fn_801BD800(png_structp png, PortPngInfo** info) {
    if (info && *info) {
        png_destroy_info_struct(png, &(*info)->info);
        free(*info);
        *info = 0;
    }
}

// png_destroy_read_struct
void fn_801BEEBC(png_structp* png, PortPngInfo** info, PortPngInfo** end) {
    png_infop real = info && *info ? (*info)->info : 0;
    png_infop realEnd = end && *end ? (*end)->info : 0;
    if (png && *png) {
        FreeSource(*png);
    }
    png_destroy_read_struct(png, real ? &real : 0, realEnd ? &realEnd : 0);
    if (info && *info) {
        free(*info);
        *info = 0;
    }
    if (end && *end) {
        free(*end);
        *end = 0;
    }
}

// --- Reading, and the PlayStation prompts ----------------------------------------------------------
// libpng reads through Source, which takes the whole PNG from the game's reader on the first read
// (signature, then chunks up to IEND) and serves it from memory. A PNG whose bytes hash to one
// of the game's GameCube button prompts is swapped for the port's PlayStation one
// (port/tools/psglyphs.py, generated into the build). PORT_GC_PROMPTS=1 keeps the originals.
typedef struct PortGlyph {
    uint32_t gc_hash;
    const uint8_t* png;
    size_t size;
} PortGlyph;
extern const PortGlyph port_glyphs[];
extern const int port_glyph_count;
int port_gc_prompts(void); // prompts.c

typedef struct Source {
    void* gameIo; // what the game's reader gets from png_get_io_ptr
    png_rw_ptr gameRead;
    png_bytep data; // the whole file
    size_t size, pos, cap;
    const png_byte* serve; // data, or a replacement glyph
    size_t serveSize;
} Source;

static void Take(png_structp png, Source* s, size_t n) {
    if (s->size + n > s->cap) {
        s->cap = (s->size + n) * 2;
        s->data = (png_bytep)realloc(s->data, s->cap);
    }
    s->gameRead(png, s->data + s->size, (png_size_t)n);
    s->size += n;
}

static uint32_t Fnv1a(const png_byte* p, size_t n) {
    uint32_t h = 0x811C9DC5u;
    for (size_t i = 0; i < n; i++) {
        h = (h ^ p[i]) * 0x01000193u;
    }
    return h;
}

static void Slurp(png_structp png, Source* s) {
    Take(png, s, 8);
    for (;;) {
        size_t at = s->size;
        Take(png, s, 8);
        const png_byte* c = s->data + at;
        png_uint_32 len = ((png_uint_32)c[0] << 24) | ((png_uint_32)c[1] << 16) | ((png_uint_32)c[2] << 8) | c[3];
        int iend = memcmp(c + 4, "IEND", 4) == 0;
        if (len > 0x10000000u) {
            port_fatal("libpng: bad chunk length %u", (unsigned)len);
        }
        Take(png, s, (size_t)len + 4);
        if (iend) {
            break;
        }
    }
    s->serve = s->data;
    s->serveSize = s->size;
    if (!port_gc_prompts() && s->size < 4096) { // the prompts are all ~1.5 KB
        uint32_t h = Fnv1a(s->data, s->size);
        for (int i = 0; i < port_glyph_count; i++) {
            if (port_glyphs[i].gc_hash == h) {
                s->serve = port_glyphs[i].png;
                s->serveSize = port_glyphs[i].size;
                break;
            }
        }
    }
}

static void SourceRead(png_structp png, png_bytep out, png_size_t n) {
    Source* s = (Source*)png_get_io_ptr(png);
    if (!s->data) {
        Slurp(png, s);
    }
    if (s->pos + n > s->serveSize) {
        png_error(png, "read past the end of the image");
    }
    memcpy(out, s->serve + s->pos, n);
    s->pos += n;
}

static void FreeSource(png_structp png) {
    Source* s = png ? (Source*)png_get_io_ptr(png) : 0;
    if (s) {
        free(s->data);
        free(s);
        png_set_read_fn(png, 0, 0);
    }
}

void* fn_801BD998(png_structp png) { // png_get_io_ptr
    Source* s = (Source*)png_get_io_ptr(png);
    return s ? s->gameIo : 0;
}
void fn_801BF298(png_structp png, void* io, png_rw_ptr read) { // png_set_read_fn
    FreeSource(png);
    Source* s = (Source*)calloc(1, sizeof(Source));
    s->gameIo = io;
    s->gameRead = read;
    png_set_read_fn(png, s, SourceRead);
}

// The colour type png_read_info last saw (the loader reads one image at a time).
static png_structp s_readPng;
static int s_readColourType;

void fn_801BE500(png_structp png, PortPngInfo* p) { // png_read_info
    png_read_info(png, p->info);
    s_readPng = png;
    s_readColourType = png_get_color_type(png, p->info);
    Sync(png, p);
}
void fn_801BE928(png_structp png, PortPngInfo* p) { // png_read_update_info
    png_read_update_info(png, p->info);
    Sync(png, p);
}
void fn_801BE97C(png_structp png, png_bytep row, png_bytep display) { // png_read_row
    png_read_row(png, row, display);
}

// Accessors.
png_uint_32 fn_801BDD60(png_structp png, PortPngInfo* p, png_uint_32 flag) {
    return png_get_valid(png, p->info, flag);
}
png_uint_32 fn_801BDD84(png_structp png, PortPngInfo* p) {
    return (png_uint_32)png_get_rowbytes(png, p->info);
}
png_uint_32 fn_801BDDA4(png_structp png, PortPngInfo* p) { return png_get_image_width(png, p->info); }
png_uint_32 fn_801BDDC4(png_structp png, PortPngInfo* p) { return png_get_image_height(png, p->info); }
png_byte fn_801BDDE4(png_structp png, PortPngInfo* p) { return png_get_bit_depth(png, p->info); }
png_byte fn_801BDE04(png_structp png, PortPngInfo* p) { return png_get_color_type(png, p->info); }
png_byte fn_801BDE24(png_structp png, PortPngInfo* p) { return png_get_interlace_type(png, p->info); }
png_uint_32 fn_801BDE44(png_structp png, PortPngInfo* p, png_colorp* palette, int* count) {
    return png_get_PLTE(png, p->info, palette, count);
}
png_uint_32 fn_801BDE88(png_structp png, PortPngInfo* p, png_bytep* trans, int* count,
                        png_color_16p* values) {
    return png_get_tRNS(png, p->info, trans, count, values);
}

// Transformations (named from the flag each sets in png_struct::transformations).
void fn_801BF31C(png_structp png) { png_set_strip_16(png); }    // PNG_16_TO_8 0x400
// PNG_STRIP_ALPHA 0x40000. pure3d asks for it whenever the file has a PLTE chunk. libpng 1.0.3
// only stripped alpha channels from the pixel rows, so a palette image kept its tRNS; libpng 1.6
// also drops tRNS in png_read_update_info, which would make every paletted GUI image opaque.
void fn_801BF32C(png_structp png) {
    if (png == s_readPng && s_readColourType == PNG_COLOR_TYPE_PALETTE) {
        return;
    }
    png_set_strip_alpha(png);
}
void fn_801BF33C(png_structp png) { png_set_expand(png); }      // PNG_EXPAND 0x1000
void fn_801CB8A4(png_structp png) { png_set_bgr(png); }         // PNG_BGR 0x1
void fn_801CB8B4(png_structp png, png_uint_32 filler, int flags) { // png_set_filler
    png_set_filler(png, filler, flags);
}
