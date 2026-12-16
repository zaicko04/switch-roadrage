#ifndef SCROOBY_FEDRAWABLE_H
#define SCROOBY_FEDRAWABLE_H

// FeDrawable: implementation base of every Scrooby element (Scrooby::Drawable on top of FeEntity).
// TU .text 0x8010788C-0x80108AB0 (provisional units scrooby/FeDrawable.cpp + FeDrawable_2.cpp, the
// latter holding the Drawable-interface thunks), .data 0x80246740-0x80246900 (vtable
// __vt__10FeDrawable 0x802467C4; the Drawable part is at +0x84).
// Layout: FeEntity 0x0-0x1C, vbptr to Drawable 0x1C, own data 0x20-0x98, then the virtual bases
// Scrooby::Drawable 0x98 (8 bytes) and FeAllocatesMemory 0xA0. Size of the non-virtual part 0x98.
// Names of the FeDrawable-only virtuals are addresses where the meaning is unclear.

#include "scrooby/FeEntity.h"
#include "scrooby/Drawable.h"

class FeDrawable : public virtual Scrooby::Drawable, public FeEntity {
public:
    FeDrawable(const char* name); // 0x8010788C
    virtual ~FeDrawable();        // 0x8010795C

    // Primary vtable, in slot order (slot 0 = the dtor).
    virtual void Refresh() = 0;                                        // +0x0C (re-resolve resource; meaning guessed)
    virtual void DrawDirect(tColour colour);                           // +0x10 0x80107A18 (empty here)
    virtual float GetAlpha();                                          // +0x14
    virtual void SetAlpha(float alpha);                                // +0x18
    virtual const tColour& GetColour();                                // +0x1C
    virtual void SetColour(tColour colour);                            // +0x20
    virtual void fn_80108264(tColour colour);                          // +0x24 (stores the colour only)
    virtual void GetPosition(int& x, int& y);                          // +0x28
    virtual void GetBoundingBoxSize(int& width, int& height) = 0;      // +0x2C
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2) = 0; // +0x30
    virtual rmt::Matrix& GetMatrix();                                  // +0x34
    virtual void SetTransform(const rmt::Matrix& matrix);              // +0x38
    virtual bool IsVisible();                                          // +0x3C
    virtual void ResetTransformation();                                // +0x40
    virtual void Rotate(float axisX, float axisY, float axisZ, float degrees); // +0x44
    virtual void RotateX(float degrees);                               // +0x48
    virtual void RotateY(float degrees);                               // +0x4C
    virtual void RotateZ(float degrees);                               // +0x50
    virtual void Scale(float scale);                                   // +0x54
    virtual void Scale(float x, float y, float z);                     // +0x58
    virtual void SetTranslation(int x, int y);                         // +0x5C
    virtual void Translate(int x, int y);                              // +0x60
    virtual void SetVisible(bool visible);                             // +0x64
    virtual void SetPosition(int x, int y);                            // +0x68
    virtual void fn_80108840(int dx, int dy);                          // +0x6C (moves the position)
    virtual rmt::Matrix* fn_80107A34();                                // +0x70 (matrix used to draw)
    virtual rmt::Matrix* fn_80107A3C();                                // +0x74
    virtual void fn_80107E04();                                        // +0x78 (reset: visible, identity)
    virtual void fn_8010842C();                                        // +0x7C (drop resource, Refresh)
    virtual int fn_80107BE0();                                         // +0x80 (returns 0)

    // Non-virtual helpers (address order).
    int* fn_80107A10();
    float fn_80107A2C();
    void* fn_80107B0C();
    void fn_80107B40(float x, float y, int& outX, int& outY);
    bool fn_80107BD8();
    static void fn_80107BF0(tColour& colour, const tColour& modulate);
    void fn_80107D5C(int x, int y, float& outX, float& outY);
    void fn_801080C8(float alpha);
    void fn_80108108(float x1, float y1, float x2, float y2);
    void fn_80108280(FeDrawable* parent);
    void fn_80108364(float x, float y);
    void fn_80108370(void* resource);
    void fn_801085D4(void* arg);
    void fn_80108610(tColour& colour);
    void fn_80108784(float& x, float& y);

    // vbptr 0x1C
    void* m_resource;        // 0x20 (handle owned by the FeApp, released through its vtable +0x24)
    tRefCounted* m_unk24;    // 0x24
    FeDrawable* m_parent;    // 0x28 (meaning guessed)
    bool m_visible;          // 0x2C
    rmt::Matrix m_matrix;    // 0x30
    bool m_unk70;            // 0x70
    int m_unk74[4];          // 0x74 (rectangle set by fn_80108108)
    float m_unk84;           // 0x84
    tColour m_colour;        // 0x88
    float m_alpha;           // 0x8C
    float m_posX;            // 0x90
    float m_posY;            // 0x94
};

#endif
