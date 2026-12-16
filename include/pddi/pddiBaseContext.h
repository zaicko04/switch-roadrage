#ifndef PDDI_PDDIBASECONTEXT_H
#define PDDI_PDDIBASECONTEXT_H

// pddiBaseContext: the portable part of every pddi render context (vtable 0x8025AFA4, size 0x104,
// TU game/pddiBaseContext.cpp, .text 0x8019E218-0x801A0D4C incl. the state blocks' Apply,
// .data 0x8025AF40-0x8025B4DC). It keeps the render state (matrix stacks, view / render /
// lighting / fog / stencil state blocks and their push/pop stacks, frame statistics) and forwards
// the hardware work to the platform context (gcContext) through the pure virtuals at 0x1A4-0x1B4.
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiRenderState.h"
#include "radmath/matrix.hpp"

class pddiDebugFont;

class pddiBaseContext : public pddiRenderContext {
public:
    pddiBaseContext(pddiDisplay* display, pddiDevice* device); // 0x8019E6EC
    virtual ~pddiBaseContext();                                // 0x14

    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void SetClearColour(tColour colour);
    virtual tColour GetClearColour();
    virtual void SetClearDepth(float depth);
    virtual float GetClearDepth();
    virtual void SetClearStencil(int stencil);
    virtual int GetClearStencil();
    virtual void Clear(unsigned int bufferMask);

    virtual void IdentityMatrix(int type);
    virtual void LoadMatrix(int type, const rmt::Matrix& m);
    virtual void PushMatrix(int type);
    virtual void PopMatrix(int type);
    virtual void MultMatrix(int type, const rmt::Matrix& m);
    virtual rmt::Matrix* GetMatrix(int type);

    virtual void SetProjectionMode(int mode);
    virtual int GetProjectionMode();
    virtual void SetViewWindow(float left, float top, float right, float bottom);
    virtual void GetViewWindow(float* left, float* top, float* right, float* bottom);
    virtual void SetProjection(float nearPlane, float farPlane, float fov, float aspect);
    virtual void GetProjection(float* nearPlane, float* farPlane, float* fov, float* aspect);
    virtual void SetScissor(pddiRect* rect);
    virtual void GetScissor(pddiRect* rect);

    virtual gcPrimStream* BeginPrims(pddiShader* shader, int primType, unsigned int format,
                                     int count);
    virtual void EndPrims(gcPrimStream* stream);
    virtual void DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer);
    virtual void DrawString(const char* text, int x, int y, tColour colour);
    virtual int GetMaxLights();

    virtual void SetAmbientLight(tColour colour);
    virtual tColour GetAmbientLight();
    virtual void EnableLight(int handle, bool enable);
    virtual bool IsLightEnabled(int handle);
    virtual void SetLightType(int handle, int type);
    virtual int GetLightType(int handle);
    virtual void SetLightColour(int handle, tColour colour);
    virtual tColour GetLightColour(int handle);
    virtual void SetLightPosition(int handle, const rmt::Vector& position);
    virtual void GetLightPosition(int handle, rmt::Vector* position);
    virtual void SetLightDirection(int handle, const rmt::Vector& direction);
    virtual void GetLightDirection(int handle, rmt::Vector* direction);
    virtual void SetLightRange(int handle, float range);
    virtual float GetLightRange(int handle);
    virtual void SetLightAttenuation(int handle, float c, float l, float q);
    virtual void GetLightAttenuation(int handle, float* c, float* l, float* q);
    virtual void SetLightCone(int handle, float phi, float theta, float falloff);
    virtual void GetLightCone(int handle, float* phi, float* theta, float* falloff);

    virtual void SetCullMode(int mode);
    virtual int GetCullMode();
    virtual void SetColourWrite(bool r, bool g, bool b, bool a);
    virtual void GetColourWrite(bool* r, bool* g, bool* b, bool* a);
    virtual void EnableZBuffer(bool enable);
    virtual bool IsZBufferEnabled();
    virtual void SetZCompare(int compare);
    virtual int GetZCompare();
    virtual void SetZWrite(bool enable);
    virtual bool GetZWrite();
    virtual void vfF8(float v);
    virtual float vfFC();
    virtual void vf100(float a, float b);
    virtual void vf104(float* a, float* b);
    virtual void EnableStencilBuffer(bool enable);
    virtual bool IsStencilBufferEnabled();
    virtual void SetStencilCompare(int compare);
    virtual int GetStencilCompare();
    virtual void SetStencilRef(int ref);
    virtual int GetStencilRef();
    virtual void SetStencilMask(unsigned int mask);
    virtual unsigned int GetStencilMask();
    virtual void SetStencilWriteMask(unsigned int mask);
    virtual unsigned int GetStencilWriteMask();
    virtual void SetStencilOp(int failOp, int zFailOp, int zPassOp);
    virtual void GetStencilOp(int* failOp, int* zFailOp, int* zPassOp);
    virtual void SetAlphaRef(float ref);
    virtual float GetAlphaRef();
    virtual void vf140(int mode);
    virtual int vf144();
    virtual void EnableFog(bool enable);
    virtual bool IsFogEnabled();
    virtual void SetFog(tColour colour, float start, float end);
    virtual void GetFog(pddiColour* colour, float* start, float* end);
    virtual int GetIntStat(int stat);
    virtual float GetFloatStat(int stat);
    virtual void EnableStats(bool enable);
    virtual bool IsStatsEnabled();
    virtual void PushState(int mask);
    virtual void PopState(int mask);
    virtual pddiObject* GetExtension(unsigned int id);
    virtual bool VerifyExtension(unsigned int id);
    virtual void vf17C() {}             // 0x17C (weak 0x80195DE8)
    virtual int vf180() { return 0; }   // 0x180 (weak 0x80195DEC)

    // Added by pddiBaseContext.
    virtual void ScaleMatrix(int type, float x, float y, float z); // 0x184
    virtual void vf188();                       // 0x188 DefaultState: reset every state block
    virtual void CreateMatrixStacks();          // 0x18C
    virtual void CreateStateStacks();           // 0x190
    virtual void SyncState(unsigned int mask);  // 0x194 Apply the masked state blocks
    virtual void ResetStats();                  // 0x198
    virtual void ComputeStats();                // 0x19C
    virtual void DisplayStats();                // 0x1A0
    virtual void StartTiming() = 0;             // 0x1A4
    virtual float GetElapsedTime() = 0;         // 0x1A8 (ms since StartTiming)
    virtual void MarkMatrixDirty(int type) = 0; // 0x1AC
    virtual void LoadProjection() = 0;          // 0x1B0
    virtual void SetupLight(int handle) = 0;    // 0x1B4

    pddiDisplay* m_display;                      // 0xC
    pddiDevice* m_device;                        // 0x10
    unsigned int m_frameCount;                   // 0x14
    int m_inFrame;                               // 0x18
    int m_unk1C;                                 // 0x1C
    pddiMatrixStack* m_matrixStack[5];           // 0x20 (world, then the texture matrices)
    pddiStack<pddiViewState>* m_viewStack;       // 0x34
    pddiStack<pddiRenderState>* m_renderStack;   // 0x38
    pddiStack<pddiLightingState>* m_lightStack;  // 0x3C
    pddiStack<pddiFogState>* m_fogStack;         // 0x40
    pddiStack<pddiStencilState>* m_stencilStack; // 0x44
    pddiViewState* m_viewState;                  // 0x48
    pddiRenderState* m_renderState;              // 0x4C
    pddiLightingState* m_lightState;             // 0x50
    pddiFogState* m_fogState;                    // 0x54
    pddiStencilState* m_stencilState;            // 0x58
    float m_stats[36];                           // 0x5C (0 frame count, 1 last frame ms, ...)
    unsigned char m_unkEC[0x10];                 // 0xEC
    pddiDebugFont* m_text;                       // 0xFC DrawString's font (pddi/pddiDebugFont.h)
    bool m_unk100;                               // 0x100 stats enabled
    bool m_unk101;                               // 0x101 inside DrawString
    unsigned char m_pad102[0x2];                 // 0x102
};

#endif
