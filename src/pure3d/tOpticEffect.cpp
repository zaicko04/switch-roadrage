// UNIT-NOTE: the tOpticEffect TU: .text 0x8017BDB0-0x8017C3F0 (tOpticEffect, with the weak tEffect
// dtor 0x8017BE50 after its ctor), .data 0x80255F68-0x80256068 (RTTI records, vtables
// tOpticEffect 0x80255FF0 and tEffect 0x8025602C), .sdata2 0x802ABAA0-0x802ABAC0.
#pragma fp_contract off
#include "pure3d/tOpticEffect.h"
#include "pure3d/tCorona.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tView.h"
#include "pure3d/tCamera.h"

#include "pddi/pddiRenderContext.h"
#include "pddi/pddiPrimStream.h"

#ifdef PORT
tEffect::~tEffect() {} // key function (see tEffect.h)
#endif

// p3d::context / p3d::pddi (their local shapes set the frame sizes)
inline tContext* p3dCtx() {
    tContext* context = p3dContext();
    return context;
}
inline pddiRenderContext* p3dPddi() {
    tContext* context = p3dContext();
    return context->GetRenderContext();
}

inline float LengthSqrXY(const rmt::Vector& v) {
    float d = v.x * v.x + v.y * v.y;
    return d;
}
inline bool InRange(float x, float lo, float hi) {
    bool inside = false;
    if (x >= lo && x <= hi) {
        inside = true;
    }
    return inside;
}
inline float Clamp(float x, float lo, float hi) {
    if (InRange(x, lo, hi)) {
        return x;
    }
    return (x > hi) ? hi : lo;
}

// 0x8017BDB0
tOpticEffect::tOpticEffect() {
    m_intensity = 0.0f;
    m_fadeRate = 0.2f;
    m_maxDistanceSqr = 0.0f;
    m_radius = 0.25f;
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_hidden = false;
    m_frame = 0.0f;
    m_frameTime = 33.3f;
    m_elapsed = 0.0f;
    m_zBuffer = false;
    m_zWrite = false;
    m_fog = false;
}

// @rename 0x8017BE50 __dt__7tEffectFv

// 0x8017BEC4
tOpticEffect::~tOpticEffect() {}

// 0x8017BF48
void tOpticEffect::SetFrame(float frame) {
    m_frame = frame;
    if (0.0f == m_frame) {
        Reset();
    }
}

// 0x8017BF88
float tOpticEffect::GetFrame() {
    return m_frame;
}

// 0x8017BF90
void tOpticEffect::Advance(float deltaTime) {
    float frames = deltaTime / m_frameTime;
    m_elapsed += frames;
    m_frame += frames;
}

// 0x8017BFB4
void tOpticEffect::Reset() {
    m_elapsed = 0.0f;
    m_frame = 0.0f;
}

// 0x8017BFC4
// NONMATCHING: stack offsets only (frame size right, the three vectors sit 4 bytes lower)
void tOpticEffect::Display() {
    rmt::Vector cam;
    rmt::Vector world;
    rmt::Vector screen;
    tView* view = p3dCtx()->GetView();
    if (view == 0) {
        return;
    }
    tCamera* camera = view->m_camera;
    if (camera == 0) {
        return;
    }
    p3dCtx()->WorldToView(m_position, &world);
    camera->WorldToCamera(world, &cam);
    camera->CameraToView(cam, &screen);
    if (cam.z < camera->GetNearPlane()) {
        return;
    }

    bool visible = !m_hidden;
    if (visible) {
        visible &= camera->SphereVisible(cam, m_radius);
    }
    if (visible) {
        if (m_intensity < 1.0f) {
            if (m_fadeRate <= 0.0f || rmt::Epsilon(m_fadeRate, 0.0000001f)) {
                m_intensity = 1.0f;
            } else {
                m_intensity += m_elapsed * m_fadeRate;
                m_intensity = Clamp(m_intensity, 0.0f, 1.0f);
            }
        } else {
            m_intensity = 1.0f;
        }
    } else {
        if (m_intensity > 0.0f) {
            if (m_fadeRate <= 0.0f) {
                m_intensity = 0.0f;
            } else {
                m_intensity -= m_elapsed * m_fadeRate;
                m_intensity = Clamp(m_intensity, 0.0f, 1.0f);
            }
        } else {
            m_intensity = 0.0f;
        }
    }

    float intensity = m_intensity;
    if (m_maxDistanceSqr > 0.0f) {
        float distSqr = LengthSqrXY(screen);
        if (distSqr > 0.0f) {
            if (distSqr > m_maxDistanceSqr) {
                return;
            }
            intensity *= (m_maxDistanceSqr - distSqr) / m_maxDistanceSqr;
        }
    }

    bool fog = p3dPddi()->IsFogEnabled();
    p3dPddi()->EnableFog(m_fog & fog);
    bool zWrite = p3dPddi()->GetZWrite();
    p3dPddi()->SetZWrite(m_zWrite);
    bool zBuffer = p3dPddi()->IsZBufferEnabled();
    p3dPddi()->EnableZBuffer(m_zBuffer);
    DisplayEffect(world, intensity);
    p3dPddi()->EnableZBuffer(zBuffer);
    p3dPddi()->SetZWrite(zWrite);
    p3dPddi()->EnableFog(fog);
    m_elapsed = 0.0f;
}

// 0x8017C3E0
void tOpticEffect::SetVisible(bool hidden) {
    m_hidden = hidden;
}

// 0x8017C3E8
bool tOpticEffect::LastFrameReached() {
    return true;
}
