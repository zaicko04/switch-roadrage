// @rename 0x8010B5FC ReplaceChild__8FeParentFP8FeEntityP8FeEntity
// UNIT-NOTE: real TU .text 0x80112B2C-0x801142A0 = the provisional units scrooby/FeText.cpp,
// FeTextChildHardCodedString.cpp, FeTextChildString.cpp, FeTextChildTextBibleString.cpp and
// FeText_2.cpp (the virtual-base thunks); .data 0x80249C68-0x8024A258, .sdata 0x802A4960-0x802A49B8.
// The FeTextChildString classes' vtables and RTTI sit inside FeText's .data, so they are one TU.

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeText.h"
#include "scrooby/FeResourceTextBible.h"
#include "scrooby/FeTextChildHardCodedString.h"
#include "scrooby/FeTextChildTextBibleString.h"
#include "scrooby/FeResourceManager.h"
#include "scrooby/FeTextStyle.h"
extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);

// TODO(header): pure3d tTextString (pure3d/tTextString.cpp), tFont
class tFont;
class tTextString {
public:
    tTextString(tFont* font, unsigned short* text, float scale, bool ownsText); // 0x8015E958
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Display(); // +0xC
    void SetColour(tColour colour); // 0x8015EDA0

    unsigned char m_pad4[0x24];
};
// end TODO(header)

// TODO(header): pure3d context / matrix stack
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Load(const rmt::Matrix& matrix); // +0xC
    virtual void vf10();
    virtual void Push();                          // +0x14
    virtual void Pop();                           // +0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual rmt::Matrix* Top();                   // +0x48
};
struct tContext;
extern "C" tContext** fn_801402F0();                             // p3d::context
extern "C" tMatrixStack* fn_80143198(tContext* context, int i);  // tContext::GetMatrixStack
inline tMatrixStack* p3dStack() { return fn_80143198(*fn_801402F0(), 0); }
// end TODO(header)

// TODO(header): Scrooby app / resource manager / Pure2D (unnamed units)
class Pure2DObject {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot (a tDrawable: tTextString)
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void GetBoundingBox(int* box); // +0x18
};
class Pure2DCore {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void* CreateSprite(void* sprite, void* image);                             // +0x18
    virtual void* CreateText(float scale, FeText* text, tFont* font, const char* string); // +0x1C
};
extern "C" Pure2DCore* fn_80104900();
extern "C" void fn_80115F2C(Pure2DCore* core, float scale, FeText* text, tFont* font,
                            const char* string, void* resource);
extern "C" void* fn_80104A3C();                          // the Scrooby app
extern "C" FeResourceManager* fn_80105090(void* app);    // app -> resource manager
extern "C" void fn_8011DD94(const char* message);        // debug print (empty)
// end TODO(header)

// TODO(header): pure3d tColour's unmasked (r, g, b, a) constructor; the tColour stand-in in
// scrooby/Drawable.h masks the components.
inline void PackColour(tColour& colour, int r, int g, int b, int a) {
    colour.c = (a << 24) | ((r << 16) | (b | (g << 8)));
}

// 0x80112B2C
FeText::FeText(const char* name, int x, int y)
    : FeBoundedDrawable(name), m_index(0), m_textStyle(0), m_alpha(1.0f), m_colour(255, 255, 255, 255), m_redOffset(0),
      m_greenOffset(0), m_blueOffset(0), m_alphaOffset(0) {
    fn_80107D5C(x, y, m_posX, m_posY);
    FeText::fn_80107E04();
}

// 0x80112CEC
FeText::~FeText() {}

// 0x80112DC8
void FeText::fn_80107E04() {
    FeBoundedDrawable::fn_80107E04();
    m_index = 0;
    m_redOffset = 0;
    m_greenOffset = 0;
    m_blueOffset = 0;
    m_alphaOffset = 0;
    m_alpha = 1.0f;
    m_string = FeString();
}

// 0x80112E34
void FeText::Refresh() {
    m_string = dynamic_cast<FeTextChildString*>(GetChild(m_index))->GetString();
    const char* string = m_string.c_str();
    FeResourceManager* manager = fn_80105090(fn_80104A3C());
    FeTextStyle* style = manager->GetTextStyle(m_textStyle);
    if (style != 0) {
        int fontId = style->GetFont();
        float scale = style->GetSize();
        tFont* font = manager->GetFont(fontId);
        if (m_resource != 0) {
            fn_80115F2C(fn_80104900(), scale, this, font, string, m_resource);
        } else {
            fn_80108370(fn_80104900()->CreateText(scale, this, font, string));
        }
    }
}

// 0x80112F60
// NONMATCHING: stack layout only (original frame 0x108 vs 0xF0; code identical apart from stack offsets)
void FeText::DrawDirect(tColour colour) {
    m_string = dynamic_cast<FeTextChildString*>(GetChild(m_index))->GetString();
    const char* string = m_string.c_str();
    FeResourceManager* manager = fn_80105090(fn_80104A3C());
    FeTextStyle* style = manager->GetTextStyle(m_textStyle);
    if (style != 0) {
        tFont* font = manager->GetFont(style->GetFont());
        if (font != 0) {
            tColour c = colour;
            ModulateColour(c);
            tTextString* text = new tTextString(font, (unsigned short*)string, 1.0f, false);
            c.SetRed(c.Red() - m_redOffset);
            c.SetGreen(c.Green() - m_greenOffset);
            c.SetBlue(c.Blue() - m_blueOffset);
            c.SetAlpha(c.Alpha() - m_alphaOffset);
            text->SetColour(c);
            p3dStack()->Push();
            rmt::Matrix* top = p3dStack()->Top();
            rmt::Matrix translate;
            translate.Identity();
            float x, y;
            fn_80108784(x, y);
            translate.FillTranslate(rmt::Vector(x, y, 0.0f));
            top->Mult(translate, *top);
            rmt::Matrix* local = FeDrawable::fn_80107A3C();
            rmt::Matrix world;
            world.Identity();
            world.Mult(*local, *top);
            p3dStack()->Load(world);
            FeBoundedDrawable::UpdateJustification();
            fn_801056E8();
            text->Display();
            p3dStack()->Pop();
        }
    }
}

// 0x801131FC
float FeText::GetAlpha() {
    return m_alpha;
}

// 0x80113204
void FeText::SetIndex(int index) {
    if (index < GetChildCount() && m_index != index) {
        m_index = index;
        m_dirty = true;
        Refresh();
    }
}

// 0x8011326C
void FeText::AddHardCodedString(const char* string) {
    FeString s;
    s = string;
    FeTextChildString* child = new (lbl_802A4D4C) FeTextChildHardCodedString(s);
    AddChild(child);
}

// 0x80113318
void FeText::AddTextBibleString(int textBible, const char* key) {
    FeTextChildString* child = new (lbl_802A4D4C) FeTextChildTextBibleString(textBible, key);
    AddChild(child);
}

// 0x80113378
FeString FeText::GetString() {
    return GetString(m_index);
}

// 0x801133B4
FeString FeText::GetString(int index) {
    if (index < GetChildCount()) {
        FeTextChildString* child = dynamic_cast<FeTextChildString*>(GetChild(index));
        if (child != 0) {
            return child->GetString();
        }
        FeString s;
        s = "Multitext: No valid string at index";
        return s;
    }
    FeString s;
    s = "Multitext: out of range";
    return s;
}

// 0x801134A4
int FeText::GetTextStyle() {
    return m_textStyle;
}

// 0x801134AC
void FeText::SetTextStyle(int textStyle) {
    m_textStyle = textStyle;
    m_dirty = true;
}

// 0x801134BC
void FeText::SetString(int index, const char* string) {
    FeString s;
    s = string;
    if (index < GetChildCount()) {
        FeTextChildString* child = dynamic_cast<FeTextChildString*>(GetChild(index));
        if (child == 0) {
            return;
        }
        if (dynamic_cast<FeTextChildTextBibleString*>(child) != 0) {
            FeTextChildString* replacement = new (lbl_802A4D4C) FeTextChildHardCodedString(s);
            ReplaceChild(child, replacement);
        } else {
            FeTextChildString* replacement = new (lbl_802A4D4C) FeTextChildHardCodedString(s);
            ReplaceChild(child, replacement);
        }
        m_dirty = true;
        Refresh();
    }
}

// 0x80113658
void FeText::SetAlpha(float alpha) {
    m_alpha = alpha;
    SetColourOffsets(m_colour.Red(), m_colour.Green(), m_colour.Blue(), (int)(255.0f * alpha));
}

// 0x801136A0
void FeText::SetColour(int red, int green, int blue) {
    tColour colour;
    PackColour(colour, red, green, blue, (int)(255.0f * m_alpha));
    m_colour = colour;
    SetColourOffsets(red, green, blue, (int)(255.0f * m_alpha));
    if (m_resource != 0) {
        Refresh();
    }
}

// 0x80113740
void FeText::SetColour(tColour colour) {
    m_colour = colour;
    fn_80108264(colour);
    if (m_resource != 0) {
        Refresh();
    }
}

// 0x801137B0
void FeText::RestoreDefaultColour() {
    m_redOffset = 0;
    m_greenOffset = 0;
    m_blueOffset = 0;
    m_alphaOffset = 0;
}

// 0x801137C8
void FeText::fn_80108264(tColour colour) {
    SetColourOffsets(colour.Red(), colour.Green(), colour.Blue(), colour.Alpha());
}

// 0x801137FC
void FeText::SetColourOffsets(int red, int green, int blue, int alpha) {
    FeResourceManager* manager = fn_80105090(fn_80104A3C());
    FeTextStyle* style = manager->GetTextStyle(m_textStyle);
    if (style != 0) {
        int styleRed = style->GetColour().Red();
        int styleGreen = style->GetColour().Green();
        int styleBlue = style->GetColour().Blue();
        int styleAlpha = style->GetColour().Alpha();
        m_redOffset = red - styleRed;
        m_greenOffset = green - styleGreen;
        m_blueOffset = blue - styleBlue;
        m_alphaOffset = alpha - styleAlpha;
    }
}

// 0x801138BC
const tColour& FeText::GetColour() {
    FeResourceManager* manager = fn_80105090(fn_80104A3C());
    FeTextStyle* style = manager->GetTextStyle(m_textStyle);
    if (style != 0) {
        PackColour(m_colour, m_redOffset + style->GetColour().Red(),
                   m_greenOffset + style->GetColour().Green(),
                   m_blueOffset + style->GetColour().Blue(),
                   m_alphaOffset + style->GetColour().Alpha());
    } else {
        fn_8011DD94("ERROR - FeText::GetColour - text style not loaded?\n");
    }
    return m_colour;
}

// 0x8011399C
// NONMATCHING: stack frame 0x68 vs 0x60 (temporary Vector/Matrix slots); code otherwise identical
rmt::Matrix* FeText::fn_80107A34() {
    m_matrix.Identity();
    m_matrix.FillTranslate(rmt::Vector(0.0f, m_unk140, 0.0f));
    m_matrix.Mult(*FeBoundedDrawable::fn_80107A34());
    return &m_matrix;
}

// 0x80113A2C
// NONMATCHING: stack frame 0x68 vs 0x60 (temporary Vector/Matrix slots); code otherwise identical
rmt::Matrix* FeText::fn_80107A3C() {
    m_matrix.Identity();
    m_matrix.FillTranslate(rmt::Vector(0.0f, m_unk140, 0.0f));
    m_matrix.Mult(*FeBoundedDrawable::fn_80107A3C());
    return &m_matrix;
}

// 0x80113ABC
int FeText::GetNumOfStrings() {
    return GetChildCount();
}

// 0x80113AE0
int FeText::GetIndex() {
    return m_index;
}

// 0x80113AE8
void FeText::UpdateJustification() {
    FeBoundedDrawable::UpdateJustification();
    int box[6]; // frame filler
    ((Pure2DObject*)fn_80107B0C())->GetBoundingBox(m_unk130);
}

// 0x80113B30
// NONMATCHING: float-op scheduling and stack slots of the int->float conversions differ
void FeText::ModulateColour(tColour& colour) {
    fn_80108610(colour);
    FeTextStyle* style = fn_80105090(fn_80104A3C())->GetTextStyle(m_textStyle);
    if (style != 0) {
        tColour s = style->GetColour();
        tColour result;
        PackColour(result, (int)(255.0f * (float)(s.Red() * colour.Red()) / 65025.0f),
                   (int)(255.0f * (float)(s.Green() * colour.Green()) / 65025.0f),
                   (int)(255.0f * (float)(s.Blue() * colour.Blue()) / 65025.0f),
                   (int)(255.0f * (float)(s.Alpha() * colour.Alpha()) / 65025.0f));
        colour = result;
    }
}

// 0x80113C8C
FeTextChildHardCodedString::FeTextChildHardCodedString(FeString string) : m_string(string) {}

// 0x80113D04
FeTextChildString::~FeTextChildString() {}

// 0x80113D60
FeTextChildHardCodedString::~FeTextChildHardCodedString() {}

// 0x80113DDC
FeString FeTextChildHardCodedString::GetString() {
    return m_string;
}

// 0x80113E00
FeTextChildTextBibleString::FeTextChildTextBibleString(int textBible, const char* key) {
    m_textBible = textBible;
    m_key = (char*)fn_8011DE6C(lbl_802A4D4C, strlen(key) + 1);
    strcpy(m_key, key);
}

// 0x80113E9C
FeTextChildTextBibleString::~FeTextChildTextBibleString() {
    delete[] m_key;
}

// 0x80113F14
FeString FeTextChildTextBibleString::GetString() {
    int textBible = m_textBible;
    FeResourceTextBible* bible = fn_80105090(fn_80104A3C())->GetTextBible(textBible);
    FeString s;
    if (bible == 0) {
        s = "BIBLE NOT YET LOADED";
    } else {
        s = bible->GetString(m_key);
    }
    return s;
}

// 0x80113FC0
int FeTextChildTextBibleString::GetTextBible() {
    return m_textBible;
}

// (merged from scrooby/FeTextChildHardCodedString.cpp)
// @rename 0x80113D60 __dt__26FeTextChildHardCodedStringFv
// @rename 0x80113DDC GetString__26FeTextChildHardCodedStringFv
// (merged from scrooby/FeTextChildString.cpp)
// @rename 0x80113E00 __ct__26FeTextChildTextBibleStringFiPCc
// (merged from scrooby/FeTextChildTextBibleString.cpp)
// @rename 0x80113E9C __dt__26FeTextChildTextBibleStringFv
// @rename 0x80113F14 GetString__26FeTextChildTextBibleStringFv
// @rename 0x80113FC0 GetTextBible__26FeTextChildTextBibleStringFv
// (merged from scrooby/FeText_2.cpp)
// @rename 0x80113FC8 @348@8@SetString__6FeTextFiPCc
// @rename 0x80113FDC @348@8@GetString__6FeTextFi
// @rename 0x80113FF0 @348@8@GetString__6FeTextFv
// @rename 0x80114004 @348@8@GetNumOfStrings__6FeTextFv
// @rename 0x80114018 @348@8@SetIndex__6FeTextFi
// @rename 0x8011402C @348@8@GetIndex__6FeTextFv
// @rename 0x80114040 @348@8@RestoreDefaultColour__6FeTextFv
// @rename 0x80114054 @348@8@SetColour__6FeTextF7tColour
// @rename 0x80114068 @348@8@SetColour__6FeTextFiii
// @rename 0x8011407C @348@8@GetColour__6FeTextFv
// @rename 0x80114090 @336@8@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x801140A4 @336@8@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x801140B8 @336@8@SetVerticalJustification__17FeBoundedDrawableFi
// @rename 0x801140CC @336@8@SetHorizontalJustification__17FeBoundedDrawableFi
// @rename 0x801140E0 @336@8@SetBoundingBoxSize__17FeBoundedDrawableFii
// @rename 0x801140F4 @328@4@Translate__10FeDrawableFii
// @rename 0x80114108 @328@4@SetVisible__10FeDrawableFb
// @rename 0x8011411C @328@4@SetTranslation__10FeDrawableFii
// @rename 0x80114130 @328@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x80114144 @328@4@SetPosition__10FeDrawableFii
// @rename 0x80114158 @328@4@SetColour__6FeTextF7tColour
// @rename 0x8011416C @328@4@SetAlpha__6FeTextFf
// @rename 0x80114180 @328@4@Scale__10FeDrawableFf
// @rename 0x80114194 @328@4@Scale__10FeDrawableFfff
// @rename 0x801141A8 @328@4@RotateZ__10FeDrawableFf
// @rename 0x801141BC @328@4@RotateY__10FeDrawableFf
// @rename 0x801141D0 @328@4@RotateX__10FeDrawableFf
// @rename 0x801141E4 @328@4@Rotate__10FeDrawableFffff
// @rename 0x801141F8 @328@4@ResetTransformation__10FeDrawableFv
// @rename 0x8011420C @328@4@IsVisible__10FeDrawableFv
// @rename 0x80114220 @328@4@GetMatrix__10FeDrawableFv
// @rename 0x80114234 @328@4@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x80114248 @328@4@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x8011425C @328@4@GetPosition__10FeDrawableFRiRi
// @rename 0x80114270 @328@4@GetColour__6FeTextFv
// @rename 0x80114284 @328@4@GetAlpha__6FeTextFv
// @rename 0x80114298 @184@__dt__6FeTextFv
