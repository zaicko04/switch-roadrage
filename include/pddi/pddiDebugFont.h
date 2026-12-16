#ifndef PDDI_PDDIDEBUGFONT_H
#define PDDI_PDDIDEBUGFONT_H

// pddi debug stroke font (Hershey-style strokes), the font pddiBaseContext::DrawString renders
// with (pddiBaseContext +0xFC, created on first use). TU game/pddiDebugFont.cpp:
// .text 0x801A18F4-0x801A1D94, .data 0x8025BAC0-0x8025C670 (stroke data, glyph table).
#include "pddi/pddiTypes.h"
#include "pure3d/tColour.h"

// size 0x8
class pddiDebugFont {
public:
    pddiDebugFont(pddiDevice* device, pddiRenderContext* context); // 0x801A18F4
    ~pddiDebugFont();                                              // 0x801A1948
    void Release();                                                // 0x801A199C
    void Draw(const char* text, int x, int y, float z, tColour colour); // 0x801A19E8

    pddiRenderContext* m_context; // 0x0
    pddiShader* m_shader;         // 0x4
};

#endif
