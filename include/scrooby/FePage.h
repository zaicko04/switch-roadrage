#ifndef SCROOBY_FEPAGE_H
#define SCROOBY_FEPAGE_H

// FePage: implementation of Scrooby::Page; an FeOwner whose children are FeLayers, plus the
// resources the page declares (FeResourceUser).
// TU .text 0x8010AA6C-0x8010B50C (scrooby/FePage.cpp, virtual-base thunks at the end), vtable
// __vt__6FePage 0x802478B4 (0x194 bytes): main 36 slots (FeOwner's), FeResourceUser part +0x98
// (dtor + the 16 Page overriders appended in FePage's declaration order, which differs from
// Scrooby::Page's slot order), Drawable part +0xE4, Page part
// +0x140, FeParent part +0x188. Scrooby::Page vtable group 0x80247A48.
// Layout: FeOwner 0x0-0x9C (vbptr to FeParent 0x98), FeResourceUser 0x9C, vbptr to Scrooby::Page
// 0xB4, project 0xB8, file name 0xBC, then the virtual bases Scrooby::Drawable 0xCC,
// Scrooby::Page 0xD4, FeAllocatesMemory 0xE0, FeParent 0xE4; size 0xF8 (operator new size).

#include "scrooby/FeOwner.h"
#include "scrooby/FeResourceUser.h"
#include "scrooby/FeScreen.h" // TODO(header): the Scrooby grow string (FeStringBuffer stand-in lives there)
#include "scrooby/Page.h"

class FeProject;
class FeLayer;

class FePage : public virtual Scrooby::Page, public FeOwner, public FeResourceUser {
public:
    FePage(const char* name, FeProject* project); // 0x8010AA6C
    virtual ~FePage();                            // 0x8010ABFC

    const char* GetFileName();          // 0x8010AD30
    FeLayer* AddLayer(const char* name); // 0x8010AD54

    // FeDrawable overrides.
    virtual void GetBoundingBoxSize(int& width, int& height);        // +0x2C 0x8010ADC4 (screen size)
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2); // +0x30 0x8010AE08 (screen rect)
    virtual void Refresh();                                          // +0x0C 0x8010AE60
    virtual int fn_80107BE0();                                       // +0x80 0x8010B168 (returns 1)
    virtual void SetAlpha(float alpha);                              // +0x18 0x8010B170 (every layer)

    // Scrooby::Page (appended to the FeResourceUser vtable part in this order).
    virtual Scrooby::Sprite* GetSprite(tUID uid);                     // 0x8010AF14
    virtual Scrooby::Sprite* GetSprite(const char* name);             // 0x8010AF38
    virtual Scrooby::Text* GetText(tUID uid);                         // 0x8010AF5C
    virtual Scrooby::Text* GetText(const char* name);                 // 0x8010AF80
    virtual Scrooby::Group* GetGroup(tUID uid);                       // 0x8010AFA4
    virtual Scrooby::Group* GetGroup(const char* name);               // 0x8010AFC8
    virtual Scrooby::Layer* GetLayer(tUID uid);                       // 0x8010B034
    virtual Scrooby::Layer* GetLayer(const char* name);               // 0x8010B058
    virtual Scrooby::Layer* GetLayerByIndex(int index);               // 0x8010B07C
    virtual int GetNumberOfLayers();                                  // 0x8010B0FC
    virtual Scrooby::Polygon* GetPolygon(tUID uid);                   // 0x8010AFEC
    virtual Scrooby::Polygon* GetPolygon(const char* name);           // 0x8010B010
    virtual Scrooby::Movie* GetMovie(tUID uid);                       // 0x8010B0B4
    virtual Scrooby::Movie* GetMovie(const char* name);               // 0x8010B0D8
    virtual Scrooby::Pure3dObject* GetPure3dObject(tUID uid);         // 0x8010B120
    virtual Scrooby::Pure3dObject* GetPure3dObject(const char* name); // 0x8010B144

    // vbptr to Scrooby::Page 0xB4
    FeProject* m_project; // 0xB8
    FeStringBuffer m_fileName;  // 0xBC
};

#endif
