// UNIT-NOTE: the real TU is .text 0x8005E280-0x8005ECE0 (cViewDisplay, then cDrawObject, the
// __sinit at 0x8005EC50, then the weak inline cDrawObject / cViewDisplay task slots),
// .data 0x8020D7B0-0x8020D97C. It also covers the provisional units game/cDrawObject_2.cpp
// (0x8005EC8C-0x8005ECA8) and game/cViewDisplay.cpp (0x8005ECA8-0x8005ECE0), which #include
// this file. The fog globals (.sdata 0x802A1D48/0x802A1D4C, .sbss 0x802A8FFC-0x802A9004) are
// defined here.
#include "game/cViewDisplay.h"
#include "game/cDrawObject.h"
#include "game/CGameSettings.h"

// TODO(header): IRenderable (vtable 0x80205A94)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): pure3d context, pddi render context, entities, view, camera, lights
#include "pddi/pddiTypes.h" // pddiColour
class pddiRenderContext {
public:
    virtual void vf8();
    virtual void vfC();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void SetClearColour(pddiColour colour); // +0x20
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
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
    virtual void vfD0(int unk); // +0xD0
    virtual int vfD4(); // +0xD4
    virtual void vfD8(int a, int b, int c, int d); // +0xD8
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
    virtual void vf148();
    virtual void vf14C(); // +0x14C
    virtual void vf150();
    virtual void vf154();
    virtual void vf158();
    virtual void vf15C();
    virtual void vf160();
    virtual void vf164();
    virtual void vf168();
    virtual void vf16C();
    virtual void vf170();
    virtual void vf174();
    virtual void vf178();
    virtual void vf17C(); // +0x17C
};
class tRefCounted {
public:
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
extern "C" void fn_8015A4C0(tRefCounted* object); // tRefCounted::Release

class tEntity : public tRefCounted {
public:
};
extern "C" void fn_80146EEC(tEntity* entity, const char* name); // SetName

class tCamera : public tEntity {
public:
};
class tPointCamera : public tCamera {
public:
    tPointCamera(); // 0x80155774
    unsigned char m_pad8[0x110];
};
extern "C" void fn_80155868(tPointCamera* camera, const rmt::Vector& position); // SetPosition
extern "C" void fn_80155844(tPointCamera* camera, const rmt::Vector& up);       // SetVUp

class tLight : public tEntity {
public:
};
class tLightGroup : public tEntity {
public:
    int GetNumLights() {
        int count = m_count;
        return count;
    }
    tLight* GetLight(int i) {
        tLight* light = m_lights[i];
        return light;
    }
    unsigned char m_pad8[0x8];
    int m_count;       // 0x10
    tLight** m_lights; // 0x14
};

class tView : public tRefCounted {
public:
    tView(); // 0x8016443C
    unsigned char m_pad8[0x18];
    pddiColour m_background; // 0x20
    unsigned char m_pad24[0x8];
    int m_unk2C;             // 0x2C
    pddiColour m_fogColour;  // 0x30
    float m_fogNear;         // 0x34
    float m_fogFar;          // 0x38
    unsigned char m_pad3C[0x80];
    bool m_fog;              // 0xBC

    void SetBackgroundColour(pddiColour colour) { m_background = colour; }
    void EnableFog(bool enable) { m_fog = enable; }
    void SetFogColour(pddiColour colour) { m_fogColour = colour; }
    void SetFogRange(float fogNear, float fogFar) {
        m_fogNear = fogNear;
        m_fogFar = fogFar;
    }
};
extern "C" void fn_801645CC(tView* view, tCamera* camera);   // SetCamera
extern "C" void fn_80164638(tView* view, pddiColour colour); // SetBackgroundColour
extern "C" void fn_80164644(tView* view, tLight* light);     // AddLight
extern "C" void fn_80164694(tView* view, int index);         // RemoveLight
extern "C" void fn_801646D8(tView* view);                    // RemoveAllLights
extern "C" void fn_8016474C(tView* view);                    // BeginRender
extern "C" void fn_80164AE8(tView* view);                    // EndRender

extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual void* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // +0xC

    template <class T>
    T* Find(const char* name) {
        return FindUID<T>(fn_80146F38(name));
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* result = (T*)Find(&caster, uid);
        return result;
    }
};

struct tContext {
    tInventory* m_inventory;     // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_pddi;   // 0xEC
    pddiRenderContext* GetPddi() { return m_pddi; }
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}

template <class T>
inline T* p3dFind(const char* name) {
    T* result = p3dContext()->m_inventory->Find<T>(name);
    return result;
}
// @rename 0x8016443C __ct__5tViewFv
// @rename 0x80155774 __ct__12tPointCameraFv
// end TODO(header)

// TODO(header): render engine global (see game/cRenderEngine.h)
extern "C" cRenderEngine lbl_8026A700;
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

float lbl_802A1D48 = 300.0f;
float lbl_802A1D4C = 600.0f;
int lbl_802A8FFC;
int lbl_802A9000;
int lbl_802A9004;

inline pddiRenderContext* p3dPddi() { return p3dContext()->GetPddi(); }

// 0x8005E280
cViewDisplay::cViewDisplay() : m_view(0) {
    m_lights = 0;
    m_unkA4 = true;
    Init();
}

// 0x8005E2F4
cViewDisplay::~cViewDisplay() {
    ReleaseLights();
    if (m_view) {
        fn_8015A4C0(m_view);
        m_view = 0;
    }
    if (m_camera) {
        fn_8015A4C0(m_camera);
        m_camera = 0;
    }
}

#ifdef PORT
extern "C" void port_dd_fog(int enabled, float* fogNear, float* fogFar, float gcSceneryFar);
extern "C" void fn_800BCD88(); // CPrimGroupShadow.cpp: darkens the shadowed ground
// Set by cRenderEngine::Render to the view after which that is drawn (0: none / already drawn).
extern "C" {
cViewDisplay* g_portShadowPlaneView = 0;
}
#endif

// 0x8005E3A4
// NONMATCHING: stack slot layout only (the fog colour and the clear-colour temporaries sit 4 bytes
// lower than in the target); the code is otherwise identical
void cViewDisplay::Render(unsigned int mask) {
    p3dPddi()->vfD8(1, 1, 1, 1);
    p3dPddi()->SetClearColour(pddiColour(0, 0, 0, 0));
    p3dPddi()->vfD8(1, 1, 1, 0);
    if (m_unkA4) {
        if (lbl_8026A700.m_fogEnabled) {
            pddiColour fog(lbl_802A8FFC, lbl_802A9000, lbl_802A9004);
            m_view->EnableFog(true);
            m_view->SetFogColour(fog);
#ifdef PORT
            // Draw distance: the fog moves out with the scenery (port/src/pddi/gx_state.cpp).
            float fogNear = lbl_802A1D48;
            float fogFar = lbl_802A1D4C;
            port_dd_fog(1, &fogNear, &fogFar, 425.0f);
            m_view->SetFogRange(fogNear, fogFar);
#else
            m_view->SetFogRange(lbl_802A1D48, lbl_802A1D4C);
#endif
            m_view->SetBackgroundColour(pddiColour(lbl_802A8FFC, lbl_802A9000, lbl_802A9004, 0));
        } else {
#ifdef PORT
            port_dd_fog(0, 0, 0, 0.0f);
#endif
            m_view->EnableFog(false);
        }
        fn_8016474C(m_view);
        m_flow.Update(mask, 0, 0);
        fn_80164AE8(m_view);
#ifdef PORT
        if (this == g_portShadowPlaneView) { // the shadowed ground, before the 2D views (cRenderEngine::Render)
            g_portShadowPlaneView = 0;
            fn_800BCD88();
        }
#endif
        p3dPddi()->vfD8(1, 1, 1, 1);
        p3dPddi()->SetClearColour(pddiColour(0, 0, 0, 0));
        p3dPddi()->vfD8(1, 1, 1, 0);
    }
}

// 0x8005E5CC
// NONMATCHING: frame is 0x48 instead of 0x68 (the target has extra inline-local slots, likely
// from accessors around the SetFog calls); the code is otherwise identical
void cViewDisplay::Init() {
    m_view = new tView;
    m_view->AddRef();
    if (lbl_80269DA4.fn_80017A8C(8)) {
        lbl_8026A700.SetFog(true, 5);
    } else if (lbl_80269DA4.m_unk18 == 4) {
        lbl_8026A700.SetFog(true, 2);
    } else if (lbl_80269DA4.m_unk18 == 5) {
        lbl_8026A700.SetFog(true, 1);
    } else if (lbl_80269DA4.m_unk18 == 3) {
        lbl_8026A700.SetFog(true, 3);
    } else if (lbl_80269DA4.m_unk18 == 2) {
        lbl_8026A700.SetFog(true, 4);
    } else {
        lbl_8026A700.SetFog(false, 0);
    }
    fn_80164638(m_view, pddiColour(128, 128, 128));
    m_view->m_background = pddiColour(0, 0, 0, 0);
    rmt::Vector position(0.0f, 10.0f, -20.0f);
    m_camera = new tPointCamera;
    m_camera->AddRef();
    fn_80146EEC(m_camera, "some default");
    tPointCamera* camera = dynamic_cast<tPointCamera*>(m_camera);
    fn_80155868(camera, position);
    rmt::Vector up(0.0f, 1.0f, 0.0f);
    fn_80155844(camera, up);
    fn_801645CC(m_view, m_camera);
}

// 0x8005E7CC
void cViewDisplay::SetCamera(tCamera* camera) {
    if (m_camera) {
        fn_8015A4C0(m_camera);
    }
    m_camera = camera;
    m_camera->AddRef();
    fn_801645CC(m_view, camera);
}

// 0x8005E830
void cViewDisplay::fn_8005E830(int value) {
    m_view->m_unk2C = value;
}

// 0x8005E83C
void cViewDisplay::LoadLights() {
    if (m_lights == 0) {
        m_lights = p3dFind<tLightGroup>("SunLightGroup");
        m_lights->AddRef();
        for (int i = 0; i < m_lights->GetNumLights(); i++) {
            fn_80164644(m_view, m_lights->GetLight(i));
        }
    }
}

// 0x8005E924
void cViewDisplay::ReleaseLights() {
    if (m_lights) {
        for (int i = 0; i < m_lights->GetNumLights(); i++) {
            fn_80164694(m_view, i);
        }
        fn_8015A4C0(m_lights);
        m_lights = 0;
    }
}

// 0x8005E994
void cViewDisplay::AddLight(tLight* light) {
    fn_80164644(m_view, light);
}

// 0x8005E9B8
void cViewDisplay::ClearLights() {
    ReleaseLights();
    fn_801646D8(m_view);
}

// 0x8005EA30
int cViewDisplay::Add(IRenderable* renderable, int priority, unsigned int mask) {
    cDrawObject* object = new cDrawObject(renderable);
    if (mask & 0x13F0) {
        mask |= 0x400;
    }
    int id;
    m_flow.Add((FlowClient*)object, priority, mask, 0, &id);
    int result = id;
    return result;
}

// 0x8005EAAC
IRenderable* cViewDisplay::Remove(int id) {
    cDrawObject* object = (cDrawObject*)m_flow.Find(id);
    p3dPddi()->vf17C();
    IRenderable* renderable = 0;
    if (object) {
        renderable = object->m_renderable;
        delete object;
        m_flow.Remove(id);
    }
    return renderable;
}

// 0x8005EB54
cDrawObject::cDrawObject(IRenderable* renderable) {
    m_renderable = renderable;
}

// 0x8005EB74
cDrawObject::~cDrawObject() {}

#ifdef PORT
extern "C" void port_ws_group(int begin); // widescreen: one HUD element (port/src/pddi/gx_state.cpp)
#endif

#ifdef PORT
#include "port/platform.h"
#include <typeinfo>
#include "port/mark.h"
// TEMP perf probe (PORT_PHASES=1): render time per renderable class, dumped by cRenderEngine.
extern "C" int port_phases_on(void);
static struct { const void* vt; const char* name; unsigned long long us; } s_rt[24];
extern "C" const char* port_flow_client_name(FlowClient* c) { return typeid(*c).name(); }
extern "C" void port_phases_dump_renderables(double frames) {
    for (int i = 0; i < 24 && s_rt[i].vt; i++) {
        if (s_rt[i].us / frames >= 50.0) {
            port_log("[phases]   %s: %.2f", s_rt[i].name, s_rt[i].us / frames / 1000.0);
        }
        s_rt[i].us = 0;
    }
}
#endif
// 0x8005EBD0
void cDrawObject::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int mask, int userData) {
#ifdef PORT
    unsigned long long t0 = port_phases_on() ? port_time_us() : 0;
    static struct { const void* vt; } s_mk[16];
    const void* mvt = *(const void* const*)m_renderable;
    int mi = 0;
    while (mi < 15 && s_mk[mi].vt && s_mk[mi].vt != mvt) {
        mi++;
    }
    if (!s_mk[mi].vt) {
        s_mk[mi].vt = mvt;
        port_log("[markname] %d %s", 16 + mi, typeid(*m_renderable).name());
    }
    unsigned char mprev = g_portMark;
    g_portMark = (unsigned char)(16 + mi);
    port_ws_group(1);
    m_renderable->Display();
    port_ws_group(0);
    g_portMark = mprev;
    if (t0) {
        const void* vt = *(const void* const*)m_renderable;
        int i = 0;
        while (i < 23 && s_rt[i].vt && s_rt[i].vt != vt) {
            i++;
        }
        if (!s_rt[i].vt) {
            s_rt[i].vt = vt;
            s_rt[i].name = typeid(*m_renderable).name();
        }
        s_rt[i].us += port_time_us() - t0;
    }
#else
    m_renderable->Display();
#endif
}

// 0x8005EC00
void cDrawObject::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                            unsigned int a, unsigned int b, int userData) {
    if (((a & 0x13F0) && (b & 0x20)) || ((a & 0x20) && (b & 0x13F0))) {
        OnUpdate(server, id, x, y, a, userData);
    }
}

// @rename 0x8005EC50 __sinit_cDrawObject_cpp

// @rename 0x8005EC8C OnEnter__11cDrawObjectFP10FlowServeriUiUii
// @rename 0x8005EC90 OnInput__11cDrawObjectFP10FlowServeriUiUii
// @rename 0x8005EC98 OnLeave__11cDrawObjectFP10FlowServeriUiUii
// @rename 0x8005EC9C GetName__11cDrawObjectFv
// @rename 0x8005ECA8 OnUpdate__12cViewDisplayFP10FlowServeriUiUiUii
// @rename 0x8005ECCC OnUpdate2__12cViewDisplayFP10FlowServeriUiUiUiUii
// @rename 0x8005ECD0 OnEnter__12cViewDisplayFP10FlowServeriUiUii
// @rename 0x8005ECD4 OnInput__12cViewDisplayFP10FlowServeriUiUii
// @rename 0x8005ECDC OnLeave__12cViewDisplayFP10FlowServeriUiUii

// (merged from game/cDrawObject_2.cpp)
// @rename 0x8005EC8C OnEnter__11cDrawObjectFP10FlowServeriUiUii
// @rename 0x8005EC90 OnInput__11cDrawObjectFP10FlowServeriUiUii
// @rename 0x8005EC98 OnLeave__11cDrawObjectFP10FlowServeriUiUii
// @rename 0x8005EC9C GetName__11cDrawObjectFv
// (merged from game/cViewDisplay.cpp)
// @rename 0x8005ECA8 OnUpdate__12cViewDisplayFP10FlowServeriUiUiUii
// @rename 0x8005ECCC OnUpdate2__12cViewDisplayFP10FlowServeriUiUiUiUii
// @rename 0x8005ECD0 OnEnter__12cViewDisplayFP10FlowServeriUiUii
// @rename 0x8005ECD4 OnInput__12cViewDisplayFP10FlowServeriUiUii
// @rename 0x8005ECDC OnLeave__12cViewDisplayFP10FlowServeriUiUii
