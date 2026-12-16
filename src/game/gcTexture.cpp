// UNIT-NOTE: TU = the pddi GameCube texture file: .text 0x80199864-0x8019AFB4 = the TEV stage
// helper fn_80199864, the pixel-format helper 0x80199934, gcTexture::Create 0x80199C8C, the ctor
// + weak ~pddiTexture, the rest of gcTexture (0x80199FAC-0x8019AF00), the __sinit 0x8019AF00 that
// builds the lock pool, and the weak pddiLockInfo ctor 0x8019AF58 it uses. .data
// 0x8025A288-0x8025A3C4 (format-helper jump table, RTTI, the gcTexture and pddiTexture
// vtables), .ctors 0x801FC598, .bss 0x8029BD50 (lock pool, 0x114) and 0x8029BE64 (tiling
// scratch buffer, 0x4004), .sdata2 0x802ABC90-0x802ABCA0. GameCube-only backend (DECOMP.md).
#include "pddi/gc/gcTexture.h"
#include "pddi/gc/gcShader.h"
#include "sdk/os.h"

// TODO(header): pddi aligned memory (pddiObject TU), libc
extern "C" {
void* memcpy(void* dst, const void* src, unsigned int n);
void* memset(void* dst, int c, unsigned int n);
}
// end TODO(header)

// The three lock slots a texture can hold at once.
struct gcTextureLockPool {
    gcTextureLockPool() {
        owner[0] = 0;
        owner[1] = 0;
        owner[2] = 0;
    }
    pddiLockInfo info[3]; // 0x0
    gcTexture* owner[3];  // 0x108
};

// This TU's statics (kept under their lbl_ names with C linkage until symbols.txt names them).
extern "C" gcTextureLockPool lbl_8029BD50;
extern "C" unsigned char lbl_8029BE64[0x4000];
gcTextureLockPool lbl_8029BD50;  // .bss 0x8029BD50, built by the __sinit 0x8019AF00
unsigned char lbl_8029BE64[0x4000]; // .bss 0x8029BE64, the tiling scratch buffer

static inline void* PhysicalToCached(void* p) {
    return (void*)((unsigned int)p + 0x80000000);
}

// 0x80199864
extern "C" void fn_80199864(gcTevStage* tev, int stage) {
    fn_800EB180(stage, tev->texCoord, tev->texMap, tev->channel);
    fn_800EACE8(stage, tev->combiner->color->op, 0, tev->combiner->color->scale, 1, 0);
    fn_800EABE4(stage, tev->combiner->color->in[0], tev->combiner->color->in[1],
                tev->combiner->color->in[2], tev->combiner->color->in[3]);
    fn_800EADA8(stage, tev->combiner->alpha->op, 0, tev->combiner->alpha->scale, 1, 0);
    fn_800EAC64(stage, tev->combiner->alpha->in[0], tev->combiner->alpha->in[1],
                tev->combiner->alpha->in[2], tev->combiner->alpha->in[3]);
}

// The 32-bit lock layout (every format's lock info starts out with it).
static inline void SetLockLayout(pddiLockInfo* info) {
    info->rPos = 0;
    info->rShift = 8;
    info->gPos = 8;
    info->gShift = 0;
    info->bPos = 24;
    info->bShift = 0;
    info->aPos = 0;
    info->aShift = 24;
    info->rMask = 0xFF00;
    info->gMask = 0xFF0000;
    info->bMask = 0xFF000000;
    info->aMask = 0xFF;
}

// 0x80199934
// Picks the pddi pixel format for type / bpp / alphaDepth, fills the lock info and
// the GX texture format; 0 = unsupported.
static int PickFormat(int type, int bpp, int alphaDepth, pddiLockInfo* info, int* gxFormat) {
    info->depth = bpp;
    info->format = 0;
    info->native = false;
    SetLockLayout(info);
    switch (type) {
    case 0:
        switch (alphaDepth) {
        case 0:
            if (bpp <= 16) {
                return 1;
            }
            info->native = true;
            SetLockLayout(info);
            *gxFormat = 6;
            return 6;
        case 1:
            if (bpp <= 16) {
                return 2;
            }
            info->native = true;
            SetLockLayout(info);
            *gxFormat = 6;
            return 6;
        default:
            if (bpp <= 16) {
                return 0;
            }
            info->native = true;
            SetLockLayout(info);
            *gxFormat = 6;
            return 6;
        }
    case 1:
        if (bpp == 4) {
            info->native = true;
            *gxFormat = 8;
            return 8;
        }
        if (bpp == 8) {
            info->native = true;
            *gxFormat = 9;
            return 7;
        }
        break;
    case 2:
        if (bpp == 8 && alphaDepth == 8) {
            info->native = true;
            *gxFormat = 1;
            return 9;
        }
        if (bpp == 8 && alphaDepth == 4) {
            info->native = true;
            *gxFormat = 2;
            return 9;
        }
        if (bpp == 8 && alphaDepth == 0) {
            info->native = true;
            *gxFormat = 1;
            return 9;
        }
        if (bpp == 4 && alphaDepth == 0) {
            info->native = true;
            *gxFormat = 0;
            return 9;
        }
        if (bpp == 4 && alphaDepth == 4) {
            info->native = true;
            *gxFormat = 0;
            return 9;
        }
        return 0;
    case 3:
        return 0;
    case 4:
        info->native = true;
        *gxFormat = 14;
        return 11;
    case 5:
    case 6:
    case 7:
    case 8:
        return 0;
    case 10:
        if (bpp == 24) {
            *gxFormat = 6;
            return 17;
        }
        if (bpp == 16) {
            *gxFormat = 3;
            return 18;
        }
        if (bpp == 8) {
            *gxFormat = 1;
            return 19;
        }
        break;
    }
    return 0;
}

// NONMATCHING: GC backend, scheduling only (+ local lock info 4 bytes lower in the frame)
// 0x80199C8C
bool gcTexture::Create(int width, int height, int bpp, int alphaDepth, int nMip, int type,
                       int usage) {
    m_width = width;
    m_height = height;
    m_bpp = bpp;
    m_alphaDepth = alphaDepth;
    m_wrap = 1;
    m_nMip = nMip;
    m_type = type;
    pddiLockInfo info;
    m_format = PickFormat(m_type, m_bpp, m_alphaDepth, &info, &m_gxFormat);
    info.format = m_format;
    if (m_format == 11) {
        m_bpp = 4;
    }
    if (m_format == 0) {
        m_lastError = 0xCA;
        return false;
    }
    if (nMip >= 6) {
        m_lastError = 0xC9;
        return false;
    }
    if ((m_width & (m_width - 1)) || (m_height & (m_height - 1))) {
        if (m_nMip) {
            m_lastError = 0xC8;
            return false;
        }
        m_wrap = 0;
    }
    if (m_width > 1024 || m_height > 1024) {
        m_lastError = 0xC9;
        return false;
    }
    m_bits[0] = (unsigned char*)fn_801A1E68(
        fn_800E969C(m_width, m_height, m_gxFormat, m_nMip > 0, m_nMip + 1), 32);
    int offset = 0;
    for (int i = 1; i < m_nMip + 1; i++) {
        offset += (m_bpp * ((m_width >> (i - 1)) * (m_height >> (i - 1)))) / 8;
        offset = (offset + 31) & ~31;
        m_bits[i] = m_bits[0] + offset;
    }
    m_convert = true;
    if (m_type == 10) {
        m_convert = false;
    }
    return true;
}

// 0x80199ED8
gcTexture::gcTexture(gcContext* context) {
    m_context = context;
    m_nMip = 0;
    m_bits[0] = 0;
    m_tlut.dummy[0] = 0;
    m_tlut.dummy[1] = 0;
    m_tlut.dummy[2] = 0;
}

// 0x80199FAC
gcTexture::~gcTexture() {
    if (m_bits[0]) {
        fn_801A1EC8(m_bits[0]);
    }
    if (fn_800E9F5C(&m_tlut)) {
        fn_801A1EC8((void*)((unsigned int)fn_800E9F5C(&m_tlut) + 0x80000000));
    }
}

// 0x8019A054
int gcTexture::GetPixelFormat() {
    return m_format;
}

// 0x8019A05C
int gcTexture::GetWidth() {
    return m_width;
}

// 0x8019A064
int gcTexture::GetHeight() {
    return m_height;
}

// 0x8019A06C
int gcTexture::GetDepth() {
    return m_bpp;
}

// 0x8019A074
int gcTexture::GetNumMipMaps() {
    return m_nMip;
}

// 0x8019A07C
int gcTexture::GetAlphaDepth() {
    return m_alphaDepth;
}

// NONMATCHING: GC backend, regalloc/scheduling only
// 0x8019A084
pddiLockInfo* gcTexture::Lock(int mip, void* rect) {
    pddiLockInfo* info;
    int i;
    for (i = 0; i < 3; i++) {
        if (!lbl_8029BD50.owner[i]) {
            lbl_8029BD50.owner[i] = this;
            info = &lbl_8029BD50.info[i];
            goto found;
        }
    }
    info = 0;
found:
    if (!m_bits[0]) {
        return 0;
    }
    m_format = PickFormat(m_type, m_bpp, m_alphaDepth, info, &m_gxFormat);
    info->format = m_format;
    info->width = m_width >> mip;
    int pitch = (info->width * m_bpp) / 8;
    info->height = m_height >> mip;
    info->depth = m_bpp;
    switch (m_format) {
    case 11:
    case 17:
    case 18:
    case 19:
        info->pitch = pitch;
        info->bits = m_bits[mip];
        break;
    default:
        if (m_convert) {
            info->pitch = -pitch;
            info->bits = m_bits[mip] + (info->height - 1) * pitch;
        } else {
            info->pitch = pitch;
            info->bits = m_bits[mip];
        }
        break;
    }
    return info;
}

// 0x8019A200
void gcTexture::Unlock(int mip) {
    int width = m_width >> mip;
    int height = m_height >> mip;
    if (m_convert) {
        switch (m_bpp) {
        case 32:
            Swizzle32(m_bits[mip], width, height);
            break;
        case 16:
            Swizzle16(m_bits[mip], width, height);
            break;
        case 8:
            Swizzle8(m_bits[mip], width, height);
            break;
        case 4:
            if (m_format == 11) {
                SwizzleCMPR(m_bits[mip], width, height);
            } else {
                Swizzle4(m_bits[mip], width, height);
            }
            break;
        }
        DCFlushRange(m_bits[mip], (m_bpp * (width * height)) / 8);
    }
    InitTexObj();
    for (int i = 0; i < 3; i++) {
        if (lbl_8029BD50.owner[i] == this) {
            lbl_8029BD50.owner[i] = 0;
            break;
        }
    }
}

// 0x8019A3B0
void gcTexture::InitTexObj() {
    switch (m_type) {
    case 0:
    case 2:
    case 3:
    case 4:
        fn_800E98C0(&m_texObj, m_bits[0], m_width, m_height, m_gxFormat, m_wrap, m_wrap, 0);
        break;
    case 1:
        fn_800E9B34(&m_texObj, m_bits[0], m_width, m_height, m_gxFormat, m_wrap, m_wrap, 0, 0);
        break;
    case 10:
        fn_800E98C0(&m_texObj, m_bits[0], m_width, m_height, m_gxFormat, 0, 0, 0);
        break;
    }
    if (m_nMip > 0) {
        float bias = -0.5f;
        int minFilt = 5;
        int magFilt = 1;
        int maxAniso = 1;
        GXBool edgeLod = 1;
        GXBool biasClamp = 1;
        if (fn_800E9F5C(&m_tlut)) {
            bias = 0.0f;
            minFilt = 3;
            magFilt = 1;
            maxAniso = 0;
            edgeLod = 0;
            biasClamp = 0;
        }
        fn_800E9B7C(&m_texObj, minFilt, magFilt, 0.0f, m_nMip, bias, biasClamp, edgeLod, maxAniso);
    }
}

// 0x8019A534
void gcTexture::SetPriority(int priority) {}

// 0x8019A538
int gcTexture::vf5C() {
    return 0;
}

// 0x8019A540
void gcTexture::vf50() {}

// 0x8019A544
void gcTexture::vf54() {}

// 0x8019A548
void gcTexture::SetWrapMode(int mode) {
    m_wrap = mode;
    InitTexObj();
}

// 0x8019A56C
void gcTexture::Select(int texMap) {
    if (fn_800E9F5C(&m_tlut)) {
        fn_800E9F70(&m_tlut, 0);
    }
    fn_800E9EC0(&m_texObj, texMap);
}

// 0x8019A5C8
int gcTexture::GetGXFormat() {
    return m_gxFormat;
}

// 0x8019A5D0
void gcTexture::SetConvert(bool convert) {
    m_convert = convert;
}

// 0x8019A5D8
int gcTexture::GetPaletteSize() {
    return fn_800E9F68(&m_tlut);
}

// NONMATCHING: GC backend, regalloc/scheduling only (+0x10 frame)
// 0x8019A600
void gcTexture::SetPalette(int count, unsigned int* palette) {
    if (fn_800E9F5C(&m_tlut)) {
        fn_801A1EC8(PhysicalToCached(fn_800E9F5C(&m_tlut)));
    }
    unsigned short* lut = (unsigned short*)fn_801A1E68(count * 2, 32);
    unsigned int* src = palette;
    unsigned short* dst = lut;
    for (int i = 0; i < count; i++) {
        unsigned int c = *src;
        int a = c >> 24;
        if (a > 0xDF) {
            int r = (c >> 16) & 0xFF;
            int g = (c >> 8) & 0xFF;
            *dst = 0x8000 | ((r >> 3) << 10) | ((g >> 3) << 5) | ((c & 0xFF) >> 3);
        } else {
            int r = (c >> 16) & 0xFF;
            int g = (c >> 8) & 0xFF;
            *dst = ((r >> 4) << 8) | ((g >> 4) << 4) | ((c & 0xFF) >> 4) | ((a >> 5) << 12);
        }
        src++;
        dst++;
    }
    DCFlushRange(lut, count * 2);
    fn_800E9F14(&m_tlut, lut, 2, count);
}

// 0x8019A704
unsigned int* gcTexture::GetPalette() {
    return 0;
}

// NONMATCHING: GC backend; regalloc plus address-arithmetic association (target forms buffer + (x + row) and keeps y*width as its own induction variable), frame +0x18
// 0x8019A70C
void gcTexture::Swizzle32(unsigned char* bits, int width, int height) {
    unsigned char* buffer = lbl_8029BE64;
    int rowBytes = width * 4;
    int dstOffset = 0;
    for (int y = 0; y < height; y += 4) {
        unsigned char* rows = bits + (y * width) * 4;
        memcpy(buffer, rows, width * 16);
        memset(rows, 0, width * 16);
        int offset = dstOffset;
        int srcX = 0;
        for (int x = 0; x < width; x += 4) {
            unsigned char* ar = bits + offset;
            unsigned char* gb = ar + 32;
            int srcRow = 0;
            for (int row = 0; row < 4; row++) {
                unsigned char* src = buffer + (srcX + srcRow);
                ar[0] = src[0];
                ar[1] = src[1];
                gb[0] = src[2];
                gb[1] = src[3];
                ar[2] = src[4];
                ar[3] = src[5];
                gb[2] = src[6];
                gb[3] = src[7];
                ar[4] = src[8];
                ar[5] = src[9];
                gb[4] = src[10];
                gb[5] = src[11];
                ar[6] = src[12];
                ar[7] = src[13];
                gb[6] = src[14];
                gb[7] = src[15];
                srcRow += rowBytes;
                ar += 8;
                gb += 8;
            }
            offset += 64;
            srcX += 16;
        }
        dstOffset += width * 16;
    }
}

// 0x8019A8FC
void gcTexture::Swizzle16(unsigned char* bits, int width, int height) {}

// NONMATCHING: GC backend; regalloc plus address association (target recomputes buffer + (x + row*width) per row)
// 0x8019A900
void gcTexture::Swizzle8(unsigned char* bits, int width, int height) {
    unsigned char* buffer = lbl_8029BE64;
    for (int y = 0; y < height; y += 4) {
        memcpy(buffer, bits + y * width, width * 4);
        int dstOffset = y * width;
        for (int x = 0; x < width; x += 8) {
            unsigned char* dst = bits + dstOffset;
            dstOffset += 32;
            for (int row = 0; row < 4; row++) {
                unsigned char* src = buffer + x + row * width;
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst[5] = src[5];
                dst[6] = src[6];
                dst[7] = src[7];
                dst += 8;
            }
        }
    }
}

// NONMATCHING: GC backend; regalloc plus the 8 row pointers (target hoists buffer + k*rowBytes and indexes them by the tile offset)
// 0x8019AABC
void gcTexture::Swizzle4(unsigned char* bits, int width, int height) {
    int rowBytes = width / 2;
    int size = (height * width) / 2;
    unsigned char* buffer = lbl_8029BE64;
    for (int i = 0; i < size; i++) {
        char* p = (char*)&bits[i];
        *p = (char)(((*p >> 4) & 0xF) | ((*p & 0xF) << 4));
    }
    for (int y = 0; y < height; y += 8) {
        memcpy(buffer, bits + y * rowBytes, rowBytes * 8);
        int dstOffset = y * rowBytes;
        int srcOffset = 0;
        for (int x = 0; x < width; x += 8) {
            unsigned int* dst = (unsigned int*)(bits + dstOffset);
            dstOffset += 32;
            for (int row = 0; row < 8; row++) {
                dst[row] = *(unsigned int*)(buffer + srcOffset + row * rowBytes);
            }
            srcOffset += 4;
        }
    }
}

// NONMATCHING: GC backend, regalloc/scheduling only (+ frame)
// 0x8019AD1C
void gcTexture::SwizzleCMPR(unsigned char* bits, int width, int height) {
    int size = (m_bpp * (width * height)) / 8;
    for (int i = 0; i < size; i += 8) {
        unsigned char* block = bits + i;
        unsigned char c0 = block[0];
        unsigned char c1 = block[1];
        block[1] = c0;
        block[0] = c1;
        unsigned char c3 = block[3];
        unsigned char c2 = block[2];
        block[3] = c2;
        block[2] = c3;
        char* index = (char*)(bits + (i + 4));
        for (int j = 0; j < 4; j++) {
            index[j] = (char)(((index[j] >> 6) & 0x3) | ((index[j] >> 2) & 0xC) |
                              ((index[j] << 2) & 0x30) | ((index[j] << 6) & 0xC0));
        }
    }
    int rowBytes = (width * m_bpp) / 8;
    unsigned char* buffer = lbl_8029BE64;
    unsigned char* lower = buffer + rowBytes * 4;
    for (int y = 0; y < height; y += 8) {
        memcpy(buffer, bits + y * rowBytes, rowBytes * 8);
        int dstOffset = y * rowBytes;
        int srcOffset = 0;
        for (int x = 0; x < width; x += 8) {
            memcpy(bits + dstOffset, buffer + srcOffset, 8);
            memcpy(bits + (dstOffset + 8), buffer + (srcOffset + 8), 8);
            memcpy(bits + (dstOffset + 16), lower + srcOffset, 8);
            memcpy(bits + (dstOffset + 24), lower + (srcOffset + 8), 8);
            dstOffset += 32;
            srcOffset += 16;
        }
    }
}

// @rename 0x8019AEF4 vf1C__11pddiTextureFv
// @rename 0x8019AEFC vf4C__11pddiTextureFv

// @rename 0x80199F48 __dt__11pddiTextureFv
// @rename 0x8019AF00 __sinit_gcTexture_cpp
// @rename 0x8019AF58 __ct__12pddiLockInfoFv
