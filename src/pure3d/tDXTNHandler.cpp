// UNIT-NOTE: tDXTNHandler (the .dds loader): .text 0x80146A00-0x80146E40; .data
// 0x8024E158-0x8024E220 ("tDXTNHandler", RTTI records, vtable 0x8024E1D0); .sdata 0x802A56E0 ("dds").
#include "pure3d/tRefCounted.h"
#include "pure3d/tFile.h"

#include "pure3d/utility.h"

// TODO(header): tFileHandler / tImageHandler / tImageHandler::Builder (pure3d; image handler TU,
// vtable 0x8024ED4C). The accessors at 0x2C-0x38 are the weak inlines 0x8000E484/0x8000E48C/
// 0x8000E47C/0x80141AEC; Builder::SetData / SetFormat are the weak empty inlines emitted here.
class tEntityStore;
class tFileHandler : public tRefCounted {
public:
    virtual ~tFileHandler() {}
#ifdef PORT
    // the real slots 0x0C/0x10 (pure3d/tFileHandler.h), so this TU's copy of the vtable has the
    // real class's size
    virtual bool CheckExtension(const char* filename) = 0;
    virtual int Load(tFile* file, tEntityStore* store) = 0;
#endif
};

class tImageHandler : public tFileHandler {
public:
    class Builder {
    public:
        virtual void Begin(int width, int height, int type, int a, int b); // 0x08
        virtual void vf0C();
        virtual void vf10();
        virtual void SetData(void* data, int size) {} // 0x14 (weak 0x80146D04)
        virtual void vf18();
        virtual void vf1C();
        virtual void vf20();
        virtual void vf24();
        virtual void vf28();
        virtual void SetFormat(int format) {}         // 0x2C (weak 0x80146D08)
        virtual void End();                           // 0x30
    };

    virtual ~tImageHandler() {}
#ifdef PORT
    virtual bool CheckExtension(const char* filename);
    virtual int Load(tFile* file, tEntityStore* store);
#else
    virtual void vf0C();
    virtual void vf10();
#endif
    virtual int vf14() = 0;
    virtual int vf18() = 0;
    virtual const char* GetExtension() = 0;
    virtual bool CheckFormat(int format) = 0;
    virtual void LoadImage(tFile* file, Builder* builder) = 0;
    virtual int vf28();
    virtual void SetUnk8(int v);
    virtual int GetUnk8();
    virtual void SetUnkC(bool v);
    virtual bool GetUnkC();

    int m_unk8;   // 0x8
    bool m_unkC;  // 0xC
#ifdef PORT
    int m_width;  // 0x10 (pure3d/tImageHandler.h: the real class is 0x18)
    int m_height; // 0x14
#endif
};
// end TODO(header)

// vtable 0x8024E1D0
class tDXTNHandler : public tImageHandler {
public:
    virtual ~tDXTNHandler() {}
    virtual const char* GetExtension() { return "dds"; }
    virtual int vf14() { return 1; }
    virtual int vf18() { return 0; }
    virtual bool CheckFormat(int format);
    virtual void LoadImage(tFile* file, Builder* builder);
    virtual int vf28();
};

struct DDSPixelFormat {
    unsigned int size;        // 0x0
    unsigned int flags;       // 0x4
    unsigned int fourCC;      // 0x8
    unsigned int rgbBitCount; // 0xC
    unsigned int rMask;
    unsigned int gMask;
    unsigned int bMask;
    unsigned int aMask;

    int GetFormat();
};

struct DDSHeader {
    unsigned int size;            // 0x0
    unsigned int flags;           // 0x4
    unsigned int height;          // 0x8
    unsigned int width;           // 0xC
    unsigned int pitch;           // 0x10
    unsigned int depth;           // 0x14
    unsigned int mipMapCount;     // 0x18
    unsigned int reserved[11];    // 0x1C
    DDSPixelFormat pixelFormat;   // 0x48
    unsigned int caps[4];         // 0x68
    unsigned int reserved2;       // 0x78
};

static void LoadDDS(tFile* file, tImageHandler::Builder* builder);

// 0x80146A00
bool tDXTNHandler::CheckFormat(int format) {
    switch (format) {
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        return true;
    }
    return false;
}

// 0x80146A24
void tDXTNHandler::LoadImage(tFile* file, Builder* builder) {
    LoadDDS(file, builder);
}

// 0x80146A4C
int tDXTNHandler::vf28() {
    return 0;
}

// 0x80146A54
static void LoadDDS(tFile* file, tImageHandler::Builder* builder) {
    unsigned int magic;
    file->GetData(&magic, 1, 4);
    if (magic == 0x44445320) {
        file->m_swap = true;
    }
    DDSHeader header;
    file->GetData(&header, 0x1F, 4);

    int format;
    switch (header.pixelFormat.GetFormat()) {
    case 0xB: format = 4; break;
    case 0xC: format = 5; break;
    case 0xD: format = 6; break;
    case 0xE: format = 7; break;
    case 0xF: format = 8; break;
    default: return;
    }
    builder->SetFormat(format);
    builder->Begin(header.width, header.height, 2, 0, 0);

    unsigned int size;
    if (header.flags & 0x80000) {
        unsigned int linearSize = header.pitch;
        unsigned int start = file->GetPosition() & ~31;
        unsigned int skip = file->GetPosition() - start;
        file->SetPosition(start);
        size = linearSize + skip;
        unsigned int readSize = (size + 31) & ~31;
        unsigned char* buffer = (unsigned char*)fn_801634D8(linearSize + 0x40);
        if (buffer == 0) {
            return;
        }
        file->GetData(buffer, readSize, 1);
        file->Advance((start + size) - file->GetPosition());
        builder->SetData(buffer + skip, linearSize);
        fn_80163500(buffer);
    } else {
        size = (header.width * header.pixelFormat.rgbBitCount) >> 3;
        unsigned char* buffer = (unsigned char*)fn_801634D8(header.pitch * header.height);
        if (buffer == 0) {
            return;
        }
        unsigned char* p = buffer;
        for (unsigned int y = 0; y < header.height; y++) {
            file->GetData(p, size, 1);
            p += header.pitch;
        }
        builder->SetData(buffer, header.pitch * header.height);
        fn_80163500(buffer);
    }
    builder->End();
}

// @rename 0x80146D04 SetData__Q213tImageHandler7BuilderFPvi
// @rename 0x80146D08 SetFormat__Q213tImageHandler7BuilderFi

// @rename 0x80146D0C GetFormat__14DDSPixelFormatFv
inline int DDSPixelFormat::GetFormat() {
    switch (fourCC) {
    case 0x31545844: return 0xB; // "DXT1" read little-endian
    case 0x32545844: return 0xC;
    case 0x33545844: return 0xD;
    case 0x34545844: return 0xE;
    case 0x35545844: return 0xF;
    }
    return 0;
}

// @rename 0x80146DA4 __dt__12tDXTNHandlerFv
// @rename 0x80146E28 GetExtension__12tDXTNHandlerFv
// @rename 0x80146E30 vf14__12tDXTNHandlerFv
// @rename 0x80146E38 vf18__12tDXTNHandlerFv
