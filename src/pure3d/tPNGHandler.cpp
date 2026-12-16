// UNIT-NOTE: the tPNGHandler TU: .text 0x8015491C-0x80155774, .data 0x8024F8B8-0x8024F980, .sdata
// 0x802A5B10-0x802A5B40.
#include "pure3d/tPNGHandler.h"

// TODO(header): msl
extern "C" void* memset(void* dst, int c, unsigned long n);
// end TODO(header)

#include "pure3d/tColour.h"

// fn_801634D8 / fn_80163500 (temp allocator) come from pure3d/tImage.h via tImageHandler.h.

// TODO(header): DebugStream (game/DebugStream.cpp)
class DebugStream {
public:
    DebugStream& operator<<(const char* s); // 0x8013FFB8
};
DebugStream& fn_8013FE4C(int channel);
// end TODO(header)

// TODO(header): libpng 1.0.3 (only what is used; names from the libpng API by behaviour)
struct png_struct;
struct png_color {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};
struct png_info {
    unsigned int width;       // 0x0
    unsigned int height;      // 0x4
    unsigned int valid;       // 0x8
    unsigned int rowbytes;    // 0xC
    png_color* palette;       // 0x10
    unsigned short num_palette; // 0x14
    unsigned short num_trans; // 0x16
    unsigned char bit_depth;  // 0x18
    unsigned char color_type; // 0x19
    unsigned char compression_type; // 0x1A
    unsigned char filter_type; // 0x1B
    unsigned char interlace_type; // 0x1C
    unsigned char channels;   // 0x1D
    unsigned char pixel_depth; // 0x1E
};
typedef void (*png_error_ptr)(png_struct* png, const char* msg);
typedef void (*png_rw_ptr)(png_struct* png, unsigned char* data, unsigned int length);
typedef void* (*png_malloc_ptr)(png_struct* png, unsigned int size);
typedef void (*png_free_ptr)(png_struct* png, void* p);
extern "C" void* fn_801BD998(png_struct* png); // png_get_io_ptr
extern "C" png_struct* fn_801BE228(const char* version, void* errorPtr, png_error_ptr error,
                                   png_error_ptr warning, void* memPtr, png_malloc_ptr malloc,
                                   png_free_ptr free); // png_create_read_struct_2
extern "C" png_info* fn_801BD7AC(png_struct* png);    // png_create_info_struct
extern "C" void fn_801BEEBC(png_struct** png, png_info** info, png_info** end); // png_destroy_read_struct
extern "C" void fn_801BD800(png_struct* png, png_info** info); // png_destroy_info_struct
extern "C" void fn_801BF298(png_struct* png, void* io, png_rw_ptr read); // png_set_read_fn
extern "C" void fn_801BE500(png_struct* png, png_info* info);  // png_read_info
extern "C" unsigned char fn_801BDDE4(png_struct* png, png_info* info); // png_get_bit_depth
extern "C" unsigned char fn_801BDE04(png_struct* png, png_info* info); // png_get_color_type
extern "C" unsigned char fn_801BDE24(png_struct* png, png_info* info); // png_get_interlace_type
extern "C" unsigned int fn_801BDD60(png_struct* png, png_info* info, unsigned int flag); // png_get_valid
extern "C" void fn_801BF32C(png_struct* png);
extern "C" void fn_801BF31C(png_struct* png); // png_set_strip_16
extern "C" void fn_801CB8A4(png_struct* png);
extern "C" void fn_801CB8B4(png_struct* png, unsigned int filler, int flags); // png_set_filler
extern "C" void fn_801BF33C(png_struct* png);
extern "C" void fn_801BE928(png_struct* png, png_info* info); // png_read_update_info
extern "C" unsigned int fn_801BDDA4(png_struct* png, png_info* info); // png_get_image_width
extern "C" unsigned int fn_801BDDC4(png_struct* png, png_info* info); // png_get_image_height
extern "C" unsigned int fn_801BDD84(png_struct* png, png_info* info); // png_get_rowbytes
extern "C" unsigned int fn_801BDE44(png_struct* png, png_info* info, png_color** palette,
                                    int* count); // png_get_PLTE
extern "C" unsigned int fn_801BDE88(png_struct* png, png_info* info, unsigned char** trans,
                                    int* count, void* values); // png_get_tRNS
extern "C" void fn_801BE97C(png_struct* png, unsigned char* row, unsigned char* display); // png_read_row
// end TODO(header)

static void Load4(png_struct* png, png_info* info, tImageHandler::Builder* builder);
static void Load8(png_struct* png, png_info* info, tImageHandler::Builder* builder);
static void LoadRGB(png_struct* png, png_info* info, tImageHandler::Builder* builder);

// 0x8015491C
static void ReadData(png_struct* png, unsigned char* data, unsigned int length) {
    ((tFile*)fn_801BD998(png))->GetData(data, length, 1);
}

// 0x80154970
static void Error(png_struct* png, const char* msg) {
    fn_8013FE4C(2) << msg;
}

// 0x801549A8
static void Warning(png_struct* png, const char* msg) {
    fn_8013FE4C(1) << msg;
}

// 0x801549E0
static void* Malloc(png_struct* png, unsigned int size) {
    return fn_801634D8(size);
}

// 0x80154A04
static void Free(png_struct* png, void* p) {
    fn_80163500(p);
}

// 0x80154A28
bool tPNGHandler::CheckFormat(int format) {
    return format == 1;
}

// 0x80154A38
// "1.0.3" string literal: reloc name only (@81 vs lbl_802A5B10)
void tPNGHandler::LoadImage(tFile* file, Builder* builder) {
    png_struct* png = fn_801BE228("1.0.3", 0, Error, Warning, 0, Malloc, Free);
    if (png == 0) {
        return;
    }
    png_info* info = fn_801BD7AC(png);
    if (info == 0) {
        fn_801BEEBC(&png, 0, 0);
        return;
    }
    fn_801BF298(png, file, ReadData);
    fn_801BE500(png, info);
    int bitDepth = fn_801BDDE4(png, info);
    unsigned int colourType = fn_801BDE04(png, info);
    if (colourType != 3 && colourType != 2 && colourType != 6) {
        fn_801BEEBC(&png, 0, 0);
        return;
    }
    if (fn_801BDE24(png, info)) {
        fn_801BD800(png, &info);
        fn_801BEEBC(&png, 0, 0);
        return;
    }
    if (fn_801BDD60(png, info, 8)) {
        fn_801BF32C(png);
    }
    if (bitDepth == 16) {
        fn_801BF31C(png);
    }
    fn_801CB8A4(png);
    if (info->pixel_depth != 32) {
        fn_801CB8B4(png, 0xFF, 1);
    }
    if (colourType == 3 && bitDepth != 4 && bitDepth != 8) {
        fn_801BF33C(png);
    }
    fn_801BE928(png, info);
    if (bitDepth == 4 && colourType == 3) {
        Load4(png, info, builder);
    } else if (bitDepth == 8 && colourType == 3) {
        Load8(png, info, builder);
    } else {
        LoadRGB(png, info, builder);
    }
    fn_801BD800(png, &info);
    fn_801BEEBC(&png, 0, 0);
}

// 0x80154C78
int tPNGHandler::vf28() {
    return 0;
}

// 0x80154C80
// NONMATCHING: stack frame 0x460 vs 0x478 (locals sit 0x18 lower) and palette-pointer register r26 vs r31
static void Load4(png_struct* png, png_info* info, tImageHandler::Builder* builder) {
    int width = fn_801BDDA4(png, info);
    int height = fn_801BDDC4(png, info);
    int count = 0;
    png_color* colours;
    fn_801BDE44(png, info, &colours, &count);
    tColour palette[256];
    memset(palette, 0, sizeof(palette));
    for (int i = 0; i < count; i++) {
        palette[i].Set(colours[i].red, colours[i].green, colours[i].blue);
    }
    if (fn_801BDD60(png, info, 0x10)) {
        int transCount;
        unsigned char* trans;
        fn_801BDE88(png, info, &trans, &transCount, 0);
        for (int i = 0; i < transCount; i++) {
            palette[i].SetAlpha(trans[i]);
        }
    }
    builder->BeginImage(width, height, 4, 0, (unsigned int*)palette);
    unsigned char* packed = (unsigned char*)fn_801634D8(fn_801BDD84(png, info));
    unsigned char* row = (unsigned char*)fn_801634D8(width);
    int half = width / 2;
    for (int y = 0; y < height; y++) {
        fn_801BE97C(png, packed, 0);
        for (int x = 0; x < half; x++) {
            row[x * 2] = packed[x] >> 4;
            row[x * 2 + 1] = packed[x] & 0xF;
        }
        builder->AddRow8(row);
    }
    fn_80163500(packed);
    fn_80163500(row);
    builder->EndImage();
}

// 0x801551B4
// NONMATCHING: palette-pointer register r26 vs r31 and the last unrolled SetAlpha uses clrlwi/rlwimi order
static void Load8(png_struct* png, png_info* info, tImageHandler::Builder* builder) {
    int width = fn_801BDDA4(png, info);
    int height = fn_801BDDC4(png, info);
    int count = 0;
    png_color* colours;
    fn_801BDE44(png, info, &colours, &count);
    tColour palette[256];
    for (int i = 0; i < count; i++) {
        palette[i] = tColour(colours[i].red, colours[i].green, colours[i].blue);
    }
    if (fn_801BDD60(png, info, 0x10)) {
        int transCount;
        unsigned char* trans;
        fn_801BDE88(png, info, &trans, &transCount, 0);
        for (int i = 0; i < transCount; i++) {
            palette[i].SetAlpha(trans[i]);
        }
    }
    builder->BeginImage(width, height, 8, 0, (unsigned int*)palette);
    unsigned char* row = (unsigned char*)fn_801634D8(fn_801BDD84(png, info));
    for (int y = 0; y < height; y++) {
        fn_801BE97C(png, row, 0);
        builder->AddRow8(row);
    }
    fn_80163500(row);
    builder->EndImage();
}

// 0x8015552C
static void LoadRGB(png_struct* png, png_info* info, tImageHandler::Builder* builder) {
    int bpp = fn_801BDE04(png, info) == 6 ? 32 : 24;
    int width = fn_801BDDA4(png, info);
    int height = fn_801BDDC4(png, info);
    builder->BeginImage(width, height, bpp, 0, 0);
    unsigned char* row = (unsigned char*)fn_801634D8(fn_801BDD84(png, info));
    for (int y = 0; y < height; y++) {
        fn_801BE97C(png, row, 0);
        unsigned int* p = (unsigned int*)row;
        for (int x = 0; x < width; x++) {
            p[x] = __lwbrx(&p[x], 0);
        }
        builder->AddRow32(row);
    }
    fn_80163500(row);
    builder->EndImage();
}

// 0x801556D8
tPNGHandler::~tPNGHandler() {}

// @rename 0x8015575C GetExtension__11tPNGHandlerFv
// @rename 0x80155764 vf14__11tPNGHandlerFv
// @rename 0x8015576C vf18__11tPNGHandlerFv
