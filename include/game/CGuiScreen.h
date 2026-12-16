#ifndef GAME_CGUISCREEN_H
#define GAME_CGUISCREEN_H

// The real CGuiEntity / CGuiWindow (their guards make the stand-ins below and in CGuiOverlay.h
// step aside).
#include "game/CGuiWindow.h"

// The stand-ins below share their include guards with the other GUI headers (CGuiOverlay.h,
// CGuiMenu.h, CGuiScreenMenu.h): whichever header is included first provides them. These are
// the fullest versions known so far; include this header first to get them.

// TODO(header): pure3d tColour (packed ARGB)
#ifndef PURE3D_TCOLOUR_TODO_GUI2
#define PURE3D_TCOLOUR_TODO_GUI2
struct tColour {
    tColour() {}
    tColour(unsigned int argb) : c(argb) {}
    unsigned int c;
};
#endif
// end TODO(header)

// TODO(header): rmt::Matrix (radmath); Identity() is 0x801A1F58
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): Scrooby (front-end library) stand-ins. Page elements use virtual inheritance:
// word 0 is the virtual-base pointer and the element's own vtable pointer is at +4 (Text,
// Sprite and Group reach Drawable in two hops, Layer and Page in one).
#ifndef SCROOBY_OVERLAY_TODO_GUI2
#define SCROOBY_OVERLAY_TODO_GUI2
#ifdef PORT
#include "port/scrooby_iface.h"
#else
namespace Scrooby {
class Drawable {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void GetBoundingBoxSize(int& width, int& height);          // +0x14
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2);   // +0x18
    virtual rmt::Matrix* GetMatrix();                                  // +0x1C (meaning guessed)
    virtual void vf20();
    virtual void ResetTransform(); // +0x24 (meaning guessed)
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Scale(float scale);                  // +0x38
    virtual void SetScale(float x, float y, float z); // +0x3C (meaning guessed)
    virtual void SetAlpha(float alpha);               // +0x40
    virtual void vf44();
    virtual void vf48();
    virtual void SetTransform(const rmt::Matrix& matrix); // +0x4C
    virtual void SetPosition(int x, int y);               // +0x50 (meaning guessed)
    virtual void SetVisible(bool visible);                // +0x54
    virtual void Translate(int x, int y);                 // +0x58
};

class BoundedDrawable : public virtual Drawable {
public:
    virtual void bvf08();
};

class Text : public virtual BoundedDrawable {
public:
    virtual void tvf08();
    virtual void SetColour(tColour colour); // +0xC
    virtual void tvf10();
    virtual int GetIndex();                 // +0x14 (current string index)
    virtual void SetIndex(int index);       // +0x18
    virtual void tvf1C();
    virtual void tvf20();
    virtual void tvf24();
    virtual void SetString(int index, const char* str); // +0x28
    virtual void SetColour(int r, int g, int b);        // +0x2C
};

class Sprite : public virtual BoundedDrawable {
public:
    virtual void SetIndex(int index); // +0x8
};

class Group : public virtual BoundedDrawable {
public:
    virtual void gvf08();
};

class Layer : public virtual Drawable {
public:
    virtual void lvf08();
};

class PageBase {};

class Page : public virtual Drawable {
public:
    virtual void pvf08();
    virtual Sprite* GetSprite(const char* name); // +0xC
    virtual void pvf10();
    virtual Text* GetText(const char* name);     // +0x14
    virtual void pvf18();
    virtual Group* GetGroup(const char* name);   // +0x1C
    virtual void pvf20();
    virtual void pvf24();
    virtual void pvf28();
    virtual void pvf2C();
    virtual void pvf30();
    virtual void pvf34();
    virtual void pvf38();
    virtual void pvf3C();
    virtual Layer* GetLayer(const char* name);   // +0x40
};

class Screen : public virtual PageBase {
public:
    virtual void svf08();
    virtual void svf0C();
    virtual Page* GetPage(const char* name); // +0x10
};
} // namespace Scrooby
#endif // PORT
#endif
// end TODO(header)

// TODO(header): GUI sequencer (CGuiSequencerAction unit, 0x80048218-0x80048E68): a list of
// timed steps acting on drawables, owned by a window (CGuiWindow::AddSequencer).
#ifndef GAME_CGUISEQUENCER_TODO_GUI2
#define GAME_CGUISEQUENCER_TODO_GUI2
class CGuiWindow;
class CGuiSequencerStep;
class CGuiSequencer {
public:
    CGuiSequencer(CGuiWindow* owner);      // 0x80048218
    void AddStep(CGuiSequencerStep* step); // 0x80048474

    unsigned char m_pad0[0x2C];
};

class CGuiSequencerStep {
public:
    CGuiSequencerStep(Scrooby::Drawable* drawable, int duration, CGuiSequencer* sequencer); // 0x80048758
    // Slides the drawable from (x0, y0) to (x1, y1) offsets (meaning guessed)
    void Move(int x0, int y0, int x1, int y1);          // 0x800488A4
    void Scale(float x0, float y0, float x1, float y1); // 0x800488E4 (from/to scale; meaning guessed)
    void SetVisible(bool visible);                      // 0x8004891C

    unsigned char m_pad0[0x74];
};
#endif
// end TODO(header)

// CGuiWindow and the remaining stand-ins come from the overlay header.
#include "game/CGuiOverlay.h"
#include "sr/CArray.h"

// Base class of every front-end screen (TU 0x800320B4-0x80032230, vtable 0x802085CC).
// vtable: { dtor, HandleMessage, Reset (pure), Show (pure), Hide (pure) } (as CGuiWindow).
// HandleMessage forwards the message to every child window, then to CGuiWindow.
// size 0x38
class CGuiScreen : public CGuiWindow {
public:
    CGuiScreen(Scrooby::Screen* screen, CGuiEntity* parent, int id); // 0x800320B4
    virtual ~CGuiScreen();                                            // 0x80032120
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x800321A0

    Scrooby::Screen* m_screen;            // 0x24
    sr::CArray<CGuiWindow*> m_children;   // 0x28 (vtable 0x80206834 "sr::CArray<CGuiWindow *>")
};

#endif
