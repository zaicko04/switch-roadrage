// UNIT-NOTE: real TU = pddi's base context (pddi/base/basecontext.cpp): .text 0x8019E218-0x801A0D4C
// (the five pddi state blocks' Apply, then pddiBaseContext).
// .data 0x8025AF40-0x8025B4DC (DisplayStats format, RTTI names, vtables of pddiBaseContext, the
// pddiStack<T> / pddiMatrixStack templates, pddiRenderContext and the five state blocks),
// .sdata2 0x802ABCB8-0x802ABCE8. No .bss / .ctors (GetExtension returns another TU's .bss object).
// game/ flags (-fp_contract off) are right for it (no fused multiply-adds).
#include "pddi/pddiBaseContext.h"
#include "pddi/pddiDisplay.h"
#include "pddi/pddiDevice.h"
#include "pure3d/tColour.h"

extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" int sprintf(char* s, const char* format, ...);

#include "pddi/pddiDebugFont.h"

#include "pddi/pddiBaseShader.h"

// The memory-registration extension GetExtension(0x100) hands out (.bss, another TU).
extern "C" char lbl_8029FE74[];

// @rename 0x8019E81C __dt__17pddiRenderContextFv
// @rename 0x8019EA14 __dt__29pddiStack<16pddiStencilState>Fv
// @rename 0x8019EA78 __dt__25pddiStack<12pddiFogState>Fv
// @rename 0x8019EADC __dt__30pddiStack<17pddiLightingState>Fv
// @rename 0x8019EB40 __dt__28pddiStack<15pddiRenderState>Fv
// @rename 0x8019EBA4 __dt__26pddiStack<13pddiViewState>Fv
// @rename 0x8019EC08 __dt__15pddiMatrixStackFv
// @rename 0x8019F28C __ct__16pddiStencilStateFv
// @rename 0x8019F2A8 __ct__12pddiFogStateFv
// @rename 0x8019F2C4 __ct__17pddiLightingStateFv
// @rename 0x8019F324 __ct__9pddiLightFv
// @rename 0x8019F328 __ct__15pddiRenderStateFv
// @rename 0x8019F344 __ct__13pddiViewStateFv
// @rename 0x8019F6F4 __dt__23pddiStack<10pddiMatrix>Fv
// @rename 0x801A0A60 __as__13pddiViewStateFRC13pddiViewState
// @rename 0x801A0B20 __as__15pddiRenderStateFRC15pddiRenderState

// 0x8019E218
void pddiRenderState::Apply(pddiRenderContext* context) {
    context->SetCullMode(m_cullMode);
    context->SetColourWrite(m_colourWriteR, m_colourWriteG, m_colourWriteB, m_colourWriteA);
    context->EnableZBuffer(m_zBuffer);
    context->SetZCompare(m_zCompare);
    context->SetZWrite(m_zWrite);
    context->vf140(m_unk14);
    context->SetAlphaRef(m_alphaRef);
}

// 0x8019E300
void pddiViewState::Apply(pddiRenderContext* context) {
    context->SetClearColour(*(tColour*)&m_clearColour);
    context->SetClearDepth(m_clearDepth);
    context->SetClearStencil(m_unkC);
    context->SetProjectionMode(m_projectionMode);
    context->SetViewWindow(m_window.left, m_window.top, m_window.right, m_window.bottom);
    context->SetProjection(m_camera.nearPlane, m_camera.farPlane, m_camera.fov, m_camera.aspect);
    context->vfF8(m_unkAC);
    context->vf100(m_unkB0.a, m_unkB0.b);
    context->SetScissor(&m_scissor);
}

// 0x8019E430
void pddiLightingState::Apply(pddiRenderContext* context) {
    context->SetAmbientLight(*(tColour*)&m_ambient);
    for (int i = 0; i < 4; i++) {
        context->EnableLight(i, lights[i].enabled);
        context->SetLightType(i, lights[i].type);
        context->SetLightColour(i, *(tColour*)&lights[i].colour);
        context->SetLightDirection(i, lights[i].direction);
        context->SetLightPosition(i, lights[i].position);
        context->SetLightRange(i, lights[i].range);
        context->SetLightAttenuation(i, lights[i].attenuation[0], lights[i].attenuation[1],
                                     lights[i].attenuation[2]);
        context->SetLightCone(i, lights[i].phi, lights[i].theta, lights[i].falloff);
    }
}

// 0x8019E5AC
void pddiFogState::Apply(pddiRenderContext* context) {
    context->EnableFog(m_enabled);
    context->SetFog(*(tColour*)&m_colour, m_start, m_end);
}

// 0x8019E620
void pddiStencilState::Apply(pddiRenderContext* context) {
    context->EnableStencilBuffer(m_enabled);
    context->SetStencilCompare(m_compare);
    context->SetStencilRef(m_ref);
    context->SetStencilMask(m_mask);
    context->SetStencilWriteMask(m_mask);
    context->SetStencilOp(m_failOp, m_zFailOp, m_zPassOp);
}

// 0x8019E6EC
pddiBaseContext::pddiBaseContext(pddiDisplay* display, pddiDevice* device) {
    m_display = display;
    m_display->AddRef();
    m_device = device;
    m_device->AddRef();

    memset(&m_frameCount, 0, 0x48);

    CreateMatrixStacks();
    CreateStateStacks();

    m_text = 0;
    m_unk100 = false;
    m_unk101 = false;

    m_stats[8] = 0.0f;
    m_stats[9] = 0.0f;
    m_stats[24] = 0.0f;
    m_stats[25] = 0.0f;
    m_stats[26] = 0.0f;
    m_stats[27] = 0.0f;
    m_stats[28] = 0.0f;
    m_stats[29] = 0.0f;
    m_stats[30] = 0.0f;
    m_stats[31] = 0.0f;
    m_stats[32] = 0.0f;
    m_stats[33] = 0.0f;
    m_stats[34] = 0.0f;
    m_stats[35] = 0.0f;
    ResetStats();
}

// 0x8019E880
pddiBaseContext::~pddiBaseContext() {
    m_device->Release();
    m_display->Release();

    for (int i = 0; i < 5; i++) {
        delete m_matrixStack[i];
    }
    delete m_viewStack;
    delete m_renderStack;
    delete m_lightStack;
    delete m_fogStack;
    delete m_stencilStack;

    delete m_text;
}

// 0x8019EC78
void pddiBaseContext::vf188() {
    m_viewState->m_clearColour = 0xFF000000;
    m_viewState->m_clearDepth = 1.0f;
    m_viewState->m_unkC = 0;
    m_viewState->m_projectionMode = 0;
    m_viewState->m_window.Set(0.0f, 0.0f, 1.0f, 1.0f);
    m_viewState->m_camera.Set(1.0f, 1000.0f, 90.0f, 1.333f);
    m_viewState->m_unkAC = 0.0f;
    m_viewState->m_unkB0.a = 0.0f;
    m_viewState->m_unkB0.b = 1.0f;
    pddiRect* scissor = &m_viewState->m_scissor;
    scissor->left = 0;
    scissor->top = 0;
    scissor->right = 320;
    scissor->bottom = 200;
    memset(&m_viewState->m_unk34, 0, sizeof(m_viewState->m_unk34));

    m_renderState->m_zBuffer = true;
    m_renderState->m_colourWriteR = true;
    m_renderState->m_colourWriteG = true;
    m_renderState->m_colourWriteB = true;
    m_renderState->m_colourWriteA = true;
    m_renderState->m_cullMode = 1;
    m_renderState->m_zCompare = 3;
    m_renderState->m_zWrite = true;
    m_renderState->m_unk14 = 0;
    m_renderState->m_alphaRef = 0.5f;

    pddiRect unused; // never used; the original frame reserves it
    m_lightState->m_ambient = 0xFF101010;
    for (int i = 0; i < 4; i++) {
        m_lightState->lights[i].enabled = false;
        m_lightState->lights[i].type = 0;
        m_lightState->lights[i].colour = 0xFFFFFFFF;
        m_lightState->lights[i].position.Set(0.0f, 0.0f, 1.0f);
        m_lightState->lights[i].m_unkC.Set(0.0f, 0.0f, 0.0f);
        m_lightState->lights[i].direction.Set(0.0f, 0.0f, 1.0f);
        m_lightState->lights[i].m_unk24.Set(0.0f, 0.0f, 0.0f);
        m_lightState->lights[i].range = 1000000.0f;
        m_lightState->lights[i].attenuation[0] = 1.0f;
        m_lightState->lights[i].attenuation[1] = 0.0f;
        m_lightState->lights[i].attenuation[2] = 0.0f;
        m_lightState->lights[i].phi = 0.0f;
        m_lightState->lights[i].theta = 0.0f;
        m_lightState->lights[i].falloff = 0.0f;
    }

    m_fogState->m_enabled = false;
    m_fogState->m_colour = 0xFFFFFFFF;
    m_fogState->m_start = 0.0f;
    m_fogState->m_end = 1000.0f;

    m_stencilState->m_enabled = false;
    m_stencilState->m_compare = 1;
    m_stencilState->m_ref = 0;
    m_stencilState->m_mask = 0xFFFFFFFF;
    m_stencilState->m_writeMask = 0xFFFFFFFF;
    m_stencilState->m_failOp = 0;
    m_stencilState->m_zFailOp = 0;
    m_stencilState->m_zPassOp = 0;

    SyncState(0xFFFFFFFF);
}

// 0x8019EF50
void pddiBaseContext::SyncState(unsigned int mask) {
    if (mask & 2) {
        m_viewState->Apply(this);
    }
    if (mask & 1) {
        m_renderState->Apply(this);
    }
    if (mask & 4) {
        m_lightState->Apply(this);
    }
    if (mask & 8) {
        m_fogState->Apply(this);
    }
    if (mask & 0x10) {
        m_stencilState->Apply(this);
    }
}

// 0x8019F024
void pddiBaseContext::CreateStateStacks() {
    m_viewStack = new pddiStack<pddiViewState>(4);
    m_viewState = m_viewStack->Top();
    m_renderStack = new pddiStack<pddiRenderState>(4);
    m_renderState = m_renderStack->Top();
    m_lightStack = new pddiStack<pddiLightingState>(4);
    m_lightState = m_lightStack->Top();
    m_fogStack = new pddiStack<pddiFogState>(4);
    m_fogState = m_fogStack->Top();
    m_stencilStack = new pddiStack<pddiStencilState>(4);
    m_stencilState = m_stencilStack->Top();
}

// 0x8019F360
void pddiBaseContext::ResetStats() {
    m_stats[2] = 0.0f;
    m_stats[3] = 0.0f;
    m_stats[4] = 0.0f;
    m_stats[5] = 0.0f;
    m_stats[6] = 0.0f;
    m_stats[7] = 0.0f;
    m_stats[10] = 0.0f;
    m_stats[11] = 0.0f;
    m_stats[12] = 0.0f;
    m_stats[13] = 0.0f;
    m_stats[14] = 0.0f;
    m_stats[15] = 0.0f;
    m_stats[16] = 0.0f;
    m_stats[17] = 0.0f;
    m_stats[18] = 0.0f;
    m_stats[19] = 0.0f;
    m_stats[20] = 0.0f;
    m_stats[21] = 0.0f;
    m_stats[22] = 0.0f;
    m_stats[23] = 0.0f;
}

// 0x8019F3B8
void pddiBaseContext::ComputeStats() {
    m_stats[7] = m_stats[6] > 0.0f ? (m_stats[2] + m_stats[4]) / m_stats[6] : 0.0f;
    m_stats[13] = m_stats[12] > 0.0f ? m_stats[10] / m_stats[12] : 0.0f;
}

// 0x8019F3FC
void pddiBaseContext::CreateMatrixStacks() {
    m_matrixStack[0] = new pddiMatrixStack(32);
    m_matrixStack[1] = new pddiMatrixStack(2);
    m_matrixStack[2] = new pddiMatrixStack(2);
    m_matrixStack[3] = new pddiMatrixStack(2);
    m_matrixStack[4] = new pddiMatrixStack(2);
}

// 0x8019F6A8
void pddiMatrix::Identity() {
    m[0][0] = 1.0f;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 1.0f;
    m[2][3] = 0.0f;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 0.0f;
    m[3][3] = 1.0f;
}

// 0x8019F754
void pddiBaseContext::DisplayStats() {
    char buffer[128];
    sprintf(buffer, "%.2fms (%2.0ffps)", m_stats[1], 1000.0f / m_stats[1]);
    DrawString(buffer, 10, 25, tColour(20, 20, 20));
    DrawString(buffer, 9, 24, tColour(150, 150, 150));
}

// 0x8019F80C
void pddiBaseContext::BeginFrame() {
    m_inFrame = 1;
    m_frameCount++;
    m_stats[0] = m_frameCount;
    m_stats[1] = GetElapsedTime();
    StartTiming();
}

// 0x8019F890
void pddiBaseContext::EndFrame() {
    if (m_unk100) {
        ComputeStats();
        DisplayStats();
    }
    m_inFrame = 0;
}

// 0x8019F8F4
void pddiBaseContext::SetClearColour(tColour colour) {
    *(tColour*)&m_viewState->m_clearColour = colour;
}

// 0x8019F904
tColour pddiBaseContext::GetClearColour() {
    return m_viewState->m_clearColour;
}

// 0x8019F914
void pddiBaseContext::SetClearDepth(float depth) {
    m_viewState->m_clearDepth = depth;
}

// 0x8019F920
float pddiBaseContext::GetClearDepth() {
    return m_viewState->m_clearDepth;
}

// 0x8019F92C
void pddiBaseContext::SetClearStencil(int stencil) {
    m_viewState->m_unkC = stencil;
}

// 0x8019F938
int pddiBaseContext::GetClearStencil() {
    return m_viewState->m_unkC;
}

// 0x8019F944
void pddiBaseContext::Clear(unsigned int bufferMask) {}

// 0x8019F948
void pddiBaseContext::IdentityMatrix(int type) {
    pddiMatrixStack* stack = m_matrixStack[type];
    stack->m_stack[stack->m_top].Identity();
    MarkMatrixDirty(type);
}

// 0x8019F9B4
void pddiBaseContext::LoadMatrix(int type, const rmt::Matrix& m) {
    *m_matrixStack[type]->Top() = m;
    MarkMatrixDirty(type);
}

// 0x8019FA7C
void pddiBaseContext::PushMatrix(int type) {
    m_matrixStack[type]->Push();
}

// 0x8019FB28
void pddiBaseContext::PopMatrix(int type) {
    m_matrixStack[type]->Pop();
    MarkMatrixDirty(type);
}

// 0x8019FB6C
void pddiBaseContext::MultMatrix(int type, const rmt::Matrix& m) {
    pddiMatrixStack* stack = m_matrixStack[type];
    pddiMatrix result;
    fn_801A0E9C(&m, stack->Top(), (rmt::Matrix*)&result);
    stack->m_stack[stack->m_top] = result;
    MarkMatrixDirty(type);
}

// 0x8019FC78
void pddiBaseContext::ScaleMatrix(int type, float x, float y, float z) {
    pddiMatrix scale;
    pddiMatrix result;
    scale.m[0][0] = 1.0f;
    scale.m[0][1] = 0.0f;
    scale.m[0][2] = 0.0f;
    scale.m[0][3] = 0.0f;
    scale.m[1][0] = 0.0f;
    scale.m[1][1] = 1.0f;
    scale.m[1][2] = 0.0f;
    scale.m[1][3] = 0.0f;
    scale.m[2][0] = 0.0f;
    scale.m[2][1] = 0.0f;
    scale.m[2][2] = 1.0f;
    scale.m[2][3] = 0.0f;
    scale.m[3][0] = 0.0f;
    scale.m[3][1] = 0.0f;
    scale.m[3][2] = 0.0f;
    scale.m[3][3] = 1.0f;
    scale.m[0][0] = x;
    scale.m[1][1] = y;
    scale.m[2][2] = z;
    pddiMatrixStack* stack = m_matrixStack[type];
    fn_801A0E9C((rmt::Matrix*)&scale, stack->Top(), (rmt::Matrix*)&result);
    stack->m_stack[stack->m_top] = result;
    MarkMatrixDirty(type);
}

// 0x8019FDD8
rmt::Matrix* pddiBaseContext::GetMatrix(int type) {
    return m_matrixStack[type]->Top();
}

// 0x8019FDF8
void pddiBaseContext::SetProjectionMode(int mode) {
    m_viewState->m_projectionMode = mode;
    LoadProjection();
}

// 0x8019FE2C
int pddiBaseContext::GetProjectionMode() {
    return m_viewState->m_projectionMode;
}

// 0x8019FE38
void pddiBaseContext::SetViewWindow(float left, float top, float right, float bottom) {
    float* window = &m_viewState->m_window.left;
    window[0] = left;
    window[1] = top;
    window[2] = right;
    window[3] = bottom;
    LoadProjection();
}

// 0x8019FE78
void pddiBaseContext::GetViewWindow(float* left, float* top, float* right, float* bottom) {
    *left = m_viewState->m_window.left;
    *top = m_viewState->m_window.top;
    *right = m_viewState->m_window.right;
    *bottom = m_viewState->m_window.bottom;
}

// 0x8019FEAC
void pddiBaseContext::SetProjection(float nearPlane, float farPlane, float fov, float aspect) {
    float* camera = &m_viewState->m_camera.nearPlane;
    camera[0] = nearPlane;
    camera[1] = farPlane;
    camera[2] = fov;
    camera[3] = aspect;
    LoadProjection();
}

// 0x8019FEEC
void pddiBaseContext::GetProjection(float* nearPlane, float* farPlane, float* fov, float* aspect) {
    *nearPlane = m_viewState->m_camera.nearPlane;
    *farPlane = m_viewState->m_camera.farPlane;
    *fov = m_viewState->m_camera.fov;
    *aspect = m_viewState->m_camera.aspect;
}

// 0x8019FF20
void pddiBaseContext::SetScissor(pddiRect* rect) {
    m_viewState->m_scissor = *rect;
}

// 0x8019FF48
void pddiBaseContext::GetScissor(pddiRect* rect) {
    *rect = m_viewState->m_scissor;
}

// 0x8019FF70
gcPrimStream* pddiBaseContext::BeginPrims(pddiShader* shader, int primType, unsigned int format,
                                          int count) {
    return 0;
}

// 0x8019FF78
void pddiBaseContext::EndPrims(gcPrimStream* stream) {}

// 0x8019FF7C
void pddiBaseContext::DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer) {}

// 0x8019FF80
// NONMATCHING: register allocation only (font pointer r29 vs r30) and the tColour temp sits at
// sp+0x5C in the original vs sp+0x1C here; frame size and every instruction match otherwise.
void pddiBaseContext::DrawString(const char* text, int x, int y, tColour colour) {
    m_unk101 = true;
    if (m_text == 0) {
        pddiDebugFont* font = new pddiDebugFont(m_device, this);
        m_text = font;
    }
    int mode = GetProjectionMode();
    pddiRect scissor;
    GetScissor(&scissor);
    int height = m_display->GetHeight();
    int width = m_display->GetWidth();
    pddiRect full;
    full.left = 0;
    full.top = 0;
    full.right = width;
    full.bottom = height;
    pddiMatrix unused[2]; // never used; matches the original frame size
    SetScissor(&full);
    SetProjectionMode(2);
    PushMatrix(0);
    IdentityMatrix(0);
    m_text->Draw(text, x, y, 0.0001f + m_viewState->m_camera.nearPlane, colour);
    PopMatrix(0);
    SetScissor(&scissor);
    SetProjectionMode(mode);
    m_unk101 = false;
}

// 0x801A0140
int pddiBaseContext::GetMaxLights() {
    return 4;
}

// 0x801A0148
void pddiBaseContext::SetAmbientLight(tColour colour) {
    *(tColour*)&m_lightState->m_ambient = colour;
}

// 0x801A0158
tColour pddiBaseContext::GetAmbientLight() {
    return m_lightState->m_ambient;
}

// 0x801A0168
void pddiBaseContext::EnableLight(int handle, bool enable) {
    if (handle < 4) {
        m_lightState->lights[handle].enabled = enable;
    }
}

// 0x801A0184
bool pddiBaseContext::IsLightEnabled(int handle) {
    if (handle < 4) {
        return m_lightState->lights[handle].enabled;
    }
    return false;
}

// 0x801A01A8
void pddiBaseContext::SetLightType(int handle, int type) {
    if (handle < 4) {
        m_lightState->lights[handle].type = type;
        SetupLight(handle);
    }
}

// 0x801A01EC
int pddiBaseContext::GetLightType(int handle) {
    if (handle < 4) {
        return m_lightState->lights[handle].type;
    }
    return 0;
}

// 0x801A0210
// NONMATCHING: register allocation only (mulli into r6/r7 vs r0/r6, load order of the colour
// word); every tried form (local copy, pddiLight*, struct copy) is equal or worse.
void pddiBaseContext::SetLightColour(int handle, tColour colour) {
    if (handle < 4) {
        m_lightState->lights[handle].colour = colour.c;
        SetupLight(handle);
    }
}

// 0x801A0258
tColour pddiBaseContext::GetLightColour(int handle) {
    if (handle < 4) {
        return *(tColour*)&m_lightState->lights[handle].colour;
    }
    return 0;
}

// 0x801A0284
void pddiBaseContext::SetLightPosition(int handle, const rmt::Vector& position) {
    if (handle < 4) {
        m_lightState->lights[handle].position = position;
        SetupLight(handle);
    }
}

// 0x801A02DC
void pddiBaseContext::GetLightPosition(int handle, rmt::Vector* position) {
    if (handle < 4) {
        *position = m_lightState->lights[handle].position;
        return;
    }
    position->x = position->y = position->z = 0.0f;
}

// 0x801A0320
void pddiBaseContext::SetLightDirection(int handle, const rmt::Vector& direction) {
    if (handle < 4) {
        m_lightState->lights[handle].direction = direction;
        SetupLight(handle);
    }
}

// 0x801A0378
void pddiBaseContext::GetLightDirection(int handle, rmt::Vector* direction) {
    if (handle < 4) {
        *direction = m_lightState->lights[handle].direction;
        return;
    }
    direction->x = direction->y = direction->z = 0.0f;
}

// 0x801A03BC
void pddiBaseContext::SetLightRange(int handle, float range) {
    if (handle < 4) {
        m_lightState->lights[handle].range = range;
        SetupLight(handle);
    }
}

// 0x801A0400
float pddiBaseContext::GetLightRange(int handle) {
    if (handle < 4) {
        return m_lightState->lights[handle].range;
    }
    return 0.0f;
}

// 0x801A0424
void pddiBaseContext::SetLightAttenuation(int handle, float c, float l, float q) {
    if (handle < 4) {
        m_lightState->lights[handle].attenuation[0] = c;
        m_lightState->lights[handle].attenuation[1] = l;
        m_lightState->lights[handle].attenuation[2] = q;
        SetupLight(handle);
    }
}

// 0x801A0480
void pddiBaseContext::GetLightAttenuation(int handle, float* c, float* l, float* q) {
    if (handle < 4) {
        *c = m_lightState->lights[handle].attenuation[0];
        *l = m_lightState->lights[handle].attenuation[1];
        *q = m_lightState->lights[handle].attenuation[2];
        return;
    }
    *c = *l = *q = 0.0f;
}

// 0x801A04D4
void pddiBaseContext::SetLightCone(int handle, float phi, float theta, float falloff) {
    if (handle < 4) {
        m_lightState->lights[handle].phi = phi;
        m_lightState->lights[handle].theta = theta;
        m_lightState->lights[handle].falloff = falloff;
        SetupLight(handle);
    }
}

// 0x801A0530
void pddiBaseContext::GetLightCone(int handle, float* phi, float* theta, float* falloff) {
    if (handle < 4) {
        *phi = m_lightState->lights[handle].phi;
        *theta = m_lightState->lights[handle].theta;
        *falloff = m_lightState->lights[handle].falloff;
        return;
    }
    *phi = *theta = *falloff = 0.0f;
}

// 0x801A0584
void pddiBaseContext::SetCullMode(int mode) {
    m_renderState->m_cullMode = mode;
}

// 0x801A0590
int pddiBaseContext::GetCullMode() {
    return m_renderState->m_cullMode;
}

// 0x801A059C
void pddiBaseContext::SetColourWrite(bool r, bool g, bool b, bool a) {
    m_renderState->m_colourWriteR = r;
    m_renderState->m_colourWriteG = g;
    m_renderState->m_colourWriteB = b;
    m_renderState->m_colourWriteA = a;
}

// 0x801A05C0
void pddiBaseContext::GetColourWrite(bool* r, bool* g, bool* b, bool* a) {
    *r = m_renderState->m_colourWriteR;
    *g = m_renderState->m_colourWriteG;
    *b = m_renderState->m_colourWriteB;
    *a = m_renderState->m_colourWriteA;
}

// 0x801A05F4
void pddiBaseContext::EnableZBuffer(bool enable) {
    m_renderState->m_zBuffer = enable;
}

// 0x801A0600
bool pddiBaseContext::IsZBufferEnabled() {
    return m_renderState->m_zBuffer;
}

// 0x801A060C
void pddiBaseContext::SetZCompare(int compare) {
    m_renderState->m_zCompare = compare;
}

// 0x801A0618
int pddiBaseContext::GetZCompare() {
    return m_renderState->m_zCompare;
}

// 0x801A0624
void pddiBaseContext::SetZWrite(bool enable) {
    m_renderState->m_zWrite = enable;
}

// 0x801A0630
bool pddiBaseContext::GetZWrite() {
    return m_renderState->m_zWrite;
}

// 0x801A063C
void pddiBaseContext::vfF8(float v) {
    m_viewState->m_unkAC = v;
}

// 0x801A0648
float pddiBaseContext::vfFC() {
    return m_viewState->m_unkAC;
}

// 0x801A0654
void pddiBaseContext::vf100(float a, float b) {
    m_viewState->m_unkB0.a = a;
    m_viewState->m_unkB0.b = b;
}

// 0x801A0668
void pddiBaseContext::vf104(float* a, float* b) {
    *a = m_viewState->m_unkB0.a;
    *b = m_viewState->m_unkB0.b;
}

// 0x801A0684
void pddiBaseContext::EnableStencilBuffer(bool enable) {
    m_stencilState->m_enabled = enable;
}

// 0x801A0690
bool pddiBaseContext::IsStencilBufferEnabled() {
    return m_stencilState->m_enabled;
}

// 0x801A069C
void pddiBaseContext::SetStencilCompare(int compare) {
    m_stencilState->m_compare = compare;
}

// 0x801A06A8
int pddiBaseContext::GetStencilCompare() {
    return m_stencilState->m_compare;
}

// 0x801A06B4
void pddiBaseContext::SetStencilRef(int ref) {
    m_stencilState->m_ref = ref;
}

// 0x801A06C0
int pddiBaseContext::GetStencilRef() {
    return m_stencilState->m_ref;
}

// 0x801A06CC
void pddiBaseContext::SetStencilMask(unsigned int mask) {
    m_stencilState->m_mask = mask;
}

// 0x801A06D8
unsigned int pddiBaseContext::GetStencilMask() {
    return m_stencilState->m_mask;
}

// 0x801A06E4
void pddiBaseContext::SetStencilWriteMask(unsigned int mask) {
    m_stencilState->m_writeMask = mask;
}

// 0x801A06F0
unsigned int pddiBaseContext::GetStencilWriteMask() {
    return m_stencilState->m_writeMask;
}

// 0x801A06FC
void pddiBaseContext::SetStencilOp(int failOp, int zFailOp, int zPassOp) {
    m_stencilState->m_failOp = failOp;
    m_stencilState->m_zFailOp = zFailOp;
    m_stencilState->m_zPassOp = zPassOp;
}

// 0x801A0718
void pddiBaseContext::GetStencilOp(int* failOp, int* zFailOp, int* zPassOp) {
    *failOp = m_stencilState->m_failOp;
    *zFailOp = m_stencilState->m_zFailOp;
    *zPassOp = m_stencilState->m_zPassOp;
}

// 0x801A0740
void pddiBaseContext::SetAlphaRef(float ref) {
    m_renderState->m_alphaRef = ref;
}

// 0x801A074C
float pddiBaseContext::GetAlphaRef() {
    return m_renderState->m_alphaRef;
}

// 0x801A0758
void pddiBaseContext::vf140(int mode) {
    m_renderState->m_unk14 = mode;
}

// 0x801A0764
int pddiBaseContext::vf144() {
    return m_renderState->m_unk14;
}

// 0x801A0770
void pddiBaseContext::EnableFog(bool enable) {
    m_fogState->m_enabled = enable;
}

// 0x801A077C
bool pddiBaseContext::IsFogEnabled() {
    return m_fogState->m_enabled;
}

// 0x801A0788
void pddiBaseContext::SetFog(tColour colour, float start, float end) {
    m_fogState->m_start = start;
    m_fogState->m_end = end;
    *(tColour*)&m_fogState->m_colour = colour;
}

// 0x801A07A8
void pddiBaseContext::GetFog(pddiColour* colour, float* start, float* end) {
    colour->c = m_fogState->m_colour;
    *start = m_fogState->m_start;
    *end = m_fogState->m_end;
}

// 0x801A07D0
int pddiBaseContext::GetIntStat(int stat) {
    return (int)m_stats[stat];
}

// 0x801A07F4
float pddiBaseContext::GetFloatStat(int stat) {
    return m_stats[stat];
}

// 0x801A0804
void pddiBaseContext::EnableStats(bool enable) {
    m_unk100 = enable;
}

// 0x801A080C
bool pddiBaseContext::IsStatsEnabled() {
    return m_unk100;
}

// 0x801A0814
void pddiBaseContext::PushState(int mask) {
    if (mask & 1) {
        m_renderStack->Push();
        m_renderState = m_renderStack->Top();
    }
    if (mask & 2) {
        m_viewStack->Push();
        m_viewState = m_viewStack->Top();
    }
    if (mask & 4) {
        m_lightStack->Push();
        m_lightState = m_lightStack->Top();
    }
    if (mask & 8) {
        m_fogStack->Push();
        m_fogState = m_fogStack->Top();
    }
    if (mask & 0x10) {
        m_stencilStack->Push();
        m_stencilState = m_stencilStack->Top();
    }
}

// 0x801A0B74
void pddiBaseContext::PopState(int mask) {
    if (mask & 1) {
        m_renderStack->Pop();
        m_renderState = m_renderStack->Top();
        m_renderState->Apply(this);
    }
    if (mask & 2) {
        m_viewStack->Pop();
        m_viewState = m_viewStack->Top();
        m_viewState->Apply(this);
    }
    if (mask & 4) {
        m_lightStack->Pop();
        m_lightState = m_lightStack->Top();
        m_lightState->Apply(this);
    }
    if (mask & 8) {
        m_fogStack->Pop();
        m_fogState = m_fogStack->Top();
        m_fogState->Apply(this);
    }
    if (mask & 0x10) {
        m_stencilStack->Pop();
        m_stencilState = m_stencilStack->Top();
        m_stencilState->Apply(this);
    }
}

// 0x801A0D10
pddiObject* pddiBaseContext::GetExtension(unsigned int id) {
    switch (id) {
    case 0x100:
        return (pddiObject*)lbl_8029FE74;
    }
    return 0;
}

// 0x801A0D30
bool pddiBaseContext::VerifyExtension(unsigned int id) {
    switch (id) {
    case 0x100:
        return true;
    }
    return false;
}
