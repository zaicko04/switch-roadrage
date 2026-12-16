// UNIT-NOTE: the tContext TU: .text 0x80142CA8-0x80143594, .data 0x8024DFA0-0x8024E010
// ("p3d_default", the tMatrixStack vtable), .sdata2 0x802AB840-0x802AB848. No __sinit.
// The tContext dtor was dead-stripped. tMatrixStack's out-of-line dtor (its key function) is
// defined here, so its vtable is emitted in this TU.
#include "pure3d/tContext.h"
#include "pure3d/tMatrixStack.h"

#include "pure3d/tEntityStore.h"
#include "pure3d/tLoadManager.h"
#include "pure3d/tView.h"
#include "pure3d/tCamera.h"
#include "pure3d/tShader.h"

#include "pure3d/tColour.h"
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiDisplay.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiPrimBuffer.h"
#include "pddi/pddiShader.h"


// @rename 0x80153F28 __ct__16tPddiMatrixStackFP17pddiRenderContexti

#ifndef P3D_ACCESSORS_A2_TODO
#define P3D_ACCESSORS_A2_TODO
inline tContext* p3dContextA2() {
    tContext* context = tPlatform::Get()->m_context;
    return context;
}
inline pddiDisplay* p3dDisplayA2() {
    return p3dContextA2()->GetDisplay();
}
inline pddiRenderContext* p3dPddiA2() {
    return p3dContextA2()->GetRenderContext();
}
inline tPlatform* p3dPlatformA2() {
    tPlatform* platform = tPlatform::Get();
    return platform;
}
#endif

// 0x80142CA8
tContext::tContext(pddiDevice* device, pddiDisplay* display, pddiRenderContext* renderContext) {
    m_frame = 0;
    m_view = 0;
    m_unkE4 = 0;
    m_device = device;
    m_display = display;
    m_renderContext = renderContext;
    m_device->AddRef();
    m_display->AddRef();
    m_renderContext->AddRef();
    m_clearColour = 0xFF000000;
    m_clearDepth = 1.0f;
    m_clearStencil = 0;
    m_renderContext->vf140(0);
    m_renderContext->EnableZBuffer(true);
    m_world.Identity();
    m_view2.Identity();
    m_matrixStack = new tPddiMatrixStack(m_renderContext, 0);
    unsigned int mask = 0;
    m_clearMask = mask;
    m_clearColour = 0xFF000000;
    m_inventory = new tInventory;
    m_inventory->AddRef();
    m_loadManager = new tLoadManager(0x40);
    m_loadManager->AddRef();
    m_loadManager->m_defaultStore = m_inventory;
    m_skinning = (pddiExtHardwareSkinning*)m_renderContext->GetExtension(0x102);
    if (m_skinning) {
        m_skinning->AddRef();
    }
    m_unkF8 = (pddiShader*)m_renderContext->GetExtension(0x500003);
    if (m_unkF8) {
        m_unkF8->AddRef();
    }
}

// The dtor was dead-stripped; its `delete m_matrixStack` is what makes this TU emit the weak
// tMatrixStack dtor (0x80142E98) and vtable. The rest of its body is unknown.
// @stripped
tContext::~tContext() {
    delete m_matrixStack;
}

// @rename 0x80142E98 __dt__12tMatrixStackFv

// 0x80142EE4
void tContext::fn_80142EE4() {
    tShader* shader = new tShader;
    shader->SetName("p3d_default");
    m_inventory->Store(shader);
}

// 0x80142F54
void tContext::BeginFrame() {
    m_frame++;
    p3dPddiA2()->BeginFrame();
    if (m_clearMask) {
        pddiRect rect(0, 0, p3dDisplayA2()->GetWidth(), p3dDisplayA2()->GetHeight());
        p3dPddiA2()->SetClearColour(*(tColour*)&m_clearColour);
        p3dPddiA2()->SetClearDepth(m_clearDepth);
        p3dPddiA2()->SetClearStencil(m_clearStencil);
        p3dPddiA2()->SetScissor(&rect);
        p3dPddiA2()->Clear(m_clearMask);
    }
    p3dContextA2()->GetMatrixStack(0)->LoadIdentity();
}

// 0x801430DC
void tContext::EndFrame(bool swap) {
    p3dContextA2()->GetRenderContext()->EndFrame();
    p3dPlatformA2()->Yield();
    p3dContextA2()->GetLoadManager()->ProcessAsyncCallbacks();
    if (swap) {
        SwapBuffers();
    }
}

// 0x80143154
void tContext::SetView(tView* view) {
    m_view = view;
}

// 0x8014315C
tView* tContext::GetView() {
    return m_view;
}

// 0x80143164
void tContext::SwapBuffers() {
    m_display->SwapBuffers(true);
}

// The debug-draw TU after this one calls this out of line; keep CW from auto-inlining it there
// while both TUs share this file.
#pragma auto_inline off
// 0x80143198
tMatrixStack* tContext::GetMatrixStack(int which) {
    return m_matrixStack;
}
#pragma auto_inline reset

// 0x801431A0
void tContext::SetWorldMatrix(const rmt::Matrix* world, const rmt::Matrix* view) {
    m_world = *world;
    if (view) {
        m_view2 = *view;
    } else {
        m_view2 = m_world;
        m_view2.InvertOrtho();
    }
    m_matrixStack->Load(m_world);
}

// 0x80143374
rmt::Matrix* tContext::GetWorldViewMatrix() {
    m_worldView.Mult(*m_matrixStack->Top(), m_view2);
    return &m_worldView;
}

// 0x801433C4
void tContext::WorldToView(const rmt::Vector& in, rmt::Vector* out) {
    out->x = in.x;
    out->y = in.y;
    out->z = in.z;
    out->Transform(*GetWorldViewMatrix());
}

// 0x80143440
void tContext::ViewToWorld(const rmt::Vector& in, rmt::Vector* out) {
    out->x = in.x;
    out->y = in.y;
    out->z = in.z;
    rmt::Matrix m = *GetWorldViewMatrix();
    m.Invert();
    out->Transform(m);
}

// 0x80143544
void tContext::fn_80143544(const rmt::Vector& in, rmt::Vector* out) {
    tView* view = m_view;
    if (view) {
        tCamera* camera = view->m_camera;
        if (camera) {
            camera->WorldToView(in, out);
        }
    }
}

// 0x8014358C
pddiExtHardwareSkinning* tContext::GetDefaultShader() {
    return m_skinning;
}
