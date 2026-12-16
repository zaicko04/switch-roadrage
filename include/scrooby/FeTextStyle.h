#ifndef SCROOBY_FETEXTSTYLE_H
#define SCROOBY_FETEXTSTYLE_H

// FeTextStyle: a text style resource, read from its XML file
// (<TextStyle><Font data=".." /><size value=".." /><Colour red=".." green=".." blue=".." alpha=".." />).
// Loading it registers the font with the resource manager.
// TU .text 0x8011C350-0x8011C50C (inside the provisional unit game/AsyncFileLoader.cpp),
// .data 0x8024B440-0x8024B470, .sdata 0x802A4C98-0x802A4CE0, .sdata2 0x802AB550.
// No vtable, 0xC bytes.

#include "scrooby/FeAllocatesMemory.h"
#include "scrooby/Drawable.h" // tColour

class FeTextStyle : public FeAllocatesMemory {
public:
    FeTextStyle(char* data, int size); // 0x8011C350
    ~FeTextStyle();                    // 0x8011C4B0
    float GetSize();                   // 0x8011C4F0 (point size)
    tColour GetColour();               // 0x8011C4F8
    int GetFont();                     // 0x8011C504 (resource manager font index)

    float m_size;     // 0x0
    tColour m_colour; // 0x4
    int m_font;       // 0x8
};

#endif
