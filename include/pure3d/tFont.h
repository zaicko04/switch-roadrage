#ifndef PURE3D_TFONT_H
#define PURE3D_TFONT_H

// pure3d tFont: the abstract font (tTextureFont derives from it). TU .text from 0x8014910C (the
// first three functions are in the provisional unit pure3d/tFileFTT_2.cpp), .data from
// 0x8024E450 (vtable 0x8024E47C), .sdata2 0x802AB880-0x802AB888 (0.5f, 0.0f).
// Every text query/print comes as a UCS-2 and a char overload; the char ones convert with
// fn_801633F0 and forward (slots from tTextureFont, vtable 0x80251524).
#include "pure3d/tEntity.h"

#ifndef PURE3D_TCOLOUR_TODO
#define PURE3D_TCOLOUR_TODO
// pure3d tColour (packed ARGB, passed by value)
struct tColour {
    tColour() {}
    tColour(unsigned int v) : c(v) {}
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    int Alpha() const { return c >> 24; }
    unsigned int c; // 0x0
};
#endif

class tShader;

// vtable 0x8024E47C
class tFont : public tEntity {
public:
    // The tTextureFont TU inlines this dtor (vtable store + ~tEntity), so it is an inline {} in
    // the real header; tFont.cpp still defines it out of line (0x80149398) and is matched that
    // way. Units deriving from tFont define PURE3D_TFONT_INLINE_DTOR until that is resolved.
#if defined(PURE3D_TFONT_INLINE_DTOR) && !defined(PORT) // port: one out-of-line dtor
    virtual ~tFont() {}                                            // 0x08
#else
    virtual ~tFont();                                              // 0x08 0x80149398
#endif
    virtual float GetHeight() = 0;                                 // 0x0C
    virtual float GetTextWidth(const unsigned short* text) = 0;    // 0x10 up to the first '\n'
    virtual float GetTextWidth(const char* text) = 0;              // 0x14
    virtual float GetTextHeight(const unsigned short* text) = 0;   // 0x18 all lines
    virtual float GetTextHeight(const char* text) = 0;             // 0x1C
    virtual float GetBlockWidth(const unsigned short* text) = 0;   // 0x20 widest line
    virtual float GetBlockWidth(const char* text) = 0;             // 0x24
    virtual void Print(const char* text) = 0;                      // 0x28
    virtual void Print(const char* text, int flags);               // 0x2C (0x8014910C)
    virtual void Print(const unsigned short* text) = 0;            // 0x30 line by line
    // Prints a multi-line string; flags 1 = centre each line, 2 = centre vertically.
    virtual void Print(const unsigned short* text, int flags);     // 0x34 (0x8014916C)
    virtual void PrintLine(const unsigned short* text) = 0;        // 0x38
    virtual void PrintLine(const char* text) = 0;                  // 0x3C
    virtual void SetColour(tColour colour) = 0;                    // 0x40
    virtual tColour GetColour() = 0;                               // 0x44
    virtual tShader* GetShader() = 0;                              // 0x48
    virtual float GetBaseLine() = 0;                               // 0x4C
    virtual void SetSpacing(float spacing) = 0;                    // 0x50
};

#endif
