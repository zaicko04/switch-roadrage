#ifndef GAME_CGUIMENU_H
#define GAME_CGUIMENU_H

#include "sr/CArray.h"

// TODO(header): CGuiEntity (implemented in the CGuiHudCtf unit: ctor 0x8001BF0C, dtor 0x8001BF20)
#ifndef GAME_CGUIENTITY_TODO_GUI2
#define GAME_CGUIENTITY_TODO_GUI2
class CGuiEntity {
public:
    CGuiEntity(CGuiEntity* parent);
    virtual ~CGuiEntity();
    CGuiEntity* m_parent; // 0x4
};
#endif
// end TODO(header)

namespace Scrooby {
class Drawable;
class Text;
class BoundedDrawable;
class Sprite;
}

// TODO(header): tColour (pure3d), packed ARGB
#ifndef PURE3D_TCOLOUR_TODO_GUI2
#define PURE3D_TCOLOUR_TODO_GUI2
struct tColour {
    unsigned int c;
};
#endif
// end TODO(header)

// A menu of Scrooby drawables; only the selected item is shown.
// size 0x2C
class CGuiMenu : public CGuiEntity {
public:
    CGuiMenu(CGuiEntity* parent);
    virtual ~CGuiMenu();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void AddItem(Scrooby::Drawable* item, bool enabled);
    virtual void ShowSelection();
    virtual void SetSelection(int index);
    virtual void SelectNext();
    virtual void SelectPrevious();
    virtual void ShowAll();
    virtual void OnSelectionLeave(int index) {}
    virtual void Reset();
    Scrooby::Drawable* GetItem(int index);

    sr::CArray<Scrooby::Drawable*> m_items; // 0x8
    sr::CArray<bool> m_enabled;             // 0x18
    int m_selection;                        // 0x28
};

#endif
