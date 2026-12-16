// UNIT-NOTE: the tTextString TU: .text 0x8015E958-0x8015EDAC, .data 0x80251138-0x802511B8
// ("tTextString", RTTI records, vtable 0x80251198), .sdata2 0x802AB8F8-0x802AB900 (1.0f, 0.0f).
// p3dContext() with a named local, as the game TUs see it: the target frame has its slots.
#define PURE3D_P3DCONTEXT_GAME_FORM
#include "pure3d/tTextString.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tMatrixStack.h"

// Matrix stack 0 through a named result: the target frame keeps its slot (Push and Pop use it,
// the Scale call uses the plain chain). Real name unknown.
inline tMatrixStack* Stack0() { tMatrixStack* s = p3dContext()->GetMatrixStack(0); return s; }

// 0x8015E958
tTextString::tTextString(tFont* font, unsigned short* text, float scale, bool ownsText) {
    m_colour.c = 0xFFFFFFFF;
    m_font = font;
    m_font->AddRef();
    m_text = text;
    m_scale = scale;
    m_unk20 = true;
    m_ownsText = ownsText;
}

// 0x8015EA00
tTextString::~tTextString() {
    if (m_ownsText) {
        delete[] m_text;
    }
    m_font->Release();
    m_font = 0;
}

// 0x8015EA9C
void tTextString::Display() {
    if (m_scale != 1.0f) {
        Stack0()->Push();
        tMatrixStack* stack = p3dContext()->GetMatrixStack(0);
        stack->Scale(m_scale, m_scale, 1.0f);
    }
    tColour old = m_font->GetColour();
    if (old.c != m_colour.c) {
        m_font->SetColour(m_colour);
    }
    if (m_unk20) {
        m_font->Print(m_text);
    } else {
        m_font->Print((const char*)m_text);
    }
    m_font->SetColour(old);
    if (m_scale != 1.0f) {
        Stack0()->Pop();
    }
}

// 0x8015EBF8
void tTextString::GetBoundingBox(tBox3D* box) {
    box->m_low[0] = 0.0f;
    box->m_low[1] = 0.0f;
    box->m_low[2] = 0.0f;
    if (m_unk20) {
        float height = m_scale * m_font->GetTextHeight(m_text);
        box->m_high[0] = m_scale * m_font->GetBlockWidth(m_text);
        box->m_high[1] = height;
        box->m_high[2] = 0.0f;
    } else {
        float height = m_scale * m_font->GetTextHeight((const char*)m_text);
        box->m_high[0] = m_scale * m_font->GetBlockWidth((const char*)m_text);
        box->m_high[1] = height;
        box->m_high[2] = 0.0f;
    }
}

// 0x8015ECF4
void tTextString::SetFont(tFont* font) {
    m_font->Release();
    m_font = font;
    m_font->AddRef();
}

// 0x8015ED44
void tTextString::SetText(unsigned short* text, bool ownsText) {
    if (m_ownsText) {
        delete[] m_text;
    }
    m_text = text;
    m_ownsText = ownsText;
}

// 0x8015EDA0
void tTextString::SetColour(tColour colour) {
    m_colour = colour;
}
