#ifndef SCROOBY_FEOWNER_H
#define SCROOBY_FEOWNER_H

// FeOwner: a drawable that owns child drawables (base of FeGroup, FeLayer, FePage, FeScreen).
// Children live in the virtual FeParent base; drawing walks them in order, optionally only the
// range between two child uids (the "FeDivider" child splits a page into two halves).
// TU .text 0x80109EF4-0x8010AA6C (scrooby/FeOwner.cpp, virtual-base thunks at the end), vtable
// __vt__7FeOwner 0x8024757C: main 36 slots, Drawable part +0x98, FeParent part +0xF4.
// Layout: FeDrawable 0x0-0x98, vbptr to FeParent 0x98, then the virtual bases Scrooby::Drawable
// 0x9C, FeAllocatesMemory 0xA4, FeParent 0xA8; size 0xB8.


#include "scrooby/FeDrawable.h"
#include "scrooby/FeParent.h"

// FeScreen.h carries an FeOwner stand-in under this guard; this header replaces it.
#ifndef TODO_HEADER_FEOWNER
#define TODO_HEADER_FEOWNER
#endif

class FeGroup;
class FeText;
class FeSprite;
class FePolygon;
class FeMovie;
class FePure3dObject;

class FeOwner : public FeDrawable, public virtual FeParent {
public:
    FeOwner(const char* name); // 0x80109EF4
    virtual ~FeOwner();        // 0x80109FB4

    // FeDrawable overrides.
    virtual void fn_8010842C();              // +0x7C 0x8010A104 (drop the resource, refresh all)
    virtual void DrawDirect(tColour colour); // +0x10 0x8010A2BC (draws every child)
    virtual void Refresh();                  // +0x0C 0x8010A5B0

    // New virtuals (+0x84..+0x94).
    virtual void DrawBeforeDivider(const tColour& colour);             // +0x84 0x8010A2F8
    virtual void DrawAfterDivider(const tColour& colour);              // +0x88 0x8010A35C
    virtual void RefreshChildren();                                    // +0x8C 0x8010A230
    virtual void DrawChildren(const tColour& colour, tUID first, tUID last);// +0x90 0x8010A3C0
    virtual void ResetChildren();                                      // +0x94 0x8010A1B8

    FeGroup* AddGroup(const char* name);                   // 0x8010A05C
    void AddChild(FeDrawable* child);                      // 0x8010A0C0
    FeText* AddText(const char* name, int x, int y);       // 0x8010A65C
    FeSprite* AddSprite(const char* name, int x, int y);   // 0x8010A6DC
    FePolygon* AddPolygon(const char* name);               // 0x8010A76C
    FeMovie* AddMovie(const char* name, int x, int y);     // 0x8010A7DC
    FePure3dObject* AddPure3dObject(const char* name, int x, int y); // 0x8010A85C

    // vbptr to FeParent 0x98
};

#endif
