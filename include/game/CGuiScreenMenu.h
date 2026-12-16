#ifndef GAME_CGUISCREENMENU_H
#define GAME_CGUISCREENMENU_H

// The Scrooby / sequencer stand-ins in game/CGuiOverlay.h (pulled in by game/CGuiScreen.h) lack
// slots the menu screens use, so fuller versions are provided here under the same guards (this
// header must be included before any other GUI header).

// TODO(header): CGuiEntity (implemented in the CGuiHudCtf unit: ctor 0x8001BF0C, dtor 0x8001BF20)
#ifndef GAME_CGUIENTITY_TODO_GUI2
#define GAME_CGUIENTITY_TODO_GUI2
class CGuiEntity {
public:
    CGuiEntity(CGuiEntity* parent);
    virtual ~CGuiEntity();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // +0xC
    CGuiEntity* m_parent; // 0x4
};
#endif
// end TODO(header)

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
// word 0 is the virtual-base pointer and the element's own vtable pointer is at +4 (Text and
// Sprite reach Drawable in two hops, Layer and Page in one).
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
    virtual void GetBoundingBoxSize(int& width, int& height); // +0x14
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Scale(float scale); // +0x38
    virtual void vf3C();
    virtual void SetAlpha(float alpha); // +0x40
    virtual void vf44();
    virtual void vf48();
    virtual void SetTransform(const rmt::Matrix& matrix); // +0x4C
    virtual void vf50();
    virtual void SetVisible(bool visible); // +0x54
    virtual void Translate(int x, int y);  // +0x58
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
    virtual void tvf2C();
};

class Sprite : public virtual BoundedDrawable {
public:
    virtual void svf08();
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

// TODO(header): GUI sequencer (CGuiSequencerAction unit, 0x80048218-0x80048E68)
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
    void Scale(float x0, float y0, float x1, float y1); // 0x800488E4 (from/to scale; meaning guessed)
    void SetVisible(bool visible);                      // 0x8004891C

    unsigned char m_pad0[0x74];
};
#endif
// end TODO(header)

#include "game/CGuiScreen.h"
#include "game/CGuiMenu.h"

#include "game/CGuiScreenBackground.h"

// A front-end screen built around one CGuiMenu: the items fly in when the screen is reset and the
// selected item pulses. vtable 0x80209A2C. size 0x48
class CGuiScreenMenu : public CGuiScreenBackground {
public:
    CGuiScreenMenu(Scrooby::Screen* screen, CGuiEntity* parent, int id);
    virtual ~CGuiScreenMenu();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual CGuiMenu* GetMenu() = 0;                   // +0x20
    virtual void OnSelectionChanged(int selection) = 0; // +0x24

    void Update(unsigned int elapsed);          // 0x8003E2E8
    void UpdateSelection(unsigned int elapsed); // 0x8003E5B8

    unsigned int m_timer; // 0x40
    int m_lastSelection;  // 0x44
};

#endif
