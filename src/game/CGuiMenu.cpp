// The CGuiMenu TU: .text 0x80020EB0-0x80022CCC (CGuiMenu, CGuiMenuStatic, CGuiMenuScroll),
// .data 0x80206B40-0x80206CB8.
// UNIT-NOTE: the provisional units CGuiMenu.cpp (0x80020EB0-0x80022400), unk_80022400.cpp
// (0x80022400-0x80022458, this TU's __sinit), sr_CArray_bool_.cpp (0x80022458-0x800224B8),
// sr_CArray_Scrooby_Drawable___.cpp (0x800224B8-0x80022C6C), CGuiMenuScroll.cpp
// (0x80022C6C-0x80022CC4) and CGuiMenuStatic.cpp (0x80022CC4-0x80022CCC) are all this one TU:
// after the __sinit come the weak sr::CArray<T> instantiations and the inline virtuals that
// are emitted with the vtables. The other unit files #include this one.
#include "game/CGuiMenu.h"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)
#include "game/CGuiMenuStatic.h"
#include "game/CGuiMenuScroll.h"

extern "C" unsigned int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);

#include "radmath/radmath.hpp"

// TODO(header): MSL sinf? (0x801034A4)
// end TODO(header)

// TODO(header): sound wrapper (CSoundWrapper_2 unit); plays a front-end sound
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

// TODO(header): Scrooby (front-end library) interfaces. The element interfaces inherit their
// bases virtually: a Text* holds a pointer to its BoundedDrawable, which holds a pointer to its
// Drawable; the element's own vtable pointer follows at +4.
#ifdef PORT
#include "port/scrooby_iface.h"
#else
namespace Scrooby {
class Drawable {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Scale(float scale);                    // +0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void SetTransform(const rmt::Matrix& matrix); // +0x4C
    virtual void vf50();
    virtual void SetVisible(bool visible);              // +0x54
    virtual void Translate(int x, int y);               // +0x58
};

class BoundedDrawable : public virtual Drawable {
public:
    virtual void bvf08();
    virtual void bvf0C();
    virtual void bvf10();
    virtual void GetBoundingBoxSize(int& width, int& height); // +0x14
    virtual void bvf18();
};

// The scroll arrows are sprites (CGuiMenuScroll::SetArrows), so
// reaching Drawable::SetVisible takes two virtual-base hops.
class Sprite : public virtual BoundedDrawable {};

class Text : public virtual BoundedDrawable {
public:
    virtual void tvf08();
    virtual void SetColour(tColour colour);              // +0xC
    virtual void tvf10();
    virtual void tvf14();
    virtual void tvf18();
    virtual void tvf1C();
    virtual void tvf20();
    virtual void tvf24();
    virtual void SetString(int index, const char* str);  // +0x28
    virtual void tvf2C();
};
} // namespace Scrooby
#endif // PORT
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose ctor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// Menu colours.
struct CGuiMenuColour : public tColour {
    CGuiMenuColour(int r, int g, int b, int a) { c = (a << 24) | (r << 16) | (g << 8) | b; }
};
static CGuiMenuColour s_colourSelected(255, 255, 255, 255);
static CGuiMenuColour s_colourNormal(255, 255, 255, 255);
static CGuiMenuColour s_colourUnused(255, 255, 255, 255);
static CGuiMenuColour s_colourDisabled(127, 127, 127, 255);

// Selection pulse: scale between 0.9 and 1.05 over 1200 ms.
static const unsigned int kPulsePeriod = 1200;

// ---------------------------------------------------------------------------------------------
// CGuiMenu

// 0x80020EB0
CGuiMenu::CGuiMenu(CGuiEntity* parent) : CGuiEntity(parent) {
    m_selection = 0;
}

// 0x80020F24
CGuiMenu::~CGuiMenu() {
}

// 0x80020FC0
void CGuiMenu::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    HandleMessage(message, param1, param2);
}

// 0x80020FEC
void CGuiMenu::ShowSelection() {
    int count = m_items.Count();
    for (int i = 0; i < count; i++) {
        Scrooby::Drawable* item = m_items.Get(i);
        item->SetVisible(false);
    }
    m_items.Get(m_selection)->SetVisible(true);
}

// 0x8002108C
void CGuiMenu::AddItem(Scrooby::Drawable* item, bool enabled) {
    m_items.Add(item);
    m_enabled.Add(enabled);
}

// 0x800210DC
void CGuiMenu::SetSelection(int index) {
    m_selection = index;
}

// 0x800210E4
void CGuiMenu::SelectNext() {
    OnSelectionLeave(m_selection);
    m_selection++;
    if (m_selection == m_items.m_count) {
        m_selection = 0;
    }
    SetSelection(m_selection);
}

// 0x8002115C
void CGuiMenu::SelectPrevious() {
    OnSelectionLeave(m_selection);
    m_selection--;
    if (m_selection == -1) {
        m_selection = m_items.m_count - 1;
    }
    SetSelection(m_selection);
}

// 0x800211D4
void CGuiMenu::ShowAll() {
    int count = m_items.Count();
    for (int i = 0; i < count; i++) {
        Scrooby::Drawable* item = m_items.Get(i);
        item->SetVisible(true);
    }
}

// 0x80021250
void CGuiMenu::Reset() {
    for (int i = 0; i < m_items.m_count; i++) {
        OnSelectionLeave(i);
    }
    m_selection = 0;
}

// 0x800212B8
Scrooby::Drawable* CGuiMenu::GetItem(int index) {
    return m_items[index];
}

// ---------------------------------------------------------------------------------------------
// CGuiMenuStatic

// 0x800212C8
CGuiMenuStatic::CGuiMenuStatic(CGuiEntity* parent) : CGuiEntity(parent) {
    m_selection = 0;
    m_vertical = true;
    m_colour = s_colourNormal;
    m_selectedColour = s_colourSelected;
    m_timer = 0;
    m_lastSelection = -1;
}

// 0x80021348
CGuiMenuStatic::~CGuiMenuStatic() {
    Clear();
}

// 0x800213DC
void CGuiMenuStatic::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 0:
        m_timer += param1;
        if (m_items.Count() > 0) {
            rmt::Matrix identity;
            identity.Identity();
            int selection = m_selection;
            if (m_lastSelection != -1 && m_lastSelection != selection) {
                m_items[m_lastSelection]->SetTransform(identity);
                m_timer = 600;
            }
            m_lastSelection = selection;
            float t = (float)(m_timer % kPulsePeriod) / 1200.0f;
            float pulse = (1.05f - 0.9f) * fn_801034A4(3.141592f * t);
            float scale = 0.9f + pulse;
            int width;
            int height;
            m_items[selection]->GetBoundingBoxSize(width, height);
            m_items[selection]->SetTransform(identity);
            m_items[selection]->Translate(-width / 2, -height / 2);
            m_items[selection]->Scale(scale);
            m_items[selection]->Translate(width / 2, height / 2);
        }
        break;
    case 2:
        if (m_vertical == true) {
            SelectPrevious();
        }
        break;
    case 4:
        if (m_vertical == true) {
            SelectNext();
        }
        break;
    case 3:
        if (m_vertical == false) {
            SelectPrevious();
        }
        break;
    case 5:
        if (m_vertical == false) {
            SelectNext();
        }
        break;
    }
}

// 0x8002166C
void CGuiMenuStatic::SelectPrevious() {
    m_items[m_selection]->SetColour(m_colour);
    if (m_selection > 0) {
        m_selection--;
    } else {
        m_selection = m_items.Count() - 1;
    }
    m_items[m_selection]->SetColour(m_selectedColour);
}

// 0x80021718
void CGuiMenuStatic::SelectNext() {
    m_items[m_selection]->SetColour(m_colour);
    if (m_selection < m_items.Count() - 1) {
        m_selection++;
    } else {
        m_selection = 0;
    }
    m_items[m_selection]->SetColour(m_selectedColour);
}

// 0x800217C8
void CGuiMenuStatic::SetColour(tColour colour) {
    m_colour = colour;
    for (int i = 0; i < m_items.Count(); i++) {
        m_items[i]->SetColour(colour);
    }
}

// 0x80021848
void CGuiMenuStatic::SetSelectedColour(tColour colour) {
    m_selectedColour = colour;
    m_items[m_selection]->SetColour(m_selectedColour);
}

// 0x8002189C
void CGuiMenuStatic::AddItem(Scrooby::Text* item) {
    m_items.Add(item);
    item->SetColour(m_colour);
}

// 0x800218F8
void CGuiMenuStatic::Clear() {
    for (int i = 0; i < m_items.m_count; i++) {
#ifdef PORT
        m_items[i]->ResetTransformation();
#else
        m_items[i]->vf24();
#endif
    }
    m_items.Clear();
    m_lastSelection = -1;
}

// 0x800219B0
void CGuiMenuStatic::SetSelection(int index) {
    m_items[m_selection]->SetColour(m_colour);
    m_selection = index;
    m_items[m_selection]->SetColour(m_selectedColour);
}

// ---------------------------------------------------------------------------------------------
// CGuiMenuScroll

// 0x80021A4C
CGuiMenuScroll::CGuiMenuScroll(CGuiEntity* parent) : CGuiEntity(parent) {
    m_upArrow = 0;
    m_downArrow = 0;
    m_top = 0;
    m_selection = 0;
    m_colour = s_colourNormal;
    m_timer = 0;
    m_lastSelection = -1;
    m_centred = 1;
}

// 0x80021B00
CGuiMenuScroll::~CGuiMenuScroll() {
    ClearStrings();
    ClearTexts();
}

// 0x80021BE0
void CGuiMenuScroll::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 0:
        m_timer += param1;
        if (m_texts.Count() > 0) {
            rmt::Matrix identity;
            identity.Identity();
            int selection = m_selection - m_top;
            if (m_lastSelection != -1 && m_lastSelection != selection) {
                m_texts[m_lastSelection]->SetTransform(identity);
                m_timer = 600;
            }
            m_lastSelection = selection;
            float t = (float)(m_timer % kPulsePeriod) / 1200.0f;
            float pulse = (1.05f - 0.9f) * fn_801034A4(3.1415927f * t);
            float scale = 0.9f + pulse;
            int width;
            int height;
            m_texts[selection]->GetBoundingBoxSize(width, height);
            int x = (m_centred == 1) ? width / 2 : 0;
            m_texts[selection]->SetTransform(identity);
            m_texts[selection]->Translate(-x, -height / 2);
            m_texts[selection]->Scale(scale);
            m_texts[selection]->Translate(x, height / 2);
        }
        break;
    case 2:
        if (m_selection > 0) {
            m_selection--;
            if (m_selection < m_top) {
                m_top = m_selection;
            }
            fn_8006F3C8(1);
            Refresh();
        }
        break;
    case 4:
        if (m_selection < m_strings.Count() - 1) {
            m_selection++;
            if (m_selection > m_top + m_texts.Count() - 1) {
                m_top = m_selection - m_texts.Count() + 1;
            }
            fn_8006F3C8(1);
            Refresh();
        }
        break;
    }
}

// 0x80021EB8
void CGuiMenuScroll::SetColour(tColour colour) {
    m_colour = colour;
    for (int i = 0; i < m_texts.Count(); i++) {
        m_texts[i]->SetColour(colour);
    }
}

// 0x80021F38
void CGuiMenuScroll::AddText(Scrooby::Text* text) {
    m_texts.Add(text);
    text->SetColour(m_colour);
    m_top = 0;
    Refresh();
}

// 0x80021FA4
void CGuiMenuScroll::ClearTexts() {
    for (int i = 0; i < m_texts.m_count; i++) {
#ifdef PORT
        m_texts[i]->ResetTransformation();
#else
        m_texts[i]->vf24();
#endif
    }
    m_texts.Clear();
    m_lastSelection = -1;
}

// 0x8002205C
void CGuiMenuScroll::AddString(const char* str, bool enabled) {
    char* copy = new char[strlen(str) + 1];
    strcpy(copy, str);
    m_strings.Add(copy);
    m_enabled.Add(enabled);
    m_selection = 0;
    Refresh();
}

// 0x800220E8
void CGuiMenuScroll::ClearStrings() {
    for (int i = 0; i < m_strings.m_count; i++) {
        delete[] m_strings[i];
    }
    m_strings.Clear();
    m_enabled.Clear();
}

// 0x800221AC
void CGuiMenuScroll::SetArrows(Scrooby::Sprite* up, Scrooby::Sprite* down) {
    m_upArrow = up;
    m_downArrow = down;
}

// 0x800221B8
void CGuiMenuScroll::SetSelection(int index) {
    if (index >= 0 && index < m_strings.m_count) {
        m_selection = index;
    }
    Refresh();
}

// 0x800221F0
void CGuiMenuScroll::SetTop(int index) {
    m_top = index;
    Refresh();
}

// 0x80022214
// NONMATCHING: stack offsets only: the two tColour argument copies sit at 0x30/0x34 in the target
// (0x28/0x2C here; the 8-byte slot of `enabled` lands above them instead of below)
void CGuiMenuScroll::Refresh() {
    int d = m_selection - m_top;
    if (d > m_texts.Count() - 1) {
        m_top += m_selection - m_texts.Count() + 1;
    } else if (d < 0) {
        m_top = m_selection;
    }
    for (int i = 0; i < m_texts.Count(); i++) {
        int index = i + m_top;
        if (index < m_strings.Count()) {
            m_texts[i]->SetString(0, m_strings[index]);
            bool enabled = m_enabled[i + m_top];
            if (enabled) {
                m_texts[i]->SetColour(m_colour);
            } else {
                m_texts[i]->SetColour(s_colourDisabled);
            }
        } else {
            m_texts[i]->SetString(0, "");
        }
    }
    if (m_upArrow != 0) {
        m_upArrow->SetVisible(m_top > 0);
    }
    if (m_downArrow != 0) {
        m_downArrow->SetVisible(m_top + m_texts.Count() < m_strings.Count());
    }
}

// (0x80022400: the __sinit for the statics above, checked via unk_80022400.cpp; the weak
// sr::CArray<T> instantiations and inline virtuals after it are checked via the other units)

// (merged from game/unk_80022400.cpp)
// @rename 0x80022400 __sinit_CGuiMenu_cpp
// (merged from game/sr_CArray_bool_.cpp)
// @rename 0x80022458 __dt__Q22sr9CArray<b>Fv
// (merged from game/sr_CArray_Scrooby_Drawable___.cpp)
// @rename 0x800224B8 __dt__Q22sr28CArray<PQ27Scrooby8Drawable>Fv
// @rename 0x80022518 Insert__Q22sr9CArray<b>FRCbi
// @rename 0x800226B0 Insert__Q22sr28CArray<PQ27Scrooby8Drawable>FRCPQ27Scrooby8Drawablei
// @rename 0x80022858 __dt__Q22sr24CArray<PQ27Scrooby4Text>Fv
// @rename 0x800228B8 Insert__Q22sr24CArray<PQ27Scrooby4Text>FRCPQ27Scrooby4Texti
// @rename 0x80022A60 __dt__Q22sr10CArray<Pc>Fv
// @rename 0x80022AC0 Insert__Q22sr10CArray<Pc>FRCPci
// @rename 0x80022C68 OnSelectionLeave__8CGuiMenuFi
// (merged from game/CGuiMenuScroll.cpp)
// @rename 0x80022C6C Clear__14CGuiMenuScrollFv
// @rename 0x80022CB8 IsEnabled__14CGuiMenuScrollFi
// (merged from game/CGuiMenuStatic.cpp)
// @rename 0x80022CC4 GetCount__14CGuiMenuStaticFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
