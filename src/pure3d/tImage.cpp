// UNIT-NOTE: the image TU (tImage, tImage8, tImage32, tImageLoader, then the weak inlines
// tImage32::vf18, tImage8::SetNumColours, tImage8::vf18): .text 0x8014B9E4-0x8014CCE0, .data
// 0x8024E890-0x8024EA60.
#include "pure3d/tImage.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tImageHandler.h"

extern "C" void* memcpy(void* dst, const void* src, size_t n);
extern "C" void* memset(void* dst, int c, size_t n);

// 0x8014B9E4
tImage::~tImage() {
    Free(m_data);
}

// 0x8014BA54
void* tImage::operator new(size_t size, int alloc) {
    void* p;
    if (alloc == 0) {
        p = fn_801634D8(size);
    } else {
        p = ::operator new[](size);
    }
    ((tImage*)p)->m_newArray = alloc == 1;
    return p;
}

// 0x8014BA9C
void tImage::operator delete(void* p) {
    if (((tImage*)p)->m_newArray) {
        ::operator delete[](p);
    } else {
        fn_80163500(p);
    }
}

// 0x8014BAD0
void tImage::Free(void* p) {
    if (m_newArray) {
        delete[] (char*)p;
    } else {
        fn_80163500(p);
    }
}

// ---------------------------------------------------------------------------------------------
// tImage8

// 0x8014BB0C
tImage8::tImage8() {
    m_bpp = 8;
    memset(m_palette, 0xFF000000, sizeof(m_palette));
    m_numColours = 256;
}

// 0x8014BBA0
int tImage8::GetNumColours() {
    return m_numColours;
}

// 0x8014BBA8
tImage8::~tImage8() {}

// 0x8014BC50
void tImage8::SetIndex(int x, int y, int index) {
    unsigned char* data = (unsigned char*)m_data;
    data[x + m_width * y] = index;
}

// 0x8014BC68
unsigned int tImage8::GetIndex(int x, int y) {
    unsigned char* data = (unsigned char*)m_data;
    return data[x + m_width * y];
}

// 0x8014BC80
void tImage8::Create(int width, int height, void* data) {
    Create(width, height);
    memcpy(m_data, data, width * height);
}

// 0x8014BCEC
void tImage8::Create(int width, int height) {
    m_width = width;
    m_height = height;
    Free(m_data);
    m_data = Alloc(m_width * m_height);
}

// NONMATCHING: regalloc only, the new buffer and copyHeight swap r28/r27 (99.3%)
// 0x8014BD60
void tImage8::Resize(int width, int height) {
    unsigned char* data;
    int bytes = 1;
    int copyWidth = m_width < width ? m_width : width;
    int copyHeight = m_height < height ? m_height : height;
    if (m_newArray) {
        data = new unsigned char[width * height];
    } else {
        data = (unsigned char*)fn_801634D8(width * height);
    }
    memset(data, 0, height * (bytes * width));
    if (m_data) {
        unsigned char* dst = data;
        unsigned char* src = (unsigned char*)m_data;
        for (int y = 0; y < copyHeight; y++) {
            memcpy(dst, src, copyWidth);
            dst += width;
            src += m_width;
        }
        m_width = width;
        m_height = height;
        Free(m_data);
    }
    m_data = data;
}

// 0x8014BE68
unsigned int tImage8::GetPixel(int x, int y) {
    unsigned char* data = (unsigned char*)m_data;
    return m_palette[data[x + m_width * y]];
}

// 0x8014BE8C
void tImage8::SetPixel(int x, int y, unsigned int colour) {
    unsigned char* data = (unsigned char*)m_data;
    data[x + m_width * y] = colour;
}

// 0x8014BEA4
unsigned int* tImage8::GetPalette() {
    return m_palette;
}

// 0x8014BEAC
void tImage8::SetPalette(unsigned int* colours, int n) {
    if (n != 256) {
        memset(m_palette, 0, sizeof(m_palette));
    }
    memcpy(m_palette, colours, n * 4);
}

// 0x8014BF14
void tImage8::SetPaletteEntry(int i, unsigned int colour) {
    m_palette[i] = colour;
}

// 0x8014BF24
unsigned int tImage8::GetPaletteEntry(int i) {
    return m_palette[i];
}

static void fn_8014C570(tImage8* src, unsigned char* dst, int x, int y, int w, int h, int pitch);
static void fn_8014C680(tImage8* src, unsigned char* dst, int x, int y, int w, int h, int pitch,
                        unsigned char key);

// 0x8014BF34
void tImage8::Blit(tImage* src, int sx, int sy, int w, int h, int dx, int dy) {
    if (dx < 0) {
        sx -= dx;
        w += dx;
        dx = 0;
    }
    if (dy < 0) {
        sy -= dy;
        h += dy;
        dy = 0;
    }
    if (dx + w > m_width) {
        w -= dx + w - m_width;
    }
    if (dy + h > m_height) {
        h -= dy + h - m_height;
    }
    if (w < 1 || h < 1) {
        return;
    }
    if (src->m_data && m_data) {
        unsigned char* data = (unsigned char*)m_data;
        unsigned char* dst = &data[m_width * dy + dx];
        if (src->m_useColourKey) {
            fn_8014C680((tImage8*)src, dst, sx, sy, w, h, m_width, src->m_colourKey);
        } else {
            fn_8014C570((tImage8*)src, dst, sx, sy, w, h, m_width);
        }
    }
}

// 0x8014C018
void tImage8::Fill(unsigned int colour) {
    memset(m_data, colour, m_height * m_width);
}

// ---------------------------------------------------------------------------------------------
// tImage32

// 0x8014C048
tImage32::tImage32() {
    m_bpp = 32;
}

// 0x8014C0C0
tImage32::~tImage32() {}

// 0x8014C168
void tImage32::Create(int width, int height, void* data) {
    Create(width, height);
    memcpy(m_data, data, width * height * 4);
}

// 0x8014C1D8
void tImage32::Create(int width, int height) {
    m_width = width;
    m_height = height;
    Free(m_data);
    m_data = Alloc(m_width * m_height * 4);
}

// NONMATCHING: regalloc only, same swap as tImage8::Resize (98.8%)
// 0x8014C250
void tImage32::Resize(int width, int height) {
    int bytes = 4;
    int copyWidth = m_width < width ? m_width : width;
    int copyHeight = m_height < height ? m_height : height;
    unsigned int* data = new unsigned int[width * height];
    memset(data, 0, height * (bytes * width));
    if (m_data) {
        unsigned int* dst = data;
        unsigned int* src = (unsigned int*)m_data;
        for (int y = 0; y < copyHeight; y++) {
            memcpy(dst, src, copyWidth * 4);
            dst += width;
            src += m_width;
        }
        m_width = width;
        m_height = height;
        delete[] (unsigned int*)m_data;
    }
    m_data = data;
}

// 0x8014C330
unsigned int tImage32::GetPixel(int x, int y) {
    return ((unsigned int*)m_data)[x + m_width * y];
}

// 0x8014C34C
void tImage32::SetPixel(int x, int y, unsigned int colour) {
    ((unsigned int*)m_data)[x + m_width * y] = colour;
}

static void fn_8014C508(unsigned int* src, unsigned int* dst, int bytes, int h, int srcPitch,
                        int dstPitch);
static void fn_8014C740(unsigned int* src, unsigned int* dst, int w, int h, int srcPitch,
                        int dstPitch, unsigned int key);
static void fn_8014C7AC(tImage* src, unsigned int* dst, int x, int y, int w, int h, int pitch);
static void fn_8014C83C(tImage* src, unsigned int* dst, int x, int y, int w, int h, int pitch,
                        unsigned int key);

// NONMATCHING: regalloc only, src->m_data and src->m_width swap r12/r31 (99.6%)
// 0x8014C368
void tImage32::Blit(tImage* src, int sx, int sy, int w, int h, int dx, int dy) {
    m_unk2C = src->m_unk2C;
    if (dx < 0) {
        sx -= dx;
        w += dx;
        dx = 0;
    }
    if (dy < 0) {
        sy -= dy;
        h += dy;
        dy = 0;
    }
    if (dx + w > m_width) {
        w -= dx + w - m_width;
    }
    if (dy + h > m_height) {
        h -= dy + h - m_height;
    }
    if (w < 1 || h < 1) {
        return;
    }
    if (src->m_data && m_data) {
        if (src->m_bpp == 32) {
            int srcWidth = src->m_width;
            unsigned int* s = (unsigned int*)src->m_data + (sx + sy * srcWidth);
            unsigned int* d = (unsigned int*)m_data + (dx + m_width * dy);
            if (src->m_useColourKey) {
                fn_8014C740(s, d, w, h, srcWidth, m_width, src->m_colourKey);
            } else {
                fn_8014C508(s, d, w * 4, h, srcWidth * 4, m_width * 4);
            }
        } else {
            unsigned int* d = (unsigned int*)m_data + (dx + m_width * dy);
            if (src->m_useColourKey) {
                fn_8014C83C(src, d, sx, sy, w, h, m_width, src->m_colourKey);
            } else {
                fn_8014C7AC(src, d, sx, sy, w, h, m_width);
            }
        }
    }
}

// 0x8014C4D8
void tImage32::Fill(unsigned int colour) {
    unsigned int* p = (unsigned int*)m_data;
    for (int i = 0; i < m_height * m_width; i++) {
        *p = colour;
        p++;
    }
}

// 0x8014C508
static void fn_8014C508(unsigned int* src, unsigned int* dst, int bytes, int h, int srcPitch,
                        int dstPitch) {
    for (int i = 0; i < h; i++) {
        memcpy(dst, src, bytes);
        src = (unsigned int*)((char*)src + srcPitch);
        dst = (unsigned int*)((char*)dst + dstPitch);
    }
}

// NONMATCHING: frame 0x48 vs 0x58 (16 bytes of inline-local slots in the target); code identical
// 0x8014C570
static void fn_8014C570(tImage8* src, unsigned char* dst, int x, int y, int w, int h, int pitch) {
    int srcPitch = src->m_width;
    unsigned char* s = (unsigned char*)src->m_data;
    s += x + y * srcPitch;
    src->GetPalette();
    for (int j = y; j < y + h; j++) {
        unsigned char* sp = s;
        unsigned char* dp = dst;
        for (int i = x; i < x + w; i++) {
            *dp++ = *sp++;
        }
        s += srcPitch;
        dst += pitch;
    }
}

// NONMATCHING: frame 0x50 vs 0x60 (16 bytes of inline-local slots in the target); code identical
// 0x8014C680
static void fn_8014C680(tImage8* src, unsigned char* dst, int x, int y, int w, int h, int pitch,
                        unsigned char key) {
    int srcPitch = src->m_width;
    unsigned char* s = (unsigned char*)src->m_data;
    s += x + y * srcPitch;
    src->GetPalette();
    int xEnd = x + w;
    int yEnd = y + h;
    for (int j = y; j < yEnd; j++) {
        unsigned char* sp = s;
        unsigned char* dp = dst;
        for (int i = x; i < xEnd; i++) {
            if (*sp != key) {
                *dp = *sp;
            }
            sp++;
            dp++;
        }
        s += srcPitch;
        dst += pitch;
    }
}

// 0x8014C740
static void fn_8014C740(unsigned int* src, unsigned int* dst, int w, int h, int srcPitch,
                        int dstPitch, unsigned int key) {
    for (int j = 0; j < h; j++) {
        unsigned int* s = src;
        unsigned int* d = dst;
        for (int i = 0; i < w; i++) {
            if ((*s & 0xFFFFFF) != key) {
                *d = *s;
            }
            s++;
            d++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
}

// TODO(header): pure3d tColour (accessors with a local, like pddiColour in tBillboardQuad.cpp)
class tPixel {
public:
    tPixel(unsigned int v) : c(v) {}
    tPixel(int r, int g, int b, int a) { c = b | (g << 8) | (r << 16) | (a << 24); }
    int Red() const { int v = (c >> 16) & 0xFF; return v; }
    int Green() const { int v = (c >> 8) & 0xFF; return v; }
    int Blue() const { int v = c & 0xFF; return v; }
    int Alpha() const { int v = c >> 24; return v; }
    unsigned int c;
};
// end TODO(header)

inline unsigned int Pixel(tImage* src, int i, int j) {
    unsigned int c = src->GetPixel(i, j);
    return c;
}

// 0x8014C7AC
static void fn_8014C7AC(tImage* src, unsigned int* dst, int x, int y, int w, int h, int pitch) {
    int xEnd = x + w;
    int yEnd = y + h;
    for (int j = y; j < yEnd; j++) {
        unsigned int* d = dst;
        for (int i = x; i < xEnd; i++) {
            *d = Pixel(src, i, j);
            d++;
        }
        dst += pitch;
    }
}

// NONMATCHING: frame 0xC0 vs 0xF0 (inline tColour temporaries) and the blend is scheduled
// differently; same operations (~92%)
// 0x8014C83C
static void fn_8014C83C(tImage* src, unsigned int* dst, int x, int y, int w, int h, int pitch,
                        unsigned int key) {
    int xEnd = x + w;
    int yEnd = y + h;
    for (int j = y; j < yEnd; j++) {
        unsigned int* d = dst;
        for (int i = x; i < xEnd; i++) {
            tPixel c(Pixel(src, i, j));
            if ((c.c & 0xFFFFFF) != key) {
                int a = c.Alpha();
                if (a == 255) {
                    *d = c.c;
                } else if (a > 0) {
                    tPixel o(*d);
                    int r = o.Red() + ((a * (c.Red() - o.Red())) >> 8);
                    int na = a + o.Alpha();
                    int g = o.Green() + ((a * (c.Green() - o.Green())) >> 8);
                    int b = o.Blue() + ((a * (c.Blue() - o.Blue())) >> 8);
                    *d = tPixel(r, g, b, na > 255 ? 255 : na).c;
                }
            }
            d++;
        }
        dst += pitch;
    }
}

// ---------------------------------------------------------------------------------------------
// tImageLoader

// 0x8014C97C
tImageLoader::tImageLoader() : tSimpleChunkHandler(0x3510) {
    m_bpp = 32;
    m_builder = new tImageFactory;
}

// 0x8014CA04
tImageLoader::~tImageLoader() {
    delete m_builder;
}

// 0x8014CA98
tEntity* tImageLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    return LoadImage(file, m_bpp);
}

// NONMATCHING: stack layout only (frame 0x1e8 vs 0x1e0; both name buffers sit 0x10 higher in the target)
// 0x8014CABC
tImage* tImageLoader::LoadImage(tChunkFile* file, int bpp) {
    tImage* image = 0;
    char name[0x88];
    char fileName[0x118];
    file->GetPString(name);
    file->GetLong();
    file->GetLong();
    file->GetLong();
    int unk = file->GetLong();
    file->GetLong();
    bool alpha = file->GetLong() == 1;
    int format = file->GetLong();
    m_builder->m_bpp = unk;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x3511: {
            file->GetLong();
            tFile* stream = file->GetFile();
            image = m_builder->fn_8014F204(stream, name, format);
            file->EndInset(stream);
            break;
        }
        case 0x3512:
            file->GetPString(fileName);
            image = m_builder->fn_8014F0DC(fileName, name);
            break;
        }
        file->EndChunk();
    }
    if (image) {
        image->m_unk2C = alpha;
    }
    return image;
}

// @rename 0x8014BBA0 GetNumColours__7tImage8Fv
// @rename 0x8014BBA8 __dt__7tImage8Fv
// @rename 0x8014BC50 SetIndex__7tImage8Fiii
// @rename 0x8014BC68 GetIndex__7tImage8Fii
// @rename 0x8014BC80 Create__7tImage8FiiPv
// @rename 0x8014BCEC Create__7tImage8Fii
// @rename 0x8014BD60 Resize__7tImage8Fii
// @rename 0x8014BE68 GetPixel__7tImage8Fii
// @rename 0x8014BE8C SetPixel__7tImage8FiiUi
// @rename 0x8014BEA4 GetPalette__7tImage8Fv
// @rename 0x8014BEAC SetPalette__7tImage8FPUii
// @rename 0x8014BF14 SetPaletteEntry__7tImage8FiUi
// @rename 0x8014BF24 GetPaletteEntry__7tImage8Fi
// @rename 0x8014BF34 Blit__7tImage8FP6tImageiiiiii
// @rename 0x8014C018 Fill__7tImage8FUi
// @rename 0x8014C570 fn_8014C570__FP7tImage8PUciiiii
// @rename 0x8014C680 fn_8014C680__FP7tImage8PUciiiiiUc
// @rename 0x8014C048 __ct__8tImage32Fv
// @rename 0x8014C0C0 __dt__8tImage32Fv
// @rename 0x8014C168 Create__8tImage32FiiPv
// @rename 0x8014C1D8 Create__8tImage32Fii
// @rename 0x8014C250 Resize__8tImage32Fii
// @rename 0x8014C330 GetPixel__8tImage32Fii
// @rename 0x8014C34C SetPixel__8tImage32FiiUi
// @rename 0x8014C368 Blit__8tImage32FP6tImageiiiiii
// @rename 0x8014C4D8 Fill__8tImage32FUi
// @rename 0x8014C508 fn_8014C508__FPUiPUiiiii
// @rename 0x8014C740 fn_8014C740__FPUiPUiiiiiUi
// @rename 0x8014C7AC fn_8014C7AC__FP6tImagePUiiiiii
// @rename 0x8014C83C fn_8014C83C__FP6tImagePUiiiiiiUi
// @rename 0x8014C97C __ct__12tImageLoaderFv
// @rename 0x8014CA04 __dt__12tImageLoaderFv
// @rename 0x8014CA98 LoadObject__12tImageLoaderFP10tChunkFileP12tEntityStore
// @rename 0x8014CABC LoadImage__12tImageLoaderFP10tChunkFilei
// @rename 0x8014CCC8 vf18__8tImage32Fv
// @rename 0x8014CCD0 SetNumColours__7tImage8Fi
// @rename 0x8014CCD8 vf18__7tImage8Fv
