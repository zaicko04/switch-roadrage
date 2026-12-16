#ifndef PURE3D_TTEXTUREFONT_H
#define PURE3D_TTEXTUREFONT_H

// pure3d tTextureFont: a font whose glyphs are rectangles in one or more textures, its glyph
// retriever (renders the glyphs of a font image into new images when the image cannot be used as a
// texture as it is) and its chunk loader (0x3064).
// The TU is .text 0x8015FC48-0x80161C50 (src/pure3d/tTextureFont.cpp),
// .data 0x802513B8-0x802515F0 (vtables tTextureFontLoader 0x8025145C, tTextureGlyphRetriever
// 0x802514D4, tTextureFont 0x80251524), .sdata2 0x802AB900-0x802AB928.
// Units that include this header define PURE3D_TFONT_INLINE_DTOR (see pure3d/tFont.h).
#include "pure3d/tFont.h"
#include "pure3d/tChunkHandler.h"

class tTexture;
class tTextureGlyphArray;
struct tTextureGlyph;
class tImageLoader;
class tImageConverter;
class gcPrimStream;

// vtable 0x80251524, size 0x40
class tTextureFont : public tFont {
public:
    // type 0: glyph sizes are in texels of a sizeX x sizeY screen (scaled to 640x480 with the
    // 1.33 aspect); type 1: glyph sizes are used as they are.
    tTextureFont(tTexture** textures, int numTextures, tTextureGlyphArray* glyphs, int type,
                 tShader* shader, int sizeX, int sizeY, float height); // 0x8015FC48
    virtual ~tTextureFont();                                           // 0x8015FE58

    void SetDefaultGlyph(unsigned short code); // 0x8015FF40
    // The glyph of a character, or the default glyph (inline).
    tTextureGlyph* FindGlyph(unsigned short code);

    virtual float GetBaseLine();                                 // 0x8015FF88
    virtual float GetHeight();                                   // 0x8015FFB4
    virtual float GetTextWidth(const char* text);                // 0x8015FFF0
    virtual float GetTextWidth(const unsigned short* text);      // 0x80160040
    virtual float GetTextHeight(const char* text);               // 0x80160118
    virtual float GetTextHeight(const unsigned short* text);     // 0x80160168
    virtual float GetBlockWidth(const char* text);               // 0x801601C8
    virtual float GetBlockWidth(const unsigned short* text);     // 0x80160218
    virtual void Print(const char* text);                        // 0x80160328
    virtual void Print(const unsigned short* text);              // 0x80160378
    virtual void PrintLine(const char* text);                    // 0x80160488
    virtual void PrintLine(const unsigned short* text);          // 0x801604D8
    virtual void SetColour(tColour colour) { m_colour = colour; } // weak (first copy 0x800C8258)
    virtual tColour GetColour() { return m_colour; }             // weak 0x80161C34
    virtual tShader* GetShader() { return m_shader; }            // weak 0x80161C40
    virtual void SetSpacing(float spacing) { m_spacing = spacing; } // weak 0x80161C48

    // One glyph quad (two triangles) at x.
    void DrawGlyph(gcPrimStream* stream, tTextureGlyph* glyph, float x); // 0x80160794
    // The quad of the gap before a glyph (a 2-texel strip at the corner of texture 0).
    void DrawGap(gcPrimStream* stream, float x, float width); // 0x80160C98

    int m_type;                  // 0x10 0 or 1
    float m_sizeX;               // 0x14
    float m_sizeY;               // 0x18
    float m_height;              // 0x1C
    float m_spacing;             // 0x20 extra line spacing, 1.0 by default
    tTextureGlyph* m_default;    // 0x24 drawn for characters with no glyph
    tTextureGlyphArray* m_glyphs; // 0x28
    tColour m_colour;            // 0x2C
    int m_numTextures;           // 0x30
    tTexture** m_textures;       // 0x34
    tShader* m_shader;           // 0x38
    int m_unk3C;                 // 0x3C (not touched by this TU)
};

// Chunk loader for texture fonts (0x3064). vtable 0x8025145C, size 0x24
class tTextureFontLoader : public tSimpleChunkHandler {
public:
    tTextureFontLoader();          // 0x801613BC
    virtual ~tTextureFontLoader(); // 0x80161474
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80161524

    tImageConverter* GetConverter(); // 0x80161C1C
    void SetFlag(bool flag);         // 0x80161C24
    bool GetFlag();                  // 0x80161C2C

    tImageLoader* m_imageLoader;  // 0x18
    tImageConverter* m_converter; // 0x1C
    bool m_flag;                  // 0x20 (never read here)
};

#endif
