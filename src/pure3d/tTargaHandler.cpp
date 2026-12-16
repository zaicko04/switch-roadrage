// UNIT-NOTE: the tTargaHandler TU: .text 0x8015E2F0-0x8015E958, .data 0x80251010-0x80251138,
// .sdata 0x802A5D38 ("tga").
#include "pure3d/tTargaHandler.h"

// TODO(header): msl
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* memset(void* dst, int c, unsigned long n);
// end TODO(header)

#include "pure3d/tColour.h"


// 0x8015E2F0
static void LoadColourMapped(tTargaHeader* header, tFile* file, tImageHandler::Builder* builder) {
    int count = header->colourMapLength;
    tColour palette[256];
    if (count < 256) {
        memset(&palette[count], 0, (256 - count) * sizeof(tColour));
    }
    if (header->colourMapDepth == 24) {
        for (int i = 0; i < count; i++) {
            unsigned char b = file->GetUChar();
            unsigned char g = file->GetUChar();
            unsigned char r = file->GetUChar();
            palette[i].Set(r, g, b);
        }
    } else {
        file->GetData(palette, count * sizeof(tColour), 1);
    }
    builder->BeginImage(header->width, header->height, 8, 1, (unsigned int*)palette);
    unsigned char* row = (unsigned char*)fn_801634D8(header->width);
    for (int y = 0; y < header->height; y++) {
        file->GetData(row, header->width, 1);
        builder->AddRow8(row);
    }
    fn_80163500(row);
    builder->EndImage();
}

// 0x8015E4AC
static void LoadTrueColour(tTargaHeader* header, tFile* file, tImageHandler::Builder* builder) {
    builder->BeginImage(header->width, header->height, header->bpp, 1, 0);
    unsigned char* row = (unsigned char*)fn_801634D8(header->width * 4);
    if (header->bpp == 32) {
        for (int y = 0; y < header->height; y++) {
            file->GetData(row, header->width, 4);
            builder->AddRow32(row);
        }
    } else {
        for (int y = 0; y < header->height; y++) {
            int n = header->width;
            unsigned char* p = row;
            do {
                p[3] = file->GetUChar();
                p[2] = file->GetUChar();
                p[1] = file->GetUChar();
                p[0] = 0xFF;
                p += 4;
            } while (--n);
            builder->AddRow32(row);
        }
    }
    fn_80163500(row);
    builder->EndImage();
}

// 0x8015E624
bool tTargaHandler::CheckFormat(int format) {
    return format == 2;
}

// 0x8015E634
void tTargaHandler::LoadImage(tFile* file, Builder* builder) {
    tTargaHeader header;
    file->m_swap = !file->m_swap;
    header.idLength = file->GetUChar();
    header.colourMapType = file->GetUChar();
    header.imageType = file->GetUChar();
    header.colourMapStart = file->GetUWord();
    header.colourMapLength = file->GetUWord();
    header.colourMapDepth = file->GetUChar();
    header.xOrigin = file->GetUWord();
    header.yOrigin = file->GetUWord();
    header.width = file->GetUWord();
    header.height = file->GetUWord();
    header.bpp = file->GetUChar();
    header.descriptor = file->GetUChar();

    if (header.imageType != 1 && header.imageType != 2) {
        char msg[256];
        sprintf(msg, "Attempted to load an unsuported TARGA format from file %s\n (Ignore will continue safely)",
                file->m_name);
        return;
    }
    if (header.colourMapType != 0 && header.colourMapType != 1) {
        char msg[256];
        sprintf(msg, "Attempted to load an unsuported TARGA format from file %s\n (Ignore will continue safely)",
                file->m_name);
        return;
    }
    if (header.bpp != 32 && header.bpp != 24 && header.bpp != 8) {
        char msg[256];
        sprintf(msg, "Attempted to load an unsuported TARGA format from file %s\n (Ignore will continue safely)",
                file->m_name);
        return;
    }
    if (header.width > 4096 || header.height > 4096) {
        char msg[256];
        sprintf(msg, "Attempted to load an unsuported TARGA format from file %s\n (Ignore will continue safely)",
                file->m_name);
        return;
    }
    int unused; // frame filler: the original has 4 more bytes of locals below the messages
    file->Advance(header.idLength);
    if (header.imageType == 1) {
        LoadColourMapped(&header, file, builder);
    } else if (header.imageType == 2) {
        LoadTrueColour(&header, file, builder);
    }
}

// 0x8015E8B4
int tTargaHandler::vf28() {
    return 0;
}

// 0x8015E8BC
tTargaHandler::~tTargaHandler() {}

// @rename 0x8015E940 GetExtension__13tTargaHandlerFv
// @rename 0x8015E948 vf14__13tTargaHandlerFv
// @rename 0x8015E950 vf18__13tTargaHandlerFv
