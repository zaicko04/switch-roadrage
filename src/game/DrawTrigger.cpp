// The DrawTrigger TU: .text 0x800538F0-0x8005460C, .data 0x8020C568-0x8020C788.
// UNIT-NOTE: the TU ends with three weak in-class virtuals of TriggerLocator emitted after the
// __sinit (0x800545F8, 0x80054600, 0x80054604: they sit at the start of the provisional unit
// GeoSorter.cpp; TriggerLocator is not decompiled yet, so they are not reproduced here). The tSafeEntityCaster vtables and
// the tSafeEntityCasterBase ctor it calls are the weak copies kept from the CGuiHudTimer TU.
#include "game/DrawTrigger.h"
#include "game/GameLoopInfo.h"

#include "radmath/radmath.hpp"
#define PURE3D_SAFECASTER_CTOR_OUTOFLINE
#include "pure3d/tEntityStore.h"
#include "pure3d/tMultiController.h"
#include "pure3d/tCamera.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/scenegraph.h"
#include "pddi/pddiRenderContext.h"

#include "radmath/geometry.hpp" // rmt::Sphere

template <class T>
inline T* p3dFind(const char* name) {
    return tPlatform::Get()->m_context->m_inventory->tEntityStore::Find<T>(name);
}

inline bool SphereVisible(tCamera* camera, const rmt::Sphere& s) {
    return camera->WorldSphereVisible(s.centre, s.radius);
}

// TODO(header): the object a DrawTrigger draws the zone for (a SphereTriggerVolume; its m_anim
// is a PickupLocator); vf08 is the destructor in both
class DrawTriggerAnim {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual unsigned int GetFlags();         // +0xC
    virtual void Update(unsigned int dt);    // +0x10
    virtual unsigned int GetFrame();         // +0x14
};
class DrawTriggerTarget {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual int GetType();                   // +0x18 0 = drop-off / pick-up, 1 = mission

    unsigned char m_pad4[0xC];
    DrawTriggerAnim* m_anim;                 // 0x10
    unsigned char m_pad14[0xC];
    rmt::Vector m_position;                  // 0x20
    float m_radius;                          // 0x2C
    unsigned char m_pad30[0x20];
    rmt::Vector m_scale;                     // 0x50
    rmt::Matrix m_orientation;               // 0x5C
};
// end TODO(header)

extern "C" GameLoop lbl_80269D14;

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

// 0x800538F0
DrawTrigger::DrawTrigger()
    : m_dropZone(0), m_dropZoneNode(0), m_dropZoneBeam(0), m_dropZoneController(0), m_pickupZone(0),
      m_pickupZoneController(0), m_missionZone(0), m_missionZoneController(0), m_loaded(false) {}

// 0x80053934
DrawTrigger::~DrawTrigger() {
    Unload();
}

// 0x800539A8
// NONMATCHING: stack frame 0x140 vs 0x170 (missing inline temporaries in the p3dFind/caster chain); code otherwise matches
void DrawTrigger::Load() {
    m_dropZone = p3dFind<Scenegraph::Scenegraph>("dropZoneT");
    if (!m_dropZone) {
        return;
    }
    m_dropZone->AddRef();
    m_dropZoneNode = (Scenegraph::Transform*)m_dropZone->Find("dropzone");
    if (!m_dropZoneNode) {
        return;
    }
    m_dropZoneNode->AddRef();
    m_dropZoneBeam = (Scenegraph::Transform*)m_dropZone->Find("dzBeam");
    if (!m_dropZoneBeam) {
        return;
    }
    m_dropZoneBeam->AddRef();
    m_dropZoneController = p3dFind<tMultiController>("dropZoneController");
    if (!m_dropZoneController) {
        return;
    }
    m_dropZoneController->AddRef();
    m_pickupZone = p3dFind<Scenegraph::Scenegraph>("pickupzone");
    if (!m_pickupZone) {
        return;
    }
    m_pickupZone->AddRef();
    m_pickupZoneController = p3dFind<tMultiController>("pickZoneController");
    if (!m_pickupZoneController) {
        return;
    }
    m_pickupZoneController->AddRef();
    m_missionZone = p3dFind<Scenegraph::Scenegraph>("missionZone");
    if (!m_missionZone) {
        return;
    }
    m_missionZone->AddRef();
    m_missionZoneController = p3dFind<tMultiController>("missionZoneController");
    if (!m_pickupZoneController) { // sic: checks the pick-up controller again
        return;
    }
    m_missionZoneController->AddRef();
    m_loaded = true;
}

// 0x80053C9C
void DrawTrigger::Unload() {
    if (m_dropZone) {
        m_dropZone->Release();
        m_dropZone = 0;
    }
    if (m_dropZoneNode) {
        m_dropZoneNode->Release();
        m_dropZoneNode = 0;
    }
    if (m_dropZoneBeam) {
        m_dropZoneBeam->Release();
        m_dropZoneBeam = 0;
    }
    if (m_dropZoneController) {
        m_dropZoneController->Release();
        m_dropZoneController = 0;
    }
    if (m_pickupZone) {
        m_pickupZone->Release();
        m_pickupZone = 0;
    }
    if (m_pickupZoneController) {
        m_pickupZoneController->Release();
        m_pickupZoneController = 0;
    }
    if (m_missionZone) {
        m_missionZone->Release();
        m_missionZone = 0;
    }
    if (m_missionZoneController) {
        m_missionZoneController->Release();
        m_missionZoneController = 0;
    }
}

// 0x80053D84
// NONMATCHING: stack frame 0x1F0 vs 0x308 and register allocation r28-r31 rotated (this/anim/GameLoop/camera); case 1 keeps &target->m_position in r28
void DrawTrigger::Display() {
    float frame = 0.0f;
    if (!m_target) {
        return;
    }
    if (!m_loaded) {
        return;
    }
    DrawTriggerAnim* anim = m_target->m_anim;
    if (!anim) {
        return;
    }
    if (anim->GetFlags() & 0x20 | 0x4021010) {
        if (lbl_80269D14.GetState() != 0x40) {
            anim->Update(lbl_80269D14.GetDelta());
        }
        frame = anim->GetFrame();
    }
    switch (m_target->GetType()) {
    case 0: {
        Scenegraph::Scenegraph* zone;
        tMultiController* controller;
        if (anim->GetFlags() & 0x21010) {
            zone = m_pickupZone;
            controller = m_pickupZoneController;
        } else {
            zone = m_missionZone;
            controller = m_missionZoneController;
        }
        tCamera* camera = (tCamera*)fn_80018C18();
        float farPlane = camera->GetFarPlane();
        camera->SetFarPlane(300.0f);
        rmt::Vector centre;
        centre.x = m_target->m_position.x;
        centre.y = m_target->m_position.y;
        centre.z = m_target->m_position.z;
        rmt::Sphere sphere(centre, m_target->m_radius);
        if (SphereVisible(camera, sphere)) {
            controller->SetFrame(0.0f);
            controller->Advance(frame, true);
            tPlatform::Get()->m_context->GetMatrixStack(0)->Push();
            tPlatform::Get()->m_context->GetMatrixStack(0)->Translate(centre);
            tPlatform::Get()->m_context->GetMatrixStack(0)->Scale(sphere.radius);
            bool zwrite = tPlatform::Get()->m_context->m_renderContext->IsFogEnabled();
            tPlatform::Get()->m_context->m_renderContext->EnableFog(false);
            tPlatform::Get()->m_context->m_renderContext->SetZWrite(false);
            zone->Display();
            tPlatform::Get()->m_context->m_renderContext->SetZWrite(true);
            tPlatform::Get()->m_context->m_renderContext->EnableFog(zwrite);
            tPlatform::Get()->m_context->GetMatrixStack(0)->Pop();
        }
        camera->SetFarPlane(farPlane);
        break;
    }
    case 1: {
        DrawTriggerTarget* target = m_target;
        tCamera* camera = (tCamera*)fn_80018C18();
        float farPlane = camera->GetFarPlane();
        camera->SetFarPlane(600.0f);
        if (SphereVisible(camera, rmt::Sphere(target->m_position, 15.0f))) {
            m_dropZoneController->SetFrame(0.0f);
            m_dropZoneController->Advance(frame, true);
            tPlatform::Get()->m_context->GetMatrixStack(0)->Push();
            tPlatform::Get()->m_context->GetMatrixStack(0)->Translate(target->m_position);
            rmt::Matrix transform;
            transform.Identity();
            rmt::Matrix scale;
            scale.Identity();
            scale.FillScale(2.0f * target->m_scale.x, 2.0f * target->m_scale.y, 2.0f * target->m_scale.z);
            transform.Mult(scale);
            rmt::Matrix orientation = target->m_orientation;
            orientation.IdentityTranslation();
            transform.Mult(orientation);
            m_dropZoneNode->SetWorldMatrix(transform);
            rmt::Vector beamPos = transform.Row(3);
            beamPos.y += target->m_scale.y;
            rmt::Matrix beam = *m_dropZoneBeam->GetWorldMatrix();
            beam.FillTranslate(beamPos);
            m_dropZoneBeam->SetWorldMatrix(beam);
            bool zwrite = tPlatform::Get()->m_context->m_renderContext->IsFogEnabled();
            tPlatform::Get()->m_context->m_renderContext->EnableFog(false);
            tPlatform::Get()->m_context->m_renderContext->SetZWrite(false);
            m_dropZone->Display();
            tPlatform::Get()->m_context->m_renderContext->SetZWrite(true);
            tPlatform::Get()->m_context->m_renderContext->EnableFog(zwrite);
            tPlatform::Get()->m_context->GetMatrixStack(0)->Pop();
        }
        camera->SetFarPlane(farPlane);
        break;
    }
    }
}

// @rename 0x800545BC __sinit_DrawTrigger_cpp
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
