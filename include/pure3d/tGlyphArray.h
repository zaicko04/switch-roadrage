#ifndef PURE3D_TGLYPHARRAY_H
#define PURE3D_TGLYPHARRAY_H

// pure3d glyph tables of a font: tGlyphArray (abstract, sorted by character code) with the
// bitmap-font tImageGlyphArray and the texture-font tTextureGlyphArray.
// The glypharray TU is .text 0x80149D48-0x8014A474 (provisional unit pure3d/tImageGlyphArray.cpp),
// .data 0x8024E4F8-0x8024E5D0 (vtables tTextureGlyphArray 0x8024E544, tImageGlyphArray 0x8024E58C,
// tGlyphArray 0x8024E5AC), .sdata2 0x802AB888 (0.0f).
//
// pure3d/tImageFont.h carries an older TODO(header) copy of tImageGlyphArray under the guard
// PURE3D_TIMAGEGLYPHARRAY_TODO (same layout); whichever comes first wins.
#include "pure3d/tRefCounted.h"

// One glyph; every glyph type starts with its character code.
struct tGlyph {
    unsigned short m_code; // 0x0
};

// vtable 0x8024E5AC, size 0x18
class tGlyphArray : public tRefCounted {
public:
    enum Type { TYPE_NONE, TYPE_IMAGE, TYPE_TEXTURE };

    tGlyphArray() {
        m_numGlyphs = 0;
        m_type = TYPE_NONE;
    }
    virtual ~tGlyphArray();                                     // 0x80149D48
    virtual void SetNumGlyphs(int count) = 0;                   // 0x0C
    virtual void Init(unsigned short* codes, int count) = 0;    // 0x10
    virtual bool SetGlyph(int i, tGlyph* glyph) = 0;            // 0x14
    virtual tGlyph* GetGlyph(int i) = 0;                        // 0x18
    virtual tGlyph* FindGlyph(unsigned short code);             // 0x1C 0x80149DAC

    int m_type;      // 0x8 Type
    int m_numGlyphs; // 0xC
    union {
        int m_unk10;    // 0x10 cell height (tImageGlyphArray)
        float m_height; // 0x10 glyph height in texels (tTextureGlyphArray)
    };
};

#ifndef PURE3D_TIMAGEGLYPHARRAY_TODO
#define PURE3D_TIMAGEGLYPHARRAY_TODO
// A glyph of a bitmap font: its cell in the font image. size 0x1C
struct tImageGlyph {
    unsigned short m_unk0; // 0x0 character code
    int m_unk4;            // 0x4 x
    int m_unk8;            // 0x8 y
    int m_unkC;            // 0xC width
    int m_unk10;           // 0x10
    int m_unk14;           // 0x14
    int m_unk18;           // 0x18
};

// vtable 0x8024E58C, size 0x18
class tImageGlyphArray : public tGlyphArray {
public:
    tImageGlyphArray(); // 0x80149EFC
    virtual ~tImageGlyphArray();                             // 0x80149F5C
    virtual void SetNumGlyphs(int count);                    // 0x80149FE4
    virtual void Init(unsigned short* codes, int count);     // 0x8014A038
    virtual bool SetGlyph(int i, tGlyph* glyph);             // 0x8014A100
    virtual tGlyph* GetGlyph(int i);                         // 0x8014A160

    int GetWidth(int i); // 0x8014A184

    tImageGlyph* m_glyphs; // 0x14
};
#endif

// A glyph of a texture font: its rectangle in a texture. size 0x20
struct tTextureGlyph {
    unsigned short m_code; // 0x0
    int m_x;               // 0x4
    int m_y;               // 0x8
    float m_width;         // 0xC
    float m_unk10;         // 0x10
    float m_unk14;         // 0x14
    float m_unk18;         // 0x18
    void* m_texture;       // 0x1C
};

// vtable 0x8024E544, size 0x18
class tTextureGlyphArray : public tGlyphArray {
public:
    tTextureGlyphArray(); // 0x8014A1AC
    virtual ~tTextureGlyphArray();                           // 0x8014A20C
    virtual void SetNumGlyphs(int count);                    // 0x8014A294
    virtual void Init(unsigned short* codes, int count);     // 0x8014A2E8
    virtual bool SetGlyph(int i, tGlyph* glyph);             // 0x8014A3C0
    virtual tGlyph* GetGlyph(int i);                         // 0x8014A428

    float GetWidth(int i); // 0x8014A44C

    tTextureGlyph* m_glyphs; // 0x14
};

#endif
