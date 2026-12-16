// UNIT-NOTE: the tTextureFont TU: .text 0x8015FC48-0x80161C50 (ending with the weak
// tTextureFont::GetColour/GetShader/SetSpacing 0x80161C34-0x80161C50), .data 0x802513B8-0x802515F0,
// .sdata2 0x802AB900-0x802AB928 (1.0f, int->float, 1.33f, 0.0f, uint->float, 2.0f).
#define PURE3D_TCHUNKFILE_IMPL
#define PURE3D_TFONT_INLINE_DTOR
#include "pure3d/tTextureFont.h"
#include "pure3d/tTexture.h"
#include "pure3d/tShader.h"
#include "pure3d/tGlyphArray.h"
#include "pure3d/tImageHandler.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tMatrixStack.h"

#include "pure3d/tColour.h"
#include "pddi/pddiTexture.h"
#include "pddi/pddiShader.h"
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiPrimStream.h"

// TODO(header): tFont TU helpers (pure3d/tFont.cpp has its own copies; names are guesses)
#include "pure3d/utility.h"

#ifndef PURE3D_TBITMAPGLYPHRETRIEVER_TODO
#define PURE3D_TBITMAPGLYPHRETRIEVER_TODO
// vtable 0x8024E4E8: renders glyph i of a font into an image (the font-image packer uses it).
class tBitmapGlyphRetriever {
public:
    tBitmapGlyphRetriever();          // 0x801493FC
    virtual ~tBitmapGlyphRetriever(); // 0x80149424
    virtual bool RenderGlyph(int index, tImage* image, int x, int y) = 0; // 0x0C

    int m_minWidth;        // 0x4
    int m_maxWidth;        // 0x8
    int m_height;          // 0xC
    int* m_widths;         // 0x10
    tGlyphArray* m_glyphs; // 0x14
};
#endif
struct tFontInfo;
class tGlyphPacker {
public:
    tGlyphPacker(tFontInfo* font, int spacing); // 0x80149470
    ~tGlyphPacker();                            // 0x80149584
    bool IsDone();                                             // 0x801495D8
    void Pack(tImage* image, void* texture, int x, bool pow2); // 0x801495F8
    void GetSize(int* width, int* height, int reqWidth, int reqHeight, bool pow2); // 0x8014987C

    int m_next;
    int m_spacing;
    bool* m_placed;
    tFontInfo* m_font;
};
// end TODO(header)



inline bool IsPow2(int x) {
    return (x & (x - 1)) == 0;
}

// Renders the glyphs of a texture font's image (to pack them into textures).
// vtable 0x802514D4, size 0x1C
class tTextureGlyphRetriever : public tBitmapGlyphRetriever {
public:
    tTextureGlyphRetriever(tTextureGlyphArray* glyphs); // 0x80161134
    virtual ~tTextureGlyphRetriever();                   // 0x80161280
    virtual bool RenderGlyph(int index, tImage* image, int x, int y); // 0x80161324

    void SetImage(tImage* image) {
        if (image) {
            image->AddRef();
        }
        if (m_image) {
            m_image->Release();
        }
        m_image = image;
    }

    tImage* m_image; // 0x18
};

inline tTextureGlyph* tTextureFont::FindGlyph(unsigned short code) {
    tTextureGlyph* glyph = (tTextureGlyph*)m_glyphs->FindGlyph(code);
    if (!glyph) {
        glyph = m_default;
    }
    return glyph;
}

// TODO(header): p3d::stack (the modelview matrix stack of the current context)
inline tMatrixStack* p3dStack() { return p3dContext()->GetMatrixStack(0); }
// end TODO(header)

// 0x8015FC48
tTextureFont::tTextureFont(tTexture** textures, int numTextures, tTextureGlyphArray* glyphs, int type,
                           tShader* shader, int sizeX, int sizeY, float height) {
    m_type = type;
    m_spacing = 1.0f;
    m_glyphs = glyphs;
    m_textures = textures;
    m_numTextures = numTextures;
    for (int i = 0; i < m_numTextures; i++) {
        m_textures[i]->AddRef();
    }
    m_glyphs->AddRef();
    m_default = (tTextureGlyph*)m_glyphs->GetGlyph(0);
    m_height = height;
    m_sizeX = sizeX;
    m_sizeY = sizeY;
    m_shader = shader ? shader : new tShader;
    m_shader->AddRef();
    if (!shader) {
        m_shader->SetInt('TIL', 0);
        m_shader->SetInt('DMLB', 1);
        m_shader->SetInt('DMIF', 1);
        m_shader->SetInt('TSTA', 1);
    }
    m_colour.c = 0xFFFFFFFF;
}

// NONMATCHING: register allocation only (target keeps this in r26 and the release loop in r28-r31)
// 0x8015FE58
tTextureFont::~tTextureFont() {
    for (int i = 0; i < m_numTextures; i++) {
        tRefCounted::Release(m_textures[i]);
    }
    delete[] m_textures;
    tRefCounted::Release(m_shader);
    tRefCounted::Release(m_glyphs);
}

// 0x8015FF40
void tTextureFont::SetDefaultGlyph(unsigned short code) {
    tTextureGlyph* glyph = (tTextureGlyph*)m_glyphs->FindGlyph(code);
    if (glyph) {
        m_default = glyph;
    }
}

// 0x8015FF88
float tTextureFont::GetBaseLine() {
    if (m_type == 1) {
        return m_spacing;
    }
    return m_spacing / m_sizeY / 1.33f;
}

// 0x8015FFB4
float tTextureFont::GetHeight() {
    if (m_type == 1) {
        return m_height + m_spacing;
    }
    return (m_height + m_spacing) / m_sizeY / 1.33f;
}

// 0x8015FFF0
float tTextureFont::GetTextWidth(const char* text) {
    unsigned short buf[0x200];
    fn_801633F0(text, buf, 0x200);
    return GetTextWidth(buf);
}

// 0x80160040
float tTextureFont::GetTextWidth(const unsigned short* text) {
    float width = 0.0f;
    float scale = m_height / m_glyphs->m_height;
    while (*text != 0 && *text != '\n') {
        tTextureGlyph* glyph = FindGlyph(*text);
        switch (m_type) {
        case 0: {
            float advance = scale * (glyph->m_unk10 / m_sizeX);
            width += advance;
            break;
        }
        case 1: {
            float advance = glyph->m_unk10 * scale;
            width += advance;
            break;
        }
        }
        text++;
    }
    return width;
}

// 0x80160118
float tTextureFont::GetTextHeight(const char* text) {
    unsigned short buf[0x200];
    fn_801633F0(text, buf, 0x200);
    return GetTextHeight(buf);
}

// 0x80160168
float tTextureFont::GetTextHeight(const unsigned short* text) {
    float line = GetHeight();
    float height = line;
    while (*text != 0) {
        if (*text == '\n') {
            height += line;
        }
        text++;
    }
    return height;
}

// 0x801601C8
float tTextureFont::GetBlockWidth(const char* text) {
    unsigned short buf[0x200];
    fn_801633F0(text, buf, 0x200);
    return GetBlockWidth(buf);
}

// 0x80160218
float tTextureFont::GetBlockWidth(const unsigned short* text) {
    float widest = 0.0f;
    float width = widest;
    float scale = m_height / m_glyphs->m_height;
    while (*text != 0) {
        if (*text == '\n') {
            widest = width > widest ? width : widest;
            width = 0.0f;
        }
        tTextureGlyph* glyph = FindGlyph(*text);
        switch (m_type) {
        case 0: {
            float advance = scale * (glyph->m_unk10 / m_sizeX);
            width += advance;
            break;
        }
        case 1: {
            float advance = glyph->m_unk10 * scale;
            width += advance;
            break;
        }
        }
        text++;
    }
    return widest > width ? widest : width;
}

// 0x80160328
void tTextureFont::Print(const char* text) {
    unsigned short buf[0x200];
    fn_801633F0(text, buf, 0x200);
    Print(buf);
}

// NONMATCHING: frame size only (target 0x30, ours 0x20; an inline-local slot we do not reproduce)
// 0x80160378
void tTextureFont::Print(const unsigned short* text) {
    float height = GetHeight();
    p3dStack()->Push();
    while (*text != 0) {
        PrintLine(text);
        while (*text != 0 && *text != '\n') {
            text++;
        }
        if (*text == '\n') {
            text++;
        }
        p3dStack()->Translate(0.0f, -height, 0.0f);
    }
    p3dStack()->Pop();
}

// 0x80160488
void tTextureFont::PrintLine(const char* text) {
    unsigned short buf[0x200];
    fn_801633F0(text, buf, 0x200);
    PrintLine(buf);
}

// NONMATCHING: frame size (0xC0 vs 0x70) and one mr/addi swap for the DrawGlyph argument
// 0x801604D8
void tTextureFont::PrintLine(const unsigned short* text) {
    float scale = m_height / m_glyphs->m_height;
    switch (m_type) {
    case 0:
        scale /= m_sizeX;
        break;
    case 1:
        break;
    }
    for (int i = 0; i < m_numTextures; i++) {
        const unsigned short* p = text;
        m_shader->SetTexture('XET', m_textures[i]);
        gcPrimStream* stream =
            p3dContext()->m_renderContext->BeginPrims(m_shader->GetShader(), 0, 0x21, 0);
        float x = 0.0f;
        while (*p != 0 && *p != '\n') {
            tTextureGlyph* glyph = FindGlyph(*p);
            if (glyph->m_texture == (void*)i) {
                float offset = glyph->m_unk14 * scale;
                DrawGlyph(stream, glyph, x + offset);
            }
            float advance = glyph->m_unk10 * scale;
            x += advance;
            p++;
        }
        p3dContext()->m_renderContext->EndPrims(stream);
    }
    m_shader->SetTexture('XET', m_textures[0]);
    gcPrimStream* stream =
        p3dContext()->m_renderContext->BeginPrims(m_shader->GetShader(), 0, 0x21, 0);
    float gap = 0.0f;
    float x = gap;
    do {
        tTextureGlyph* glyph = FindGlyph(*text);
        gap += glyph->m_unk14;
        DrawGap(stream, x, gap);
        float advance = scale * (glyph->m_width + gap);
        x += advance;
        gap = glyph->m_unk18;
        text++;
    } while (*text != 0 && *text != '\n');
    DrawGap(stream, x, gap);
    p3dContext()->m_renderContext->EndPrims(stream);
}

// NONMATCHING: frame size (0x110 vs 0x90) and float register choice / scheduling in the uv setup
// 0x80160794
void tTextureFont::DrawGlyph(gcPrimStream* stream, tTextureGlyph* glyph, float x) {
    float uScale = 1.0f / (float)m_textures[(int)glyph->m_texture]->m_pddi->GetWidth();
    float vScale = 1.0f / (float)m_textures[(int)glyph->m_texture]->m_pddi->GetHeight();
    float height = 0.0f;
    float width = height;
    float texelHeight = m_glyphs->m_height;
    float scale = m_height / texelHeight;
    switch (m_type) {
    case 1:
        height = m_height;
        width = glyph->m_width * scale;
        break;
    case 0:
        height = m_height / m_sizeY / 1.33f;
        width = scale * (glyph->m_width / m_sizeX);
        break;
    }
    float gx = (unsigned int)glyph->m_x;
    float gy = (unsigned int)glyph->m_y;
    float u0 = gx * uScale;
    float u1 = uScale * (gx + glyph->m_width);
    float vBottom = vScale * (gy + texelHeight);
    float vTop = gy * vScale;
    float v0 = 1.0f - vBottom;
    float v1 = 1.0f - vTop;

    stream->Colour(m_colour);
    stream->UV(u0, v0);
    stream->Coord(x, -height, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u0, v1);
    stream->Coord(x, 0.0f, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u1, v1);
    stream->Coord(x + width, 0.0f, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u0, v0);
    stream->Coord(x, -height, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u1, v1);
    stream->Coord(x + width, 0.0f, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u1, v0);
    stream->Coord(x + width, -height, 0.0f);
    stream->Next();
}

// NONMATCHING: frame size (0x110 vs 0x90) and one scheduling swap before the first vertex
// 0x80160C98
void tTextureFont::DrawGap(gcPrimStream* stream, float x, float gap) {
    float uScale = 1.0f / m_textures[0]->m_pddi->GetWidth();
    float vScale = 1.0f / m_textures[0]->m_pddi->GetHeight();
    float height = 0.0f;
    float width = height;
    float texelHeight = m_glyphs->m_height;
    float scale = m_height / texelHeight;
    switch (m_type) {
    case 1:
        height = m_height;
        width = gap * scale;
        break;
    case 0:
        height = m_height / m_sizeY / 1.33f;
        width = scale * (gap / m_sizeX);
        break;
    }
    float vSize = texelHeight * vScale;
    float u = 2.0f * uScale;
    float v = 1.0f - vSize;

    stream->Colour(m_colour);
    stream->UV(0.0f, v);
    stream->Coord(x, -height, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(0.0f, 1.0f);
    stream->Coord(x, 0.0f, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u, 1.0f);
    stream->Coord(x + width, 0.0f, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(0.0f, v);
    stream->Coord(x, -height, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u, 1.0f);
    stream->Coord(x + width, 0.0f, 0.0f);
    stream->Next();

    stream->Colour(m_colour);
    stream->UV(u, v);
    stream->Coord(x + width, -height, 0.0f);
    stream->Next();
}

// 0x80161134
tTextureGlyphRetriever::tTextureGlyphRetriever(tTextureGlyphArray* glyphs) {
    m_image = 0;
    m_glyphs = glyphs;
    m_glyphs->AddRef();
    m_height = glyphs->m_height;
    int count = glyphs->m_numGlyphs;
    m_widths = (int*)fn_801634D8(count * 4);
    m_widths[0] = glyphs->GetWidth(0);
    m_minWidth = m_widths[0];
    m_maxWidth = m_widths[0];
    for (int i = 1; i < count; i++) {
        m_widths[i] = glyphs->GetWidth(i);
        m_maxWidth = m_widths[i] > m_maxWidth ? m_widths[i] : m_maxWidth;
        m_minWidth = m_widths[i] < m_minWidth ? m_widths[i] : m_minWidth;
    }
}

// 0x80161280
tTextureGlyphRetriever::~tTextureGlyphRetriever() {
    if (m_widths) {
        fn_80163500(m_widths);
    }
    if (m_image) {
        m_image->Release();
        m_image = 0;
    }
    if (m_glyphs) {
        m_glyphs->Release();
        m_glyphs = 0;
    }
}

// 0x80161324
bool tTextureGlyphRetriever::RenderGlyph(int index, tImage* image, int x, int y) {
    tTextureGlyph* glyph = (tTextureGlyph*)m_glyphs->GetGlyph(index);
    if (glyph) {
        image->Blit(m_image, glyph->m_x, glyph->m_y, m_widths[index], m_height, x, y);
        return true;
    }
    return false;
}

// 0x801613BC
tTextureFontLoader::tTextureFontLoader() : tSimpleChunkHandler(0x3064) {
    m_converter = new tImageConverter;
    m_flag = false;
    m_imageLoader = new tImageLoader;
    m_imageLoader->AddRef();
}

// 0x80161474
tTextureFontLoader::~tTextureFontLoader() {
    m_imageLoader->Release();
    delete m_converter;
}

// NONMATCHING: frame size, register allocation (r19 temp for the new image), and tImage8 is
// allocated with 0x438 bytes (pure3d/tImage.h gives 0x434). Also tName::MakeUID vs fn_80146F38.
// 0x80161524
tEntity* tTextureFontLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    char shaderName[256];
    file->GetPString(name);
    file->GetLong();
    float height = file->GetFloat();
    float glyphHeight = file->GetFloat();
    int type;
    if (file->GetLong() == 1) {
        type = 1;
    } else {
        type = 0;
    }
    int sizeX = file->GetLong();
    int sizeY = file->GetLong();
    int numGlyphs = file->GetLong();
    int spacing = file->GetLong();
    file->GetPString(shaderName);

    tTextureGlyphArray* glyphs = new tTextureGlyphArray;
    glyphs->AddRef();
    glyphs->SetNumGlyphs(numGlyphs);
    if (glyphHeight > 0.0f) {
        glyphs->m_height = glyphHeight;
    }

    tImage* image = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x3510:
            image = m_imageLoader->LoadImage(file, 32);
            break;
        case 0x3065: {
            int count = file->GetLong();
            for (int i = 0; i < count; i++) {
                tTextureGlyph* glyph = (tTextureGlyph*)glyphs->GetGlyph(i);
                glyph->m_x = file->GetLong();
                glyph->m_y = file->GetLong();
                glyph->m_width = file->GetFloat();
                glyph->m_unk10 = file->GetFloat();
                glyph->m_unk14 = file->GetFloat();
                glyph->m_unk18 = file->GetFloat();
                glyph->m_code = file->GetLong();
                glyph->m_texture = 0;
            }
            break;
        }
        }
        file->EndChunk();
    }

    tTextureFont* font = 0;
    if (image) {
        image->AddRef();
        tTexture** textures = new tTexture*[32];
        int numTextures = 0;
        int maxSize = p3dContext()->m_renderContext->GetMaxTextureDimension();
        if (IsPow2(image->m_width) && IsPow2(image->m_height) && image->m_width <= maxSize &&
            image->m_height <= maxSize) {
            numTextures = 1;
            textures[0] = m_converter->ImageToTexture(image);
            textures[0]->AddRef();
        } else {
            tTextureGlyphRetriever retriever(glyphs);
            retriever.SetImage(image);
            tGlyphPacker packer((tFontInfo*)&retriever, spacing);
            tImage* page;
            if (image->m_bpp == 32) {
                tImage32* page32 = new (0) tImage32;
                page = page32;
            } else {
                tImage8* src = (tImage8*)image;
                tImage8* page8 = new (0) tImage8;
                page8->SetPalette(src->GetPalette(), src->GetNumColours());
                page8->SetNumColours(src->GetNumColours());
                page = page8;
            }
            page->AddRef();
            tTexture** next = textures;
            page->m_unk2C = image->m_unk2C;
            while (!packer.IsDone()) {
                int w;
                int h;
                packer.GetSize(&w, &h, maxSize, maxSize, true);
                page->Create(w, h);
                page->Fill(0);
                packer.Pack(page, (void*)numTextures, 2, true);
                *next = m_converter->ImageToTexture(page);
                numTextures++;
                (*next)->AddRef();
                next++;
            }
            page->Release();
        }
        font = new tTextureFont(textures, numTextures, glyphs, type, store->Find<tShader>(shaderName),
                                sizeX, sizeY, height);
        font->SetName(name);
        image->Release();
    }
    glyphs->Release();
    return font;
}

// 0x80161C1C
tImageConverter* tTextureFontLoader::GetConverter() {
    return m_converter;
}

// 0x80161C24
void tTextureFontLoader::SetFlag(bool flag) {
    m_flag = flag;
}

// 0x80161C2C
bool tTextureFontLoader::GetFlag() {
    return m_flag;
}

// @rename 0x80161C34 GetColour__12tTextureFontFv
// @rename 0x80161C40 GetShader__12tTextureFontFv
// @rename 0x80161C48 SetSpacing__12tTextureFontFf
