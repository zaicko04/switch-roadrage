// UNIT-NOTE: the tImageConverter TU: .text 0x8014CCE0-0x8014DF40, .data 0x8024EA60-0x8024EC10
// (RTTI base lists, error strings, vtable 0x8024EBD4).
#include "pure3d/tImageConverter.h"
#include "pure3d/tEntityStore.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// TODO(header): DebugStream (game/DebugStream.cpp)
void fn_8013FCD0(int disabled, const char* s0, const char* s1, const char* s2, const char* s3,
                 const char* s4);
class DebugStream {
public:
    DebugStream& operator<<(const char* s); // 0x8013FFB8
    DebugStream& operator<<(int manip);     // 0x8014000C (0 = end of line)
};
DebugStream& fn_8013FE4C(int channel);
// end TODO(header)

inline tContext* xContext() {
    tPlatform* p = tPlatform::Get();
    tContext* c = p->m_context;
    return c;
}
inline pddiDisplay* p3dDisplay() {
    tContext* c = xContext();
    return c->m_display;
}
inline pddiTexture* GetPddi(tTexture* t) {
    pddiTexture* p = t->m_pddi;
    return p;
}
inline pddiLockInfo* LockSurface(pddiSurface* s) {
    pddiLockInfo* l = s->Lock(2);
    return l;
}

inline unsigned char* LockBits(pddiLockInfo* info) {
    unsigned char* b = (unsigned char*)info->bits;
    return b;
}

inline unsigned int ConvertPixel(pddiLockInfo* info, unsigned int colour) {
    unsigned int p = info->MakePixel(colour);
    return p;
}

static inline bool CreateTex(pddiTexture* p, int w, int h, int bpp, int alpha, int mips, int type, int usage) {
    return p->Create(w, h, bpp, alpha, mips, type, usage);
}

// 0x8014CCE0
tImageConverter::tImageConverter() {}

// 0x8014CCF0
tImageConverter::~tImageConverter() {}

// 0x8014CD3C
// @rename 0x8014CD3C ImageToTexture__15tImageConverterFP6tImagei
tTexture* tImageConverter::ImageToTexture(tImage* image, int noTiling) {
    tTexture* texture = new tTexture;
    tTexture* result = texture;
    int pad[2]; // frame filler
    fn_80146F24(result, image);
    int type;
    if (image->m_bpp == 8) {
        type = 1;
    } else {
        type = 0;
    }
    pddiTexture* pddi = texture->m_pddi;
    if (!CreateTex(pddi, image->m_width, image->m_height, image->m_bpp, image->m_unk24, 0, type,
                   0)) {
        switch (pddi->GetLastError()) {
        case 1:
            break;
        case 0xC8:
            fn_8013FCD0(0, "Texture error: texture width and height are not powers of two, ", 0, 0,
                        0, 0);
            result->Release();
            result = 0;
            break;
        case 0xC9:
            fn_8013FCD0(0, "Texture error: texture width or height is too large, ", 0, 0, 0, 0);
            result->Release();
            result = 0;
            break;
        default:
            fn_8013FCD0(0, "PDDI can't create texture: unknown error, ", 0, 0, 0, 0);
            result->Release();
            result = 0;
            break;
        }
    }
    if (result) {
        ImageToLock(image, pddi->Lock(0, 0));
        pddi->Unlock(0);
        tImage8* image8 = dynamic_cast<tImage8*>(image);
        if (image8) {
            if (pddi->GetPixelFormat() == 7 || pddi->GetPixelFormat() == 8) {
                result->m_pddi->SetPalette(256, image8->GetPalette());
            }
        }
    }
    return result;
}

// 0x8014CF80
void* tImageConverter::fn_8014CF80() {
    return 0;
}

// 0x8014CF88
void* tImageConverter::fn_8014CF88() {
    return 0;
}

// 0x8014CF90
void tImageConverter::UpdateTexture(tImage* image, tTexture* texture, int mip) {
    if (texture) {
        ImageToLock(image, texture->m_pddi->Lock(mip, 0));
        texture->m_pddi->Unlock(mip);
        tImage8* image8 = dynamic_cast<tImage8*>(image);
        if (image8) {
            texture->m_pddi->SetPalette(256, image8->GetPalette());
        }
    }
}

// 0x8014D07C
void tImageConverter::ImageToLock(tImage* image, pddiLockInfo* info) {
    int format = info->format;
    if (info->width != image->m_width || info->height != image->m_height) {
        fn_8013FE4C(1) << "Pure3D : tImageConverter::UpdateTexture() src size != dest size, image : "
                       << (const char*)0 << 0;
        return;
    }
    switch (format) {
    case 7:
        Copy8(image, info);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        Convert16(image, info);
        break;
    case 6:
        Convert32(image, info);
        break;
    default:
        fn_8013FCD0(0, "Pixel format for texture is not supported, ", 0, 0, 0, 0);
        break;
    }
}

// 0x8014D144
void tImageConverter::fn_8014D144() {}

// 0x8014D148
void tImageConverter::Copy8(tImage* image, pddiLockInfo* info) {
    unsigned char* dst;
    unsigned char* src = (unsigned char*)image->m_data;
    dst = LockBits(info);
    for (int y = 0; y < info->height; y++) {
        memcpy(dst, src, info->width);
        src += info->width;
        dst += info->pitch;
    }
}

// 0x8014D1C8
void tImageConverter::Copy32(unsigned int* src, unsigned int* dst, pddiLockInfo* info) {
    int height = info->height;
    if (info->native) {
        unsigned char* d = (unsigned char*)dst;
        while (height--) {
            memcpy(d, src, info->width * 4);
            src += info->width;
            d += info->pitch;
        }
    } else {
        int skip = (info->pitch - info->width * 4) / 4;
        for (; height != 0; height--) {
            for (int x = info->width; x != 0; x--) {
                *dst++ = ConvertPixel(info, *src++);
            }
            dst += skip;
        }
    }
}

inline void tImageConverter::Pack16(unsigned int* src, unsigned short* dst, pddiLockInfo* info) {
    int skip = (info->pitch - info->width * 2) / 2;
    for (int height = info->height; height != 0; height--) {
        for (int x = info->width; x != 0; x--) {
            *dst++ = ConvertPixel(info, *src++);
        }
        dst += skip;
    }
}

inline void tImageConverter::Convert16Slow(tImage* image, unsigned short* dst, pddiLockInfo* info) {
    int skip = (info->pitch - info->width * 2) / 2;
    for (int y = 0; y < info->height; y++) {
        for (int x = 0; x < info->width; x++) {
            *dst++ = ConvertPixel(info, image->GetPixel(x, y));
        }
        dst += skip;
    }
}

// 0x8014D3F8
void tImageConverter::Convert16(tImage* image, pddiLockInfo* info) {
    unsigned short* dst = (unsigned short*)info->bits;
    if (image->m_bpp == 32) {
        Pack16((unsigned int*)image->m_data, dst, info);
    } else {
        Convert16Slow(image, dst, info);
    }
}

inline void tImageConverter::Convert32Slow(tImage* image, unsigned int* dst, pddiLockInfo* info) {
    int skip = (info->pitch - info->width * 4) / 4;
    for (int y = 0; y < info->height; y++) {
        for (int x = 0; x < info->width; x++) {
            *dst++ = ConvertPixel(info, image->GetPixel(x, y));
        }
        dst += skip;
    }
}

// 0x8014D6B0
void tImageConverter::Convert32(tImage* image, pddiLockInfo* info) {
    unsigned int* dst = (unsigned int*)info->bits;
    if (image->m_bpp == 32) {
        Copy32((unsigned int*)image->m_data, dst, info);
    } else {
        Convert32Slow(image, dst, info);
    }
}

// 0x8014D7D0
pddiSurface* tImageConverter::ImageToSurface(tImage* image) {
    int width = image->m_width;
    int height = image->m_height;
    pddiSurface* surface = p3dDisplay()->NewSurface(width, height);
    pddiLockInfo* lock = LockSurface(surface);
    ImageToLock(image, lock);
    surface->Unlock();
    return surface;
}

// 0x8014D890
tImage* tImageConverter::Screenshot() {
    int width = p3dDisplay()->GetWidth();
    int height = p3dDisplay()->GetHeight();
    pddiSurface* surface = p3dDisplay()->NewSurface(width, height);
    pddiRect rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = width;
    rect.bottom = height;
    p3dDisplay()->Screenshot(surface, &rect);
    tImage* image = SurfaceToImage(surface);
    surface->Release();
    return image;
}

// 0x8014D9A8
tImage* tImageConverter::SurfaceToImage(pddiSurface* surface) {
    tImage* image = new tImage32;
    image->Create(surface->GetWidth(), surface->GetHeight());
    CopyLockToImage(surface->Lock(2), image);
    surface->Unlock();
    return image;
}

// 0x8014DA9C
tImage* tImageConverter::LockToImage(pddiLockInfo* info) {
    tImage* image = new tImage32;
    image->Create(info->width, info->height);
    CopyLockToImage(info, image);
    return image;
}

// 0x8014DB30
// NONMATCHING: regalloc only (shift/count temporaries r6-r9 rotated by one register).
void tImageConverter::CopyLockToImage(pddiLockInfo* info, tImage* image) {
    unsigned int rs = info->rPos + ((8 - info->rShift) - info->rShift);
    unsigned int gs = info->gPos + ((8 - info->gShift) - info->gShift);
    unsigned int bs = info->bPos + ((8 - info->bShift) - info->bShift);
    int width = image->GetWidth();
    int height = image->GetHeight();
    switch (info->depth) {
    case 16: {
        int pitch = info->pitch / 2;
        unsigned short* src = (unsigned short*)LockBits(info);
        unsigned int* dst = (unsigned int*)image->GetData();
        for (int y = 0; y < height; y++) {
            unsigned short* s = src;
            for (int x = 0; x < width; x++) {
                unsigned int p = *s++;
                unsigned int r = p & info->rMask;
                unsigned int g = p & info->gMask;
                unsigned int b = p & info->bMask;
                *dst++ = ((((r >> info->rPos) << info->rShift) | (r >> rs)) | 0xFF000000) |
                         (((g >> info->gPos) << info->gShift) | (g >> gs)) |
                         (((b >> info->bPos) << info->bShift) | (b >> bs));
            }
            src += pitch;
        }
        break;
    }
    case 32: {
        int pitch = info->pitch / 4;
        unsigned int* src = (unsigned int*)LockBits(info);
        unsigned int* dst = (unsigned int*)image->GetData();
        for (int y = 0; y < height; y++) {
            unsigned int* s = src;
            for (int x = 0; x < width; x++) {
                unsigned int p = *s++;
                unsigned int r = p & info->rMask;
                unsigned int g = p & info->gMask;
                unsigned int b = p & info->bMask;
                *dst++ = ((((r >> info->rPos) << info->rShift) | (r >> rs)) | 0xFF000000) |
                         (((g >> info->gPos) << info->gShift) | (g >> gs)) |
                         (((b >> info->bPos) << info->bShift) | (b >> bs));
            }
            src += pitch;
        }
        break;
    }
    }
}
