#ifndef SCROOBY_FETEXT_H
#define SCROOBY_FETEXT_H

// FeText: implementation of Scrooby::Text. A FeBoundedDrawable whose FeParent children are
// FeTextChildString objects (one per string); m_index selects the one shown. The colour is kept
// as offsets from the colour of the text style.
// TU .text 0x80112B2C-0x801142A0 (src/scrooby/FeText.cpp, which also holds the FeTextChildString
// classes; virtual-base thunks at the end), .data 0x80249C68-0x8024A258 (vtable __vt__6FeText
// 0x80249F50, Scrooby::Text vtable group 0x8024A0B8).
// Layout: FeBoundedDrawable 0x0-0xB8, FeParent 0xB8-0xC4, vbptr to Scrooby::Text 0xC4, own data
// 0xC8-0x148, then the virtual bases Scrooby::Drawable 0x148, Scrooby::BoundedDrawable 0x150,
// Scrooby::Text 0x15C, FeAllocatesMemory 0x168; size 0x16C.
// The primary vtable is FeBoundedDrawable's; the overriders of Scrooby::Text-only functions are
// appended after the FeParent part (+0xA0 is the FeParent dtor thunk, +0xA4.. the new slots).

#include "scrooby/FeBoundedDrawable.h"
#include "scrooby/FeParent.h"
#include "scrooby/Text.h"

class FeText : public virtual Scrooby::Text, public FeBoundedDrawable, public FeParent {
public:
    FeText(const char* name, int x, int y); // 0x80112B2C
    virtual ~FeText();                      // 0x80112CEC

    // Overrides of FeDrawable / FeBoundedDrawable slots.
    virtual void fn_80107E04();                     // +0x78 0x80112DC8 (reset)
    virtual void Refresh();                         // +0x0C 0x80112E34
    virtual void DrawDirect(tColour colour);        // +0x10 0x80112F60
    virtual float GetAlpha();                       // +0x14 0x801131FC
    virtual void SetAlpha(float alpha);             // +0x18 0x80113658
    virtual const tColour& GetColour();             // +0x1C 0x801138BC
    virtual void SetColour(tColour colour);         // +0x20 0x80113740
    virtual void fn_80108264(tColour colour);       // +0x24 0x801137C8
    virtual rmt::Matrix* fn_80107A34();             // +0x70 0x8011399C
    virtual rmt::Matrix* fn_80107A3C();             // +0x74 0x80113A2C
    virtual void UpdateJustification();             // +0x90 0x80113AE8

    // Scrooby::Text-only functions: new slots +0xA4..+0xC0 (after the FeParent part).
    virtual void SetColour(int red, int green, int blue);  // +0xA4 0x801136A0
    virtual void RestoreDefaultColour();            // +0xA8 0x801137B0
    virtual int GetIndex();                         // +0xAC 0x80113AE0
    virtual void SetIndex(int index);               // +0xB0 0x80113204
    virtual int GetNumOfStrings();                  // +0xB4 0x80113ABC
    virtual FeString GetString();                   // +0xB8 0x80113378
    virtual FeString GetString(int index);          // +0xBC 0x801133B4
    virtual void SetString(int index, const char* string); // +0xC0 0x801134BC

    void AddHardCodedString(const char* string);                 // 0x8011326C
    void AddTextBibleString(int textBible, const char* key);     // 0x80113318
    int GetTextStyle();                                          // 0x801134A4
    void SetTextStyle(int textStyle);                            // 0x801134AC
    void SetColourOffsets(int red, int green, int blue, int alpha); // 0x801137FC
    void ModulateColour(tColour& colour); // 0x80113B30 (times the text style colour)

    // vbptr 0xC4
    int m_index;          // 0xC8
    int m_textStyle;      // 0xCC (resource-manager handle)
    float m_alpha;        // 0xD0
    tColour m_colour;     // 0xD4 (cache filled by GetColour)
    int m_redOffset;      // 0xD8 (from the text style's colour)
    int m_greenOffset;    // 0xDC
    int m_blueOffset;     // 0xE0
    int m_alphaOffset;    // 0xE4
    FeString m_string;    // 0xE8 (current string)
    rmt::Matrix m_matrix; // 0xF0
    int m_unk130[4];      // 0x130 (filled by the pure2d object, see UpdateJustification)
    float m_unk140;       // 0x140 (vertical draw offset)
    int m_unk144;         // 0x144
};

#endif
