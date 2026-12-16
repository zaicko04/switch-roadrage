#ifndef PURE3D_TIMAGEFONT_H
#define PURE3D_TIMAGEFONT_H

// pure3d tImageFont (a bitmap font: one image plus a glyph table) and its chunk loader.
// TU .text 0x8014F88C-0x8014FD2C (provisional units game/TextureBuilder_2.cpp tail,
// pure3d/tChunkHandler_11.cpp, pure3d/tImageFontLoader.cpp), .data 0x8024EEE8-0x8024F008
// (tImageFont::DisplayText strings, tImageFontLoader vtable 0x8024EFA8, tImageFont vtable
// 0x8024EFF8 { dtor }).
#include "pure3d/tImage.h"
#include "pure3d/tChunkFile.h"

// TODO(header): tImageGlyphArray (ctor 0x80149EFC, size 0x18; TU near pure3d/tFont)
#ifndef PURE3D_TIMAGEGLYPHARRAY_TODO
#define PURE3D_TIMAGEGLYPHARRAY_TODO
struct tImageGlyph {
    unsigned short m_unk0; // 0x0
    int m_unk4;   // 0x4
    int m_unk8;   // 0x8
    int m_unkC;   // 0xC
    int m_unk10;  // 0x10
    int m_unk14;  // 0x14
    int m_unk18;  // 0x18
};
class tImageGlyphArray : public tRefCounted {
public:
    tImageGlyphArray(); // 0x80149EFC
    virtual void SetSize(int count);         // 0x0C
    virtual void vf10();
    virtual void vf14();
    virtual tImageGlyph* GetGlyph(int i);    // 0x18

    int m_unk8;  // 0x8
    int m_unkC;  // 0xC
    int m_unk10; // 0x10
    int m_unk14; // 0x14
};
#endif
// end TODO(header)

// vtable 0x8024EFF8, size 0x28
class tImageFont : public tEntity {
public:
    tImageFont(tImage* image, tImageGlyphArray* glyphs)
        : m_unk10(1), m_image(image), m_glyphs(glyphs), m_colour(0xFFFFFF) {
        m_image->AddRef();
        m_glyphs->AddRef();
        m_glyph = m_glyphs->GetGlyph(0);
    }
    virtual ~tImageFont(); // 0x8014F88C

    int m_unk10;                 // 0x10
    tImage* m_image;             // 0x14
    tImageGlyph* m_glyph;        // 0x18
    tImageGlyphArray* m_glyphs;  // 0x1C
    unsigned int m_colour;       // 0x20
    int m_unk24;                 // 0x24
};

// vtable 0x8024EFA8, size 0x1C
class tImageFontLoader : public tSimpleChunkHandler {
public:
    tImageFontLoader();          // 0x8014F920
    virtual ~tImageFontLoader(); // 0x8014F9B0
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8014FA40

    tImageLoader* m_imageLoader; // 0x18
};

#endif
