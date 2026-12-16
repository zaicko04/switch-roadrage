#ifndef PURE3D_TTEXTSTRING_H
#define PURE3D_TTEXTSTRING_H

// pure3d tTextString: a drawable that prints a string with a tFont. The TU is .text
// 0x8015E958-0x8015EDAC (src/pure3d/tTextString.cpp), .data 0x80251138-0x802511B8 (vtable 0x80251198), .sdata2
// 0x802AB8F8-0x802AB900 (1.0f, 0.0f).
#include "pure3d/tDrawable.h"
#include "pure3d/tFont.h"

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

// vtable 0x80251198, size 0x24
class tTextString : public tDrawable {
public:
    tTextString(tFont* font, unsigned short* text, float scale, bool ownsText); // 0x8015E958
    virtual ~tTextString();                                  // 0x8015EA00
    virtual void Display();                                  // 0x8015EA9C
    virtual void GetBoundingBox(tBox3D* box);                // 0x8015EBF8

    void SetFont(tFont* font);                               // 0x8015ECF4
    void SetText(unsigned short* text, bool ownsText);       // 0x8015ED44
    void SetColour(tColour colour);                          // 0x8015EDA0

    tFont* m_font;          // 0x10
    tColour m_colour;       // 0x14
    unsigned short* m_text; // 0x18
    float m_scale;          // 0x1C
    bool m_unk20;           // 0x20 always true: print through the font's slots 0x30/0x18/0x20
    bool m_ownsText;        // 0x21 delete[] m_text in the dtor
};

#endif
