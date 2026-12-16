#ifndef SCROOBY_FESCREEN_H
#define SCROOBY_FESCREEN_H

// FeScreen: implementation of Scrooby::Screen; an FeOwner whose children are FePages.
// TU .text 0x80111A38-0x801121DC (the provisional units scrooby/FeScreen.cpp (second half),
// scrooby/FeScreenResolution.cpp, game/Singleton_FeScreenResolution_.cpp and scrooby/FeScreen_2.cpp;
// also holds FeScreenResolution and the virtual-base thunks), .data from 0x80249378.
// Vtable __vt__8FeScreen 0x8024958C: main 41 slots (FeOwner's 36 + the 5 Screen overrides),
// Drawable part +0xAC, Screen part +0x108, FeParent part +0x124.
// Layout: FeOwner 0x0-0x98, vbptr to FeParent 0x98 (FeOwner's), vbptr to Scrooby::Screen 0x9C,
// project 0xA0, file name 0xA4, then the virtual bases Drawable 0xB4, Screen 0xBC,
// FeAllocatesMemory 0xC8, FeParent 0xCC.

#include "scrooby/FeOwner.h"
#include "scrooby/Screen.h"
#include "scrooby/FeStringBuffer.h"

class FePage;
class FeProject;

class FeScreen : public virtual Scrooby::Screen, public FeOwner {
public:
    FeScreen(const char* name, FeProject* project); // 0x80111A38
    virtual ~FeScreen();                            // 0x80111B80

    // FeDrawable overrides.
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2); // +0x30 0x80111C54
    virtual void GetBoundingBoxSize(int& width, int& height);        // +0x2C 0x80111CAC
    virtual void Refresh();                                          // +0x0C 0x80111D60
    virtual void fn_8010842C();                                      // +0x7C 0x80111D64

    // Scrooby::Screen.
    virtual Scrooby::Page* GetPage(const char* name); // 0x80111DFC
    virtual Scrooby::Page* GetPage(tUID uid);         // 0x80111E34
    virtual Scrooby::Page* GetPage(int index);        // 0x80111E70
    virtual int GetNumberOfPages();                   // 0x80111EA8
    virtual void fn_80111E6C();                       // 0x80111E6C

    const char* GetFileName();          // 0x80111CF0
    FePage* AddPage(const char* name);  // 0x80111D14

    // vbptr to Scrooby::Screen 0x9C
    FeProject* m_project; // 0xA0
    FeStringBuffer m_fileName;  // 0xA4
};

#endif
