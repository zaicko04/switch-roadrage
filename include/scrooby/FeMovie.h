#ifndef SCROOBY_FEMOVIE_H
#define SCROOBY_FEMOVIE_H

// FeMovie: implementation of Scrooby::Movie. Movie playback is stubbed out in this build; the
// element only keeps an alpha and a colour.
// TU .text 0x80109830-0x80109EF4 (scrooby/FeMovie.cpp, virtual-base thunks at the end), vtable
// __vt__7FeMovie 0x802471CC (main 35 slots, FeParent part +0x94, Drawable +0xB8,
// BoundedDrawable +0x114, Movie +0x130), Scrooby::Movie vtable group 0x80247318.
// Layout: FeBoundedDrawable 0x0-0xB8, FeParent 0xB8-0xC4, vbptr to Scrooby::Movie 0xC4, own data
// 0xC8-0xD0, then the virtual bases Drawable 0xD0, BoundedDrawable 0xD8, Movie 0xE4,
// FeAllocatesMemory 0xF0; size 0xF8.


#include "scrooby/FeBoundedDrawable.h"
#include "scrooby/FeParent.h"
#include "scrooby/Movie.h"

class FeMovie : public virtual Scrooby::Movie, public FeBoundedDrawable, public FeParent {
public:
    FeMovie(const char* name, int x, int y); // 0x80109830
    virtual ~FeMovie();                      // 0x801099C8

    // FeDrawable overrides.
    virtual void fn_80107E04();              // +0x78 0x80109A98 (reset)
    virtual void Refresh();                  // +0x0C 0x80109AE4
    virtual void DrawDirect(tColour colour); // +0x10 0x80109AE8
    virtual void SetAlpha(float alpha);      // +0x18 0x80109AF0
    virtual void SetColour(tColour colour);  // +0x20 0x80109BAC
    virtual void fn_80108264(tColour colour); // +0x24 0x80109C04
    virtual float GetAlpha();                // +0x14 0x80109C58
    virtual const tColour& GetColour();      // +0x1C 0x80109C60

    // New virtual (FeParent part of the vtable, +0x0C).
    virtual void SetColour(int r, int g, int b); // 0x80109B6C

    // Scrooby::Movie (all empty).
    virtual void vf08(); // 0x80109C68
    virtual void vf0C(); // 0x80109C6C
    virtual void vf10(); // 0x80109C70
    virtual int vf14();  // 0x80109C74
    virtual void vf18(); // 0x80109C7C

    void fn_80109AEC(int movieClip);
    void SetAlphaValue(float alpha);                // 0x80109B30 (stores alpha, updates colour alpha)
    void SetColourValue(int r, int g, int b);       // 0x80109C34 (keeps the alpha byte)

    // vbptr 0xC4
    float m_alpha;     // 0xC8
    tColour m_colour;  // 0xCC
};

#endif
