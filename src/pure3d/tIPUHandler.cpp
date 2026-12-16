// UNIT-NOTE: the tIPUHandler TU: .text 0x8015099C-0x80150CD8, .data 0x8024F10C-0x8024F1D8, .sdata
// "ipu".
#include "pure3d/tIPUHandler.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);


// The 16-byte IPU file header (copied in front of the payload).
struct IPUHeader {
    long m_magic;          // 0x0
    long m_size;           // 0x4
    short m_width;         // 0x8
    short m_height;        // 0xA
    long m_frames;         // 0xC
};

// 0x8015099C
static bool LoadIPU(tFile* file, tImageHandler::Builder* builder, int size) {
    file->GetPosition();
    IPUHeader header;
    header.m_magic = file->GetLong();
    header.m_size = file->GetLong();
    header.m_width = file->GetUWord();
    header.m_height = file->GetUWord();
    header.m_frames = file->GetLong();
    builder->BeginImage(header.m_width, header.m_height, 32, 0, 0);
    int length = file->GetSize() - file->GetPosition();
    if (size != -1) {
        length = size;
    }
    char* data = new char[length + 100];
    if (!data) {
        return false;
    }
    memcpy(data, &header, sizeof(header));
    file->GetData(data + sizeof(header), length - sizeof(header), 1);
    builder->vf20(0, data, length);
    builder->EndImage();
    return true;
}

// 0x80150B50
tIPUHandler::tIPUHandler() {}

// 0x80150B8C
int tIPUHandler::vf14() {
    return 1;
}

// 0x80150B94
bool tIPUHandler::CheckFormat(int format) {
    return format == 4;
}

// 0x80150BA4
void tIPUHandler::LoadImage(tFile* file, Builder* builder) {
    builder->SetType(9);
    int size = builder->GetSize();
    builder->SetSize(-1);
    LoadIPU(file, builder, size);
}

// 0x80150C3C
int tIPUHandler::vf28() {
    return 0;
}

// @rename 0x8015099C LoadIPU__FP5tFilePQ213tImageHandler7Builderi
// @rename 0x80150C44 __dt__11tIPUHandlerFv
// @rename 0x80150CC8 GetExtension__11tIPUHandlerFv
// @rename 0x80150CD0 vf18__11tIPUHandlerFv
