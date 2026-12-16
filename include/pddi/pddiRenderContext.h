#ifndef PDDI_PDDIRENDERCONTEXT_H
#define PDDI_PDDIRENDERCONTEXT_H

// pddiRenderContext: the pddi immediate-mode renderer (tContext +0xEC). Slot names follow the
// pddi interface order (frame, clear, matrix stack, projection, prims, lights, cull / z-buffer,
// ..., fog, state stack, extensions). Every slot is pure (the vtable 0x8025B288, 0x184 bytes, is
// zero apart from the pddiObject slots and the implicit dtor, emitted weak in pddiBaseContext's
// TU at 0x8019E81C). pddiBaseContext (pddi/pddiBaseContext.h) implements it and the GameCube
// context is gcContext (pddi/gc/gcContext.h).
// BeginPrims hands out the GameCube stream (pddi/pddiPrimStream.h) whose inline writers pure3d
// calls directly.

#include "pddi/pddiTypes.h"

class pddiRenderContext : public pddiObject {
public:
    // frame
    virtual void BeginFrame() = 0; // 0x18
    virtual void EndFrame() = 0;   // 0x1C

    // buffer clearing
    virtual void SetClearColour(tColour colour) = 0;  // 0x20
    virtual tColour GetClearColour() = 0;             // 0x24
    virtual void SetClearDepth(float depth) = 0;      // 0x28
    virtual float GetClearDepth() = 0;                // 0x2C
    virtual void SetClearStencil(int stencil) = 0;    // 0x30
    virtual int GetClearStencil() = 0;                // 0x34
    virtual void Clear(unsigned int bufferMask) = 0;  // 0x38

    // matrix stacks (type 0 = world/modelview, 1 = projection)
    virtual void IdentityMatrix(int type) = 0;                   // 0x3C
    virtual void LoadMatrix(int type, const rmt::Matrix& m) = 0; // 0x40
    virtual void PushMatrix(int type) = 0;                       // 0x44
    virtual void PopMatrix(int type) = 0;                        // 0x48
    virtual void MultMatrix(int type, const rmt::Matrix& m) = 0; // 0x4C
    virtual rmt::Matrix* GetMatrix(int type) = 0;                // 0x50

    // projection / viewport
    virtual void SetProjectionMode(int mode) = 0;                                        // 0x54
    virtual int GetProjectionMode() = 0;                                                 // 0x58
    virtual void SetViewWindow(float left, float top, float right, float bottom) = 0;   // 0x5C
    virtual void GetViewWindow(float* left, float* top, float* right, float* bottom) = 0; // 0x60
    virtual void SetProjection(float nearPlane, float farPlane, float fov, float aspect) = 0; // 0x64
    virtual void GetProjection(float* nearPlane, float* farPlane, float* fov,
                               float* aspect) = 0;                                       // 0x68
    virtual void SetScissor(pddiRect* rect) = 0;                                         // 0x6C
    virtual void GetScissor(pddiRect* rect) = 0;                                         // 0x70

    // primitives
    virtual gcPrimStream* BeginPrims(pddiShader* shader, int primType, unsigned int format,
                                     int count) = 0;                                    // 0x74
    virtual void EndPrims(gcPrimStream* stream) = 0;                                    // 0x78
    virtual void DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer) = 0;        // 0x7C
    virtual void DrawString(const char* text, int x, int y, tColour colour) = 0;        // 0x80
    virtual int GetMaxLights() = 0;                                                     // 0x84

    // lighting
    virtual void SetAmbientLight(tColour colour) = 0;                             // 0x88
    virtual tColour GetAmbientLight() = 0;                                        // 0x8C
    virtual void EnableLight(int handle, bool enable) = 0;                        // 0x90
    virtual bool IsLightEnabled(int handle) = 0;                                  // 0x94
    virtual void SetLightType(int handle, int type) = 0;                          // 0x98
    virtual int GetLightType(int handle) = 0;                                     // 0x9C
    virtual void SetLightColour(int handle, tColour colour) = 0;                  // 0xA0
    virtual tColour GetLightColour(int handle) = 0;                               // 0xA4
    virtual void SetLightPosition(int handle, const rmt::Vector& position) = 0;   // 0xA8
    virtual void GetLightPosition(int handle, rmt::Vector* position) = 0;         // 0xAC
    virtual void SetLightDirection(int handle, const rmt::Vector& direction) = 0; // 0xB0
    virtual void GetLightDirection(int handle, rmt::Vector* direction) = 0;       // 0xB4
    virtual void SetLightRange(int handle, float range) = 0;                      // 0xB8
    virtual float GetLightRange(int handle) = 0;                                  // 0xBC
    virtual void SetLightAttenuation(int handle, float c, float l, float q) = 0;  // 0xC0
    virtual void GetLightAttenuation(int handle, float* c, float* l, float* q) = 0; // 0xC4
    virtual void SetLightCone(int handle, float phi, float theta, float falloff) = 0; // 0xC8
    virtual void GetLightCone(int handle, float* phi, float* theta, float* falloff) = 0; // 0xCC

    // culling, colour write, z-buffer
    virtual void SetCullMode(int mode) = 0;                           // 0xD0
    virtual int GetCullMode() = 0;                                    // 0xD4
    virtual void SetColourWrite(bool r, bool g, bool b, bool a) = 0;  // 0xD8
    virtual void GetColourWrite(bool* r, bool* g, bool* b, bool* a) = 0; // 0xDC
    virtual void EnableZBuffer(bool enable) = 0;                      // 0xE0
    virtual bool IsZBufferEnabled() = 0;                              // 0xE4
    virtual void SetZCompare(int compare) = 0;                        // 0xE8
    virtual int GetZCompare() = 0;                                    // 0xEC
    virtual void SetZWrite(bool enable) = 0;                          // 0xF0
    virtual bool GetZWrite() = 0;                                     // 0xF4
    virtual void vfF8(float v) = 0;                                   // 0xF8 (view state +0xAC)
    virtual float vfFC() = 0;                                         // 0xFC
    virtual void vf100(float a, float b) = 0;                         // 0x100 (view state +0xB0)
    virtual void vf104(float* a, float* b) = 0;                       // 0x104

    // stencil
    virtual void EnableStencilBuffer(bool enable) = 0;                // 0x108
    virtual bool IsStencilBufferEnabled() = 0;                        // 0x10C
    virtual void SetStencilCompare(int compare) = 0;                  // 0x110
    virtual int GetStencilCompare() = 0;                              // 0x114
    virtual void SetStencilRef(int ref) = 0;                          // 0x118
    virtual int GetStencilRef() = 0;                                  // 0x11C
    virtual void SetStencilMask(unsigned int mask) = 0;               // 0x120
    virtual unsigned int GetStencilMask() = 0;                        // 0x124
    virtual void SetStencilWriteMask(unsigned int mask) = 0;          // 0x128
    virtual unsigned int GetStencilWriteMask() = 0;                   // 0x12C
    virtual void SetStencilOp(int failOp, int zFailOp, int zPassOp) = 0; // 0x130
    virtual void GetStencilOp(int* failOp, int* zFailOp, int* zPassOp) = 0; // 0x134

    // alpha test
    virtual void SetAlphaRef(float ref) = 0; // 0x138
    virtual float GetAlphaRef() = 0;         // 0x13C
    virtual void vf140(int mode) = 0;        // 0x140 (pddiRenderState +0x14)
    virtual int vf144() = 0;                 // 0x144

    // fog
    virtual void EnableFog(bool enable) = 0;                                  // 0x148
    virtual bool IsFogEnabled() = 0;                                          // 0x14C
    virtual void SetFog(tColour colour, float nearPlane, float farPlane) = 0; // 0x150
    virtual void GetFog(pddiColour* colour, float* start, float* end) = 0;   // 0x154

    // statistics
    virtual int GetIntStat(int stat) = 0;      // 0x158
    virtual float GetFloatStat(int stat) = 0;  // 0x15C
    virtual int GetMaxTextureDimension() = 0;  // 0x160
    virtual void EnableStats(bool enable) = 0; // 0x164
    virtual bool IsStatsEnabled() = 0;         // 0x168

    // state stack (mask: 1 render, 2 view, 4 lighting, 8 fog, 0x10 stencil)
    virtual void PushState(int state) = 0; // 0x16C
    virtual void PopState(int state) = 0;  // 0x170

    // misc
    virtual pddiObject* GetExtension(unsigned int id) = 0; // 0x174
    virtual bool VerifyExtension(unsigned int id) = 0;     // 0x178
    virtual void vf17C() = 0;                              // 0x17C (pddiBaseContext: inline, empty)
    virtual int vf180() = 0;                               // 0x180 (pddiBaseContext: inline, returns 0)
};

#endif
