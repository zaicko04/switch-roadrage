// UNIT-NOTE: the tView TU: .text 0x8016443C-0x80164B58, .data 0x80251868-0x80251878 (vtable),
// .sdata 0x802A5ED0-0x802A5EE8, .sdata2 0x802AB948-0x802AB958.
#include "pure3d/tView.h"
#include "pure3d/tCamera.h"
#include "pure3d/tContext.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tLight.h"

#pragma fp_contract off

// TODO(header): pddi viewport rectangle, display and render context (only the slots used here)
struct pddiRect {
    pddiRect(int l, int t, int r, int b) {
        left = l;
        top = t;
        right = r;
        bottom = b;
    }
    int left, top, right, bottom;
};

class pddiDisplay {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual int GetHeight(); // 0x20
    virtual int GetWidth();  // 0x24
};

class pddiRenderContext {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void SetClearColour(tColour colour);  // 0x20
    virtual void vf24();
    virtual void SetClearDepth(float depth);      // 0x28
    virtual void vf2C();
    virtual void SetClearStencil(int stencil);    // 0x30
    virtual void vf34();
    virtual void Clear(unsigned int mask);        // 0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void SetViewWindow(float left, float top, float right, float bottom); // 0x5C
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void SetScissor(pddiRect* rect);      // 0x6C
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void SetAmbientLight(tColour colour); // 0x88
    virtual void vf8C();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void vfB0();
    virtual void vfB4();
    virtual void vfB8();
    virtual void vfBC();
    virtual void vfC0();
    virtual void vfC4();
    virtual void vfC8();
    virtual void vfCC();
    virtual void vfD0();
    virtual void vfD4();
    virtual void vfD8();
    virtual void vfDC();
    virtual void vfE0();
    virtual void vfE4();
    virtual void vfE8();
    virtual void vfEC();
    virtual void vfF0();
    virtual void vfF4();
    virtual void vfF8();
    virtual void vfFC();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10C();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11C();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12C();
    virtual void vf130();
    virtual void vf134();
    virtual void vf138();
    virtual void vf13C();
    virtual void vf140();
    virtual void vf144();
    virtual void EnableFog(bool enable);          // 0x148
    virtual void vf14C();
    virtual void SetFog(tColour colour, float nearPlane, float farPlane); // 0x150
};
// p3d::context / p3d::pddi / p3d::display accessors (each inline level keeps a stack slot)
inline tContext* p3dCtx() {
    tContext* c = tPlatform::Get()->m_context;
    return c;
}
inline pddiRenderContext* p3dPddi() {
    return p3dCtx()->GetRenderContext();
}
inline pddiDisplay* p3dDisplay() {
    return p3dCtx()->GetDisplay();
}
// p3dPddi with a named result: one call in BeginRender used it (its slot sits below the colour
// argument copies, where a frame filler cannot go). Real name unknown.
inline pddiRenderContext* p3dPddiN() {
    pddiRenderContext* r = p3dCtx()->GetRenderContext();
    return r;
}
// end TODO(header)

// 0x8016443C
tView::tView() {
    m_left = 0.0f;
    m_top = 0.0f;
    m_bottom = 1.0f;
    m_right = 1.0f;
    m_camera = 0;
    m_clearColour.c = 0xFF000000;
    m_clearDepth = 1.0f;
    m_clearStencil = 0;
    m_backgroundColour.c = 0xFF101010;
    for (int i = 0; i < MAX_LIGHTS; i++) {
        m_lights[i] = 0;
    }
    m_clearMask = 3;
    m_fog = false;
    m_fogColour.c = 0xFFFFFFFF;
    m_fogFar = 0.0f;
    m_fogNear = 0.0f;
}

// 0x80164550
tView::~tView() {
    if (m_camera) {
        m_camera->Release();
    }
    RemoveAllLights();
}

// 0x801645CC
void tView::SetCamera(tCamera* camera) {
    float pad[2]; // frame filler (inline ref-counted assignment)
    if (camera) {
        camera->AddRef();
    }
    if (m_camera) {
        m_camera->Release();
    }
    m_camera = camera;
}

// 0x80164624
void tView::SetWindow(float left, float top, float right, float bottom) {
    m_left = left;
    m_top = top;
    m_right = right;
    m_bottom = bottom;
}

// 0x80164638
void tView::SetBackgroundColour(tColour colour) {
    m_backgroundColour = colour;
}

// 0x80164644
int tView::AddLight(tLight* light) {
    for (int i = 0; i < MAX_LIGHTS; i++) {
        if (m_lights[i] == 0) {
            light->AddRef();
            m_lights[i] = light;
            return i;
        }
    }
    return -1;
}

// 0x80164694
void tView::RemoveLight(int index) {
    if (m_lights[index]) {
        m_lights[index]->Release();
        m_lights[index] = 0;
    }
}

// 0x801646D8
void tView::RemoveAllLights() {
    for (int i = 0; i < MAX_LIGHTS; i++) {
        if (m_lights[i]) {
            m_lights[i]->Release();
            m_lights[i] = 0;
        }
    }
}

// 0x8016473C
tLight* tView::GetLight(int index) {
    return m_lights[index];
}

// 0x8016474C
void tView::BeginRender() {
    pddiRect rect((int)(m_left * (float)p3dDisplay()->GetWidth()),
                  (int)(m_top * (float)p3dDisplay()->GetHeight()),
                  (int)(m_right * (float)p3dDisplay()->GetWidth()),
                  (int)(m_bottom * (float)p3dDisplay()->GetHeight()));
    p3dCtx()->SetView(this);
    m_camera->SetProjection();
    p3dPddi()->SetViewWindow(m_left, m_top, m_right, m_bottom);
    p3dPddi()->SetScissor(&rect);
    p3dPddi()->SetAmbientLight(m_backgroundColour);
    const rmt::Matrix* world = m_camera->GetWorldToCameraMatrix();
    const rmt::Matrix* view = m_camera->GetCameraToWorldMatrix();
    p3dCtx()->SetWorldMatrix(world, view);
    int handle = 0;
    for (int i = 0; i < MAX_LIGHTS; i++) {
        if (m_lights[i]) {
            m_lights[i]->Activate(handle++);
        }
    }
    if (m_fog) {
        p3dPddi()->EnableFog(true);
        p3dPddi()->SetFog(m_fogColour, m_fogNear, m_fogFar);
    } else {
        p3dPddi()->EnableFog(false);
    }
    if (m_clearMask) {
        p3dPddi()->SetClearColour(m_clearColour);
        p3dPddi()->SetClearDepth(m_clearDepth);
        p3dPddi()->SetClearStencil(m_clearStencil);
        p3dPddiN()->Clear(m_clearMask);
    }
}

// 0x80164AE8
void tView::EndRender() {
    float pad[2]; // frame filler
    p3dCtx()->SetView(0);
    for (int i = 0; i < MAX_LIGHTS; i++) {
        if (m_lights[i]) {
            m_lights[i]->Deactivate();
        }
    }
}
