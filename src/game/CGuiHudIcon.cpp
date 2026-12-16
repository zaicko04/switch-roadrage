// The CGuiHudIcon TU: .text 0x8001D4A0-0x8001D834 (.data from 0x80206258: "CGuiHudIcon",
// "IRenderable", the IRenderable type_info table and the CGuiHudIcon vtable; .sdata2
// 0x802A9CD0-0x802A9CF8). 0x8001D7F8 is the TU's __sinit (the usual header statics).
#include "game/CGuiHudIcon.h"

#include "radmath/radmath.hpp"
#include "pddi/pddiRenderContext.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tMatrixStack.h"

// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8001D4A0
CGuiHudIcon::CGuiHudIcon(tDrawable* drawable, tFrameController* controller)
    : m_drawable(drawable), m_controller(controller), m_animate(true), m_visible(true), m_time(0.0f),
      m_x(0.0f), m_y(0.0f), m_z(0.0f), m_scale(0.0f), m_speed(0.0f) {
    m_drawable->AddRef();
    m_controller->AddRef();
}

// 0x8001D50C
CGuiHudIcon::~CGuiHudIcon() {
    m_drawable->Release();
    m_controller->Release();
}

// 0x8001D588
void CGuiHudIcon::Update(unsigned int elapsedMs) {
    if (m_animate == true) {
        m_time += (float)(elapsedMs * m_speed);
        m_controller->SetFrame(0.0f);
        m_controller->Advance(m_time, true);
    }
}

// 0x8001D61C
// NONMATCHING: reloc names only.
void CGuiHudIcon::Display() {
    if (m_visible) {
        tPlatform::Get()->m_context->m_renderContext->PushState(1);
        tPlatform::Get()->m_context->m_renderContext->PushState(2);
        tPlatform::Get()->m_context->m_renderContext->SetProjectionMode(1);
        tPlatform::Get()->m_context->m_renderContext->SetProjection(0.1f, 10.0f, 1.5707f, 1.333f);
        tPlatform::Get()->m_context->GetMatrixStack(0)->Push();
        tPlatform::Get()->m_context->GetMatrixStack(0)->LoadIdentity();
        rmt::Vector pos(m_x, m_y, m_z + 0.1f);
        int filler[35]; // frame filler (0x94 bytes of unidentified locals below pos)
        tPlatform::Get()->m_context->GetMatrixStack(0)->Translate(pos);
        tPlatform::Get()->m_context->GetMatrixStack(0)->Scale(m_scale);
        m_drawable->Display();
        tPlatform::Get()->m_context->GetMatrixStack(0)->Pop();
        tPlatform::Get()->m_context->m_renderContext->PopState(1);
        tPlatform::Get()->m_context->m_renderContext->PopState(2);
    }
}

// @rename 0x8001D7F8 __sinit_CGuiHudIcon_cpp
