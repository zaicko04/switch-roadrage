// UNIT-NOTE: the tRawImageHandler TU: .text 0x8015A268-0x8015A45C, .data 0x80250A00-0x80250B3C,
// .sdata "raw" 0x802A5C20.
#include "pure3d/tRawImageHandler.h"

extern "C" void fn_80150534(const char* fmt, ...); // debug printf

// File header of a memory-imaged texture. size 0x1C
struct tRawImageHeader {
    unsigned int magic;   // 0x0 'P3DI'
    int version;          // 0x4
    int width;            // 0x8
    int height;           // 0xC
    int bpp;              // 0x10
    unsigned int palSize; // 0x14 bytes of palette
    unsigned int size;    // 0x18 bytes of image data
};

// 0x8015A268
bool tRawImageHandler::CheckFormat(int format) {
    switch (format) {
    case 0xB:
    case 0xC:
    case 0xD:
    case 0xE:
        return true;
    }
    return false;
}

// 0x8015A28C
void tRawImageHandler::LoadImage(tFile* file, Builder* builder) {
    tRawImageHeader header;
    file->GetData(&header, 7, 4);
    if (header.magic != 0x49443350) {
        fn_80150534("Warning: unsuported Pure3D memory imaged format from file %s\n", file->m_name);
        return;
    }
    builder->BeginImage(header.width, header.height, header.bpp, 0, 0);
    if (header.palSize) {
        void* palette = builder->GetPalette();
        if (palette) {
            file->GetData(palette, header.palSize, 1);
        }
    }
    void* data = builder->GetData();
    if (data) {
        file->GetData(data, header.size, 1);
    }
    builder->EndImage();
}

// @rename 0x8015A3C0 __dt__16tRawImageHandlerFv
// @rename 0x8015A444 GetExtension__16tRawImageHandlerFv
// @rename 0x8015A44C vf14__16tRawImageHandlerFv
// @rename 0x8015A454 vf18__16tRawImageHandlerFv
