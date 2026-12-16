// UNIT-NOTE: the tTypeFace TU (FreeType-backed fonts): .text 0x80161C50-0x801633CC (two static
// helpers, ~tFreeTypeHandle, tTypeFaceHandler::CheckExtension/LoadObject, tFreeTypeGlyphRetriever
// 0x80161E48-0x801624E8, tTypeFace 0x801624E8-0x801630B8, the FreeType stream and memory hooks,
// then the tTypeFaceHandler dtor 0x80163358), .data 0x802515F0-0x80251748 (vtables tTypeFace
// 0x80251658, tFreeTypeGlyphRetriever 0x802516A0, tTypeFaceHandler 0x802516F4, tFreeTypeHandle
// 0x80251738), .sdata "ttf" 0x802A5E10, .sdata2 1.0f 0x802AB928, .bss 0x8029B9FC (0x14 bytes).
#define RMT_VECTOR_ASSIGN
#include "pure3d/tTypeFace.h"
#include "pure3d/tImage.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tShader.h"
#include "pure3d/tContext.h"
#include "pure3d/tImageConverter.h"

// No pure3d TU uses fused multiply-add (no fmadds anywhere in the pure3d asm).
#pragma fp_contract off

extern "C" unsigned long strlen(const char* s);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" int fn_800FCC18(int x); // abs
extern "C" void fn_800FF7DC(void* base, int count, int size, int (*cmp)(const void*, const void*)); // qsort

// TODO(header): FreeType functions (the structs are in pure3d/tTypeFace.h)
extern "C" unsigned int fn_801A5B5C(FT_FaceRec* face, unsigned long code);         // FT_Get_Char_Index
extern "C" int fn_801A5914(FT_FaceRec* face, unsigned int index, int flags, int render); // load (+render)
extern "C" void fn_801A6938(void* library);                                   // FT_Done_FreeType
extern "C" int fn_801A5104(void* library, FT_Open_Args* args, long index, FT_FaceRec** face); // FT_Open_Face
extern "C" int fn_801A55D8(FT_FaceRec* face, unsigned int width, unsigned int height); // FT_Set_Pixel_Sizes
extern "C" int fn_801A5870(FT_FaceRec* face, unsigned long code, int flags);    // FT_Load_Char
// end TODO(header)

// TODO(header): tRefCounted's release-and-clear helper (pure3d/tRefCounted.h has no template)
#ifndef PURE3D_RELEASEREF_TODO
#define PURE3D_RELEASEREF_TODO
template <class T>
inline void ReleaseRef(T*& object) {
    if (object) {
        object->Release();
        object = 0;
    }
}
#endif
// end TODO(header)

// TODO(header): tImage8::SetIndex takes the index as an int (pure3d/tImage.h: unsigned char; the
// caller below does not truncate it)
class tImage8T {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void SetIndex(int x, int y, int index); // 0x44
};
inline void SetImageIndex(tImage8* image, int x, int y, int index) {
    ((tImage8T*)image)->SetIndex(x, y, index);
}
// end TODO(header)

#include "pddi/pddiShader.h"
#include "pddi/pddiRenderContext.h"

// TODO(header): tColour channel accessors (tFont.h's stand-in has only the packed word)
inline int ColourRed(const tColour& c) { return (c.c >> 16) & 0xFF; }
inline int ColourGreen(const tColour& c) { return (c.c >> 8) & 0xFF; }
inline int ColourBlue(const tColour& c) { return c.c & 0xFF; }
inline int ColourAlpha(const tColour& c) { return c.c >> 24; }
// end TODO(header)

// TODO(header): the pure3d utility TU's functions (0x801633CC-0x80163530)
#include "pure3d/utility.h"
// end TODO(header)

// TODO(header): tFont.cpp's glyph helpers (tFontInfo, tGlyphPacker; tBitmapGlyphRetriever is in
// pure3d/tTypeFace.h)
struct tFontInfo;
class tGlyphPacker {
public:
    tGlyphPacker(tFontInfo* font, int spacing); // 0x80149470
    ~tGlyphPacker();                            // 0x80149584
    bool IsDone();                              // 0x801495D8
    void Pack(tImage* image, void* texture, int x, bool pow2);                     // 0x801495F8
    void GetSize(int* width, int* height, int reqWidth, int reqHeight, bool pow2); // 0x8014987C

    int m_next;        // 0x0
    int m_spacing;     // 0x4
    bool* m_placed;    // 0x8
    tFontInfo* m_font; // 0xC
};
// end TODO(header)

// TODO(header): tTextureFont (ctor 0x8015FC48; vtable 0x80251524)
#ifndef PURE3D_TTEXTUREFONT_H
class tTexture;
class tTextureFont : public tFont {
public:
    tTextureFont(tTexture** textures, int numTextures, tTextureGlyphArray* glyphs, int unk10,
                 tShader* shader, int width, int height, float scale);
    virtual ~tTextureFont();
    virtual float GetHeight();
    virtual float GetTextWidth(const unsigned short* text);
    virtual float GetTextWidth(const char* text);
    virtual float GetTextHeight(const unsigned short* text);
    virtual float GetTextHeight(const char* text);
    virtual float GetBlockWidth(const unsigned short* text);
    virtual float GetBlockWidth(const char* text);
    virtual void Print(const char* text);
    virtual void Print(const unsigned short* text);
    virtual void PrintLine(const unsigned short* text);
    virtual void PrintLine(const char* text);
    virtual void SetColour(tColour colour);
    virtual tColour GetColour();
    virtual tShader* GetShader();
    virtual float GetBaseLine();
    virtual void SetSpacing(float spacing);

    unsigned char m_pad10[0x30]; // 0x10, size 0x40
};
#endif
// end TODO(header)

// 0x80161C50
static int CompareNoCase(const char* a, const char* b) {
    while (*a && *b) {
        char ca = *a & ~0x20;
        char cb = *b & ~0x20;
        if (ca > cb) {
            return 1;
        }
        if (ca < cb) {
            return -1;
        }
        a++;
        b++;
    }
    if (*a == *b) {
        return 0;
    }
    if (*a > *b) {
        return 1;
    }
    return -1;
}

// 0x80161CD8
static int CompareCodes(const void* a, const void* b) {
    unsigned short ca = *(const unsigned short*)a;
    unsigned short cb = *(const unsigned short*)b;
    if (ca < cb) {
        return -1;
    }
    if (ca > cb) {
        return 1;
    }
    return 0;
}

// NONMATCHING: frame size only (target 0x20, ours 0x18)
// 0x80161D04
tFreeTypeHandle::~tFreeTypeHandle() {
    fn_801A6938(m_library);
}

// 0x80161D70
bool tTypeFaceHandler::CheckExtension(const char* filename) {
    int len = strlen(filename);
    if (len >= 3 && CompareNoCase("ttf", filename + (len - 3)) == 0) {
        return true;
    }
    return false;
}

// 0x80161DCC
int tTypeFaceHandler::LoadObject(tFile* file, tEntityStore* store) {
    tTypeFace* face = new tTypeFace(file, 12, 1.0f);
    store->Store(face);
    return 0;
}

// NONMATCHING: register allocation of the two width loops and an 8-byte larger frame (the
// original probably fills the widths through an inline helper; a template helper was worse)
// 0x80161E48
tFreeTypeGlyphRetriever::tFreeTypeGlyphRetriever(tGlyphArray* glyphs) {
    m_antialias = true;
    m_lowColour = false;
    m_handle = 0;
    m_glyphs = glyphs;
    m_glyphs->AddRef();
    switch (m_glyphs->m_type) {
    case 1: {
        tImageGlyphArray* images = (tImageGlyphArray*)glyphs;
        m_height = glyphs->m_unk10;
        int count = glyphs->m_numGlyphs;
        m_widths = (int*)fn_801634D8(count * 4);
        m_widths[0] = images->GetWidth(0);
        m_minWidth = m_widths[0];
        m_maxWidth = m_widths[0];
        for (int i = 1; i < count; i++) {
            m_widths[i] = images->GetWidth(i);
            m_maxWidth = m_widths[i] > m_maxWidth ? m_widths[i] : m_maxWidth;
            m_minWidth = m_widths[i] < m_minWidth ? m_widths[i] : m_minWidth;
        }
        break;
    }
    case 2: {
        tTextureGlyphArray* textures = (tTextureGlyphArray*)glyphs;
        m_height = glyphs->m_height;
        int count = glyphs->m_numGlyphs;
        m_widths = (int*)fn_801634D8(count * 4);
        m_widths[0] = textures->GetWidth(0);
        m_minWidth = m_widths[0];
        m_maxWidth = m_widths[0];
        for (int i = 1; i < count; i++) {
            m_widths[i] = textures->GetWidth(i);
            m_maxWidth = m_widths[i] > m_maxWidth ? m_widths[i] : m_maxWidth;
            m_minWidth = m_widths[i] < m_minWidth ? m_widths[i] : m_minWidth;
        }
        break;
    }
    }
    m_baseLine = m_height;
    SetLowColour(true);
}

// 0x801620A8
tFreeTypeGlyphRetriever::~tFreeTypeGlyphRetriever() {
    if (m_widths) {
        fn_80163500(m_widths);
    }
    ReleaseRef(m_handle);
    ReleaseRef(m_glyphs);
}

// 0x8016214C
void tFreeTypeGlyphRetriever::SetLowColour(bool low) {
    if (m_lowColour == low) {
        return;
    }
    m_lowColour = low;
    for (int i = 0; i < 256; i++) {
        int j;
        unsigned int mask = 0x80;
        for (j = 7; j >= 0; j--) {
            if (mask & i) {
                m_bits[i][7 - j] = m_lowColour ? 0xF : 0xFF;
            } else {
                m_bits[i][7 - j] = 0;
            }
            mask >>= 1;
        }
    }
}

// NONMATCHING: loop-counter register allocation in the 1-bit branch and one load scheduled
// later (all logic matches)
// 0x801622A4
bool tFreeTypeGlyphRetriever::RenderGlyph(int index, tImage* image, int x, int y) {
    unsigned char* src;
    tImage8* image8;
    tGlyph* glyph;
    FT_GlyphSlotRec* slot;
    glyph = m_glyphs->GetGlyph(index);
    if (!glyph) {
        return false;
    }
    image8 = dynamic_cast<tImage8*>(image);
    unsigned int charIndex = fn_801A5B5C(m_handle->m_face, glyph->m_code);
    if (charIndex) {
        if (fn_801A5914(m_handle->m_face, charIndex, 0, m_antialias ? 1 : 0) == 0) {
            slot = m_handle->m_face->glyph;
            src = slot->bitmap_buffer;
            if (slot->horiBearingY > 0) {
                int top = slot->horiBearingY >> 6;
                if (top < m_baseLine) {
                    y += m_baseLine - top;
                }
            } else {
                y += m_baseLine;
            }
            if (m_antialias) {
                int width = slot->bitmap_pitch;
                int rows = slot->bitmap_rows;
                for (int row = 0; row < rows; row++) {
                    for (int col = 0; col < width; col++) {
                        if (*src) {
                            SetImageIndex(image8, col + x, row + y, m_lowColour ? *src >> 3 : *src << 1);
                        }
                        src++;
                    }
                }
            } else {
//PERM{
                int bit;
                int row;
                int height;
                int width;
                int col;
//}PERM
                width = slot->width >> 6;
                height = slot->height >> 6;
                for (row = 0; row < height; row++) {
                    bit = 0;
                    for (col = 0; col < width; col++) {
                        if (bit == 8) {
                            bit = 0;
                            src++;
                        }
                        SetImageIndex(image8, col + x, row + y, m_bits[*src][bit]);
                        bit++;
                    }
                    src++;
                }
            }
            fn_80163500(m_handle->m_face->glyph->bitmap_buffer);
            m_handle->m_face->glyph->bitmap_buffer = 0;
            return true;
        }
    }
    return false;
}

// 0x801624E8
tTypeFace::tTypeFace(tFile* file, int size, float scale) {
    m_height = 0;
    m_baseline = 0;
    m_colour1.c = 0xFFFFFFFF;
    m_colour0.c = 0x00FFFFFF;
    m_chars = 0;
    m_numChars = 0;
    m_shader = 0;
    tFreeTypeHandle* handle = new tFreeTypeHandle(file);
    m_handle = handle;
    m_handle->AddRef();
    SetName(file->m_name);
    SetSize(size, scale);
    SetShader(new tShader);
    m_shader->SetInt('DMLB', 1);
    m_shader->SetInt('DMIF', 1);
    m_shader->SetInt('TIL', 0);
    m_shader->SetInt('TSTA', 1);
    SetCharacters(" `~!@#$%^&*()_-+=|\\{}[]';\":/?.>,<1234567890qwertyuiopasdfghjklzxcvbnmQWERTYUIOPASDFGHJKLZXCVBNM");
}

// 0x801626C0
tTypeFace::~tTypeFace() {
    if (m_chars) {
        delete[] m_chars;
    }
    if (m_shader) {
        m_shader->Release();
        m_shader = 0;
    }
    if (m_handle) {
        m_handle->Release();
        m_handle = 0;
    }
}

// 0x80162764
void tTypeFace::SetSize(int size, float scale) {
    FT_Open_Args args;
    args.flags = 0;
    args.memory_base = 0;
    args.memory_size = 0;
    args.stream = &m_handle->m_stream;
    args.driver = 0;
    int error = fn_801A5104(m_handle->m_library, &args, 0, &m_handle->m_face);
    int pixels = (int)(size * scale);
    fn_801A55D8(m_handle->m_face, pixels, pixels);
    FT_Size_Metrics& metrics = m_handle->m_face->size->metrics;
    int height = (metrics.ascender + metrics.descender) / 64;
    m_height = pixels > height ? pixels : height;
    m_baseline = m_handle->m_face->size->metrics.ascender / 64;
}

// 0x80162868
void tTypeFace::SetCharacters(const char* chars) {
    if (chars) {
        if (m_chars) {
            delete[] m_chars;
        }
        int len = strlen(chars) + 1;
        m_chars = new unsigned short[len];
        m_numChars = fn_801633F0(chars, m_chars, len);
        fn_800FF7DC(m_chars, m_numChars, 2, CompareCodes);
    }
}

// 0x801628FC
void tTypeFace::SetCharacters(const unsigned short* chars) {
    if (chars) {
        if (m_chars) {
            delete[] m_chars;
        }
        m_numChars = fn_801633CC(chars);
        m_chars = new unsigned short[m_numChars + 1];
        memcpy(m_chars, chars, m_numChars * 2);
        fn_800FF7DC(m_chars, m_numChars, 2, CompareCodes);
    }
}

// TODO(header): tRefCounted's assign helper (pure3d/tRefCounted.h has no template). Taking the
// source by const reference gives the original's 8-byte frame slot.
template <class T>
inline void TypeFaceAssign(T*& dst, T* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}
// end TODO(header)

// 0x80162990
void tTypeFace::SetShader(tShader* shader) {
    TypeFaceAssign(m_shader, shader);
}

// NONMATCHING: ~80%. The palette loop's float conversions are scheduled differently and the
// register allocation differs (this in r25 vs r27); the frame is 0x40 bytes short; after the
// tImage8 ctor we copy r3 back into the image register (the original does not). The rest
// (glyph metrics, packer loop, font construction, retriever dtor) has the right shape.
// 0x801629E8
tTextureFont* tTypeFace::CreateTextureFont(const char* name, int unk10, int scale, int spacing,
                                           bool antiAlias, bool lowColour) {
    tImage8* image = new (0) tImage8;
    image->AddRef();
    int maxSize = p3dContext()->GetRenderContext()->GetMaxTextureDimension();
    int numColours;
    if (lowColour) {
        numColours = 16;
    } else {
        numColours = 256;
    }
    image->m_unk2C = true;
    image->SetNumColours(numColours);
    for (int i = 0; i < numColours; i++) {
        float t = (float)i / (float)(numColours - 1);
        int g = (int)((float)ColourGreen(m_colour0) + t * ((float)ColourGreen(m_colour1) - (float)ColourGreen(m_colour0)));
        int b = (int)((float)ColourBlue(m_colour0) + t * ((float)ColourBlue(m_colour1) - (float)ColourBlue(m_colour0)));
        int r = (int)((float)ColourRed(m_colour0) + t * ((float)ColourRed(m_colour1) - (float)ColourRed(m_colour0)));
        int a = (int)((float)ColourAlpha(m_colour0) + t * ((float)ColourAlpha(m_colour1) - (float)ColourAlpha(m_colour0)));
        tColour c;
        c.c = b | (g << 8) | (r << 16) | (a << 24);
        image->SetPaletteEntry(i, c.c);
    }

    tTextureGlyphArray* glyphs = new tTextureGlyphArray;
    glyphs->AddRef();
    glyphs->Init(m_chars, m_numChars);
    if ((float)m_height > 0.0f) {
        *(float*)&glyphs->m_unk10 = (float)m_height;
    }
    for (int i = 0; i < m_numChars; i++) {
        if (fn_801A5870(m_handle->m_face, m_chars[i], 0) == 0) {
            tTextureGlyph* glyph = (tTextureGlyph*)glyphs->GetGlyph(i);
            FT_GlyphSlotRec* slot = m_handle->m_face->glyph;
            int width = slot->width >> 6;
            int advance = slot->horiAdvance >> 6;
            int bearing = slot->horiBearingX >> 6;
            int right;
            if (bearing < 0) {
                right = advance - width;
            } else {
                right = advance - width - bearing;
            }
            glyph->m_width = width;
            glyph->m_unk14 = fn_800FCC18(bearing);
            right = right > 0 ? right : 0;
            glyph->m_unk18 = right;
            glyph->m_unk10 = glyph->m_width + glyph->m_unk14 + glyph->m_unk18;
        }
    }

    tTexture** textures = new tTexture*[32];
    int numTextures = 0;
    tFreeTypeGlyphRetriever retriever(glyphs);
    retriever.SetHandle(m_handle);
    retriever.m_antialias = antiAlias;
    retriever.SetLowColour(lowColour);
    retriever.m_baseLine = m_baseline;
    tGlyphPacker packer((tFontInfo*)&retriever, spacing);
    static tImageConverter converter;
    tTexture** texture = textures;
    while (!packer.IsDone()) {
        int width, height;
        packer.GetSize(&width, &height, maxSize, maxSize, true);
        image->Create(width, height);
        image->Fill(0);
        packer.Pack(image, (void*)numTextures, 2, true);
        *texture = converter.ImageToTexture(image);
        numTextures++;
        ((tRefCounted*)*texture++)->AddRef();
    }
    tTextureFont* font = new tTextureFont(textures, numTextures, glyphs, unk10, 0,
                                          p3dContext()->GetDisplay()->GetWidth(),
                                          p3dContext()->GetDisplay()->GetHeight(), scale);
    font->SetName(name);
    for (int i = 0; i < numTextures; i++) {
        ((tRefCounted*)textures[i])->Release();
    }
    image->Release();
    glyphs->Release();
    return font;
}

// The FreeType stream over a tFile.
// 0x801630B8
extern "C" void fn_801630B8(FT_StreamRec* stream) {
    if (*(tFile**)stream->descriptor) {
        (*(tFile**)stream->descriptor)->Release();
        *(tFile**)stream->descriptor = 0;
    }
}

// 0x80163100
extern "C" unsigned long fn_80163100(FT_StreamRec* stream, unsigned long offset,
                                     unsigned char* buffer, unsigned long count) {
    tFile* file = *(tFile**)stream->descriptor;
    file->SetPosition(offset);
    if (count) {
        file->GetData(buffer, count, 1);
    }
    stream->pos = offset;
    return count;
}

// 0x80163180
extern "C" int fn_80163180() { return 0; }

// NONMATCHING: frame 0x20 vs 0x28 (the original reserves 8 more bytes; code otherwise identical)
// 0x80163188
void tFreeTypeHandle::InitStream(tFile** file, FT_StreamRec* stream) {
    (*file)->AddRef();
    stream->size = (*file)->GetSize();
    stream->pos = 0;
    stream->base = 0;
    stream->descriptor = file;
    stream->pathname = (*file)->m_filename;
    stream->close = fn_801630B8;
    stream->read = fn_80163100;
}

// FreeType's memory hooks.
// 0x80163218
extern "C" void* fn_80163218(FT_MemoryRec* memory, long size) {
    if (size) {
        return new char[size];
    }
    return 0;
}

// 0x8016324C
extern "C" void* fn_8016324C(FT_MemoryRec* memory, long curSize, long newSize, void* block) {
    delete[] (char*)block;
    return new char[newSize];
}

// 0x80163284
extern "C" void fn_80163284(FT_MemoryRec* memory, void* block) { delete[] (char*)block; }

// .bss 0x8029B9FC (0x14 bytes)
extern "C" unsigned int lbl_8029B9FC[5];
unsigned int lbl_8029B9FC[5];

// 0x801632A8
extern "C" FT_MemoryRec* fn_801632A8() {
    FT_MemoryRec* m = (FT_MemoryRec*)lbl_8029B9FC;
    if (m) {
        m->user = 0;
        m->alloc = fn_80163218;
        m->realloc = fn_8016324C;
        m->free = fn_80163284;
    }
    return m;
}

// 0x801632E8
extern "C" int fn_801632E8(void** p, unsigned long size) {
    *p = fn_801634D8(size);
    return 0;
}

// 0x80163320
extern "C" void fn_80163320(void** p) {
    fn_80163500(*p);
    *p = 0;
}

// Weak in the original (emitted with the tTypeFaceHandler vtable, whose key function is in the
// tTypeFaceHandler provisional unit); defined out of line here so the code is emitted.
// 0x80163358
tTypeFaceHandler::~tTypeFaceHandler() {}
