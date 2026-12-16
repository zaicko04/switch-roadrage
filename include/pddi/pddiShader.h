#ifndef PDDI_PDDISHADER_H
#define PDDI_PDDISHADER_H

// pddiShader: a pddi material instance (tShader +0x10). Parameters are set by 4-char ids.
#include "pddi/pddiTypes.h"

// vtable 0x8025A7E8 (0x38 bytes, weak): the pddiObject slots, the dtor and eight pure slots.
// SetPass / SetupShader / EndShader (0x38-0x40) and the parameter tables belong to
// pddiBaseShader (pddi/pddiBaseShader.h).
class pddiShader : public pddiObject {
public:
    pddiShader() {}
    virtual ~pddiShader() {} // 0x14 (inline: the shaders' dtors reset the vtable, then ~pddiObject)
    virtual const char* GetType() = 0;                                        // 0x18 ("lightmap", ...)
    virtual int SetTexture(unsigned int param, pddiTexture* texture) = 0;    // 0x1C
    virtual int SetInt(unsigned int param, int value) = 0;                   // 0x20
    virtual int SetFloat(unsigned int param, float value) = 0;               // 0x24
    virtual int SetColour(unsigned int param, pddiColour colour) = 0;        // 0x28
    virtual int SetVector(unsigned int param, const rmt::Vector& value) = 0; // 0x2C
    virtual int SetMatrix(unsigned int param, const rmt::Matrix& value) = 0; // 0x30
    virtual int GetPasses() = 0;                                              // 0x34

    // Identifies the shader setup; the GameCube context skips SetupShader when the same id is
    // already current (gcContext.cpp, lbl_802A70A0).
    unsigned int m_id; // 0xC
};

#endif

// pure3d/tShader.h's inline setters forward to this class: compile them now if tShader is declared.
#ifdef PURE3D_TSHADER_H
#include "pure3d/tShader.h"
#endif
