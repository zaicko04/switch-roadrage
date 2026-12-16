#ifndef PDDI_GC_GCCONTEXT_H
#define PDDI_GC_GCCONTEXT_H

// gcContext: the GameCube pddi render context (vtable 0x80259798, 110 slots, size 0x330).
// Created by gcDevice::NewRenderContext. Real TU: gcContext + gcPrimBuffer + gcPrimStream
// (.text 0x80193550-0x801963DC, .data 0x802585F8-0x80259A34, .bss 0x8029BC38-0x8029BD20) in
// src/game/gcContext.cpp.
// It mirrors pddiBaseContext's state into GX: matrices are uploaded lazily (MarkMatrixDirty /
// LoadMatrices), lights 0-3 use GX lights 0-3 plus a specular twin in GX lights 4-7.
// The prim stream BeginPrims hands out is one static gcPrimStream (.bss 0x8029BC38).
#include "pddi/pddiBaseContext.h"
#include "pure3d/tColour.h"
#include "sdk/gx.h"
#include "sdk/os.h"

class gcContext : public pddiBaseContext {
public:
    gcContext(pddiDevice* device, pddiDisplay* display);
    virtual ~gcContext(); // 0x14

    virtual void BeginFrame();                                        // 0x18
    virtual void EndFrame();                                          // 0x1C
    virtual void SetClearColour(tColour colour);                      // 0x20
    virtual void SetClearDepth(float depth);                          // 0x28
    virtual void Clear(unsigned int bufferMask);                      // 0x38
    virtual void SetScissor(pddiRect* rect);                          // 0x6C
    virtual gcPrimStream* BeginPrims(pddiShader* shader, int primType, unsigned int format,
                                     int count);                      // 0x74
    virtual void EndPrims(gcPrimStream* stream);                      // 0x78
    virtual void DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer); // 0x7C
    virtual int GetMaxLights();                                       // 0x84 (4)
    virtual void SetAmbientLight(tColour colour);                     // 0x88
    virtual void SetCullMode(int mode);                               // 0xD0
    virtual void SetColourWrite(bool r, bool g, bool b, bool a);      // 0xD8
    virtual void EnableZBuffer(bool enable);                          // 0xE0
    virtual void SetZCompare(int compare);                            // 0xE8
    virtual void SetZWrite(bool enable);                              // 0xF0
    virtual void vfF8(float v);                                       // 0xF8 (no-op)
    virtual void vf100(float a, float b);                             // 0x100
    virtual void EnableStencilBuffer(bool enable);                    // 0x108
    virtual void SetStencilCompare(int compare);                      // 0x110
    virtual void SetStencilRef(int ref);                              // 0x118
    virtual void SetStencilMask(unsigned int mask);                   // 0x120
    virtual void SetStencilWriteMask(unsigned int mask);              // 0x128
    virtual void SetStencilOp(int failOp, int zFailOp, int zPassOp);  // 0x130
    virtual void SetAlphaRef(float ref);                              // 0x138
    virtual void vf140(int mode);                                     // 0x140
    virtual void EnableFog(bool enable);                              // 0x148
    virtual void SetFog(tColour colour, float start, float end);      // 0x150
    virtual int GetMaxTextureDimension();                             // 0x160 (1024)
    virtual pddiObject* GetExtension(unsigned int id);                // 0x174
    virtual bool VerifyExtension(unsigned int id);                    // 0x178

    // GameCube additions
    virtual void StartTiming();                                       // 0x1A4
    virtual float GetElapsedTime();                                   // 0x1A8 (ms since StartTiming)
    virtual void MarkMatrixDirty(int type);                           // 0x1AC
    virtual void LoadProjection();                                    // 0x1B0
    virtual void SetupLight(int handle);                              // 0x1B4
    virtual int vf1B8() { return m_unk108; }                          // 0x1B8 (weak 0x80195DE0)
    virtual void SetLightModulation(pddiColour diffuse, pddiColour specular,
                                    float shininess);                 // 0x1BC

    // 0x80193AD8: upload every dirty matrix (world -> position/normal matrix 0, texture
    // matrices -> GX_TEXMTX0..3). Called before drawing (gcPrimBuffer, gcPrimStream).
    void LoadMatrices();

    int m_unk104;                 // 0x104
    int m_unk108;                 // 0x108
    GXLightObj m_lights[8];       // 0x10C (0-3 diffuse, 4-7 their specular twins)
    OSTime m_timerStart;          // 0x310
    pddiColour m_diffuseMod;      // 0x318 last SetLightModulation arguments
    pddiColour m_specularMod;     // 0x31C
    float m_shininess;            // 0x320
    bool m_matrixDirty;           // 0x324
    bool m_matrixTypeDirty[8];    // 0x325
    unsigned char m_pad32D[0x3];  // 0x32D
};

#endif
