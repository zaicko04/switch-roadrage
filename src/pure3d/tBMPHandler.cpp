// UNIT-NOTE: the tBMPHandler TU: .text 0x80140F64-0x80141AF4, .data 0x8024DD20-0x8024DE40,
// .sdata 0x802A5600.
#include "pure3d/tBMPHandler.h"

// TODO(header): msl
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* memset(void* dst, int c, unsigned long n);
// end TODO(header)

#include "pure3d/tColour.h"


// BITMAPFILEHEADER (after the magic) + BITMAPINFOHEADER. size 0x34
struct tBMPHeader {
    long fileSize;             // 0x0
    unsigned char reserved[4]; // 0x4
    long dataOffset;           // 0x8
    long infoSize;             // 0xC
    long width;                // 0x10
    long height;               // 0x14
    short planes;              // 0x18
    short bpp;                 // 0x1A
    long compression;          // 0x1C
    long imageSize;            // 0x20
    long xPelsPerMeter;        // 0x24
    long yPelsPerMeter;        // 0x28
    long coloursUsed;          // 0x2C
    long coloursImportant;     // 0x30
};

static inline tColour SwapColour(const tColour& c) {
    return tColour(c.Green(), c.Red(), 0xFF, c.Blue());
}

static void Load4(tFile* file, tBMPHeader* header, tImageHandler::Builder* builder);
static void Load8(tFile* file, tBMPHeader* header, tImageHandler::Builder* builder);
static void Load24(tFile* file, tBMPHeader* header, tImageHandler::Builder* builder);
static void ReadHeader(tFile* file, tBMPHeader* header);

// 0x80140F64
bool tBMPHandler::CheckFormat(int format) {
    return format == 3;
}

// 0x80140F74
void tBMPHandler::LoadImage(tFile* file, Builder* builder) {
    char msg[256];
    char magic[2];
    tBMPHeader header;
    int unused[2]; // frame filler: the original frame has 8 more bytes of locals

    file->GetData(magic, 1, 2);
    if ((magic[0] == 'B' && magic[1] == 'M') || (magic[0] == 'M' && magic[1] == 'B')) {
        if (magic[0] == 'M') {
            file->m_swap = !file->m_swap;
        }
        file->m_swap = !file->m_swap;
    } else {
        sprintf(msg, "Attempted to load an unsuported BMP format from file %s\n (Ignore will continue safely)",
                file->m_name);
        return;
    }

    ReadHeader(file, &header);
    if ((header.bpp != 1 && header.bpp != 4 && header.bpp != 8 && header.bpp != 24) || header.compression != 0) {
        sprintf(msg, "Attempted to load an unsuported BMP format from file %s\n (Ignore will continue safely)",
                file->m_name);
        return;
    }

    if (header.bpp == 4) {
        Load4(file, &header, builder);
    } else if (header.bpp == 8) {
        Load8(file, &header, builder);
    } else if (header.bpp == 24) {
        Load24(file, &header, builder);
    }
}

// 0x801410EC
int tBMPHandler::vf28() {
    return 0;
}

// 0x801410F4
// NONMATCHING: frame layout only: the original keeps the swizzle temp at 0x28 and the palette at
// 0x40 (frame 0xA8); this builds temp 0x34 / palette 0x38 (frame 0xA0). Code is otherwise identical.
static void Load4(tFile* file, tBMPHeader* header, tImageHandler::Builder* builder) {
    tColour palette[16];
    memset(palette, 0, sizeof(palette));
    int count = header->coloursUsed;
    if (count == 0) {
        count = 16;
    }
    file->GetData(palette, count, 4);
    for (int i = 0; i < count; i++) {
        palette[i] = SwapColour(palette[i]);
    }
    builder->BeginImage(header->width, header->height, 4, 1, (unsigned int*)palette);
    file->Advance(header->dataOffset - file->GetPosition());

    int width = header->width;
    int rowBytes;
    int pad = 0;
    int rem = (width / 2) & 3;
    if (rem) {
        pad = 4 - rem;
    }
    rowBytes = width / 2;
    unsigned char* packed = (unsigned char*)fn_801634D8(rowBytes);
    unsigned char* row = (unsigned char*)fn_801634D8(width);
    for (int y = 0; y < header->height; y++) {
        file->GetData(packed, rowBytes, 1);
        for (int x = 0; x < rowBytes; x++) {
            row[x * 2] = packed[x] >> 4;
            row[x * 2 + 1] = packed[x] & 0xF;
        }
        builder->AddRow8(row);
        file->Advance(pad);
    }
    fn_80163500(packed);
    fn_80163500(row);
    builder->EndImage();
}

// 0x801414D0
// NONMATCHING: frame layout only, as Load4 (original temp 0x24 / palette 0x3C, frame 0x460; this
// builds 0x30 / 0x34, frame 0x458).
static void Load8(tFile* file, tBMPHeader* header, tImageHandler::Builder* builder) {
    tColour palette[256];
    memset(palette, 0, sizeof(palette));
    int count = header->coloursUsed;
    if (count == 0) {
        count = 256;
    }
    file->GetData(palette, count, 4);
    for (int i = 0; i < count; i++) {
        palette[i] = SwapColour(palette[i]);
    }
    builder->BeginImage(header->width, header->height, 8, 1, (unsigned int*)palette);
    file->Advance(header->dataOffset - file->GetPosition());

    int rowBytes = header->width;
    int pad = 0;
    int rem = rowBytes & 3;
    if (rem) {
        pad = 4 - rem;
    }
    unsigned char* row = (unsigned char*)fn_801634D8(rowBytes);
    for (int y = 0; y < header->height; y++) {
        file->GetData(row, rowBytes, 1);
        builder->AddRow8(row);
        file->Advance(pad);
    }
    fn_80163500(row);
    builder->EndImage();
}

// 0x8014173C
static void Load24(tFile* file, tBMPHeader* header, tImageHandler::Builder* builder) {
    builder->BeginImage(header->width, header->height, 24, 1, 0);
    int width = header->width;
    int pad = 0;
    if ((width * 3) & 3) {
        pad = 4 - ((width * 3) & 3);
    }
    unsigned char* row = (unsigned char*)fn_801634D8(width * 4);
    for (int y = 0; y < header->height; y++) {
        unsigned char* p = row;
        for (int x = 0; x < width; x++) {
            p[0] = file->GetUChar();
            p[1] = file->GetUChar();
            p[2] = file->GetUChar();
            p[3] = 0xFF;
            p += 4;
        }
        file->Advance(pad);
        builder->AddRow32(row);
    }
    fn_80163500(row);
    builder->EndImage();
}

// 0x80141888
static void ReadHeader(tFile* file, tBMPHeader* header) {
    header->fileSize = file->GetLong();
    header->reserved[0] = file->GetUChar();
    header->reserved[1] = file->GetUChar();
    header->reserved[2] = file->GetUChar();
    header->reserved[3] = file->GetUChar();
    header->dataOffset = file->GetLong();
    header->infoSize = file->GetLong();
    header->width = file->GetLong();
    header->height = file->GetLong();
    header->planes = file->GetUWord();
    header->bpp = file->GetUWord();
    header->compression = file->GetLong();
    header->imageSize = file->GetLong();
    header->xPelsPerMeter = file->GetLong();
    header->yPelsPerMeter = file->GetLong();
    header->coloursUsed = file->GetLong();
    header->coloursImportant = file->GetLong();
}

// 0x80141A50
tBMPHandler::~tBMPHandler() {}

// @rename 0x80141AD4 GetExtension__11tBMPHandlerFv
// @rename 0x80141ADC vf14__11tBMPHandlerFv
// @rename 0x80141AE4 vf18__11tBMPHandlerFv
// @rename 0x80141AEC GetFullPath__13tImageHandlerFv
