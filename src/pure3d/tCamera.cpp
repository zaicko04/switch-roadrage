// UNIT-NOTE: the camera TU: .text 0x80141AF4-0x80142780 (tCamera, then tCameraLoader: ctor
// 0x801423D0, LoadObject 0x8014242C, dtor 0x801426FC), .sdata2 0x802AB828-0x802AB840.
#include "pure3d/tCamera.h"
#include "pure3d/tCameraLoader.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tContext.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tVectorCamera.h"

#include "msl/math.h"
// TODO(header): radmath trig wrappers (rmt::Tan / ATan / Sin / Cos / SinCos, not in radmath yet)
inline float Tan(float x) { return fn_8010328C(x); }
inline float ATan(float x) { return fn_80102C34(x); }
inline float Sin(float x) { return fn_801034A4(x); }
inline float Cos(float x) { return fn_80103310(x); }
inline void SinCos(float a, float* s, float* c) {
    *s = Sin(a);
    *c = Cos(a);
}
// end TODO(header)

// TODO(header): pddiRenderContext (only the slots used here)
#ifndef PDDI_RENDERCONTEXT_A_TODO
#define PDDI_RENDERCONTEXT_A_TODO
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
    virtual void vf20();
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
    virtual void SetProjection(float nearPlane, float farPlane, float fov, float aspect); // 0x64
};
#endif
// end TODO(header)

#ifdef PORT
extern "C" float port_ws_cull_scale(void); // widescreen culling (port/src/pddi/gx_state.cpp)
#endif

// 0x80141AF4
tCamera::tCamera() {
    tCamera::SetFOV(1.5707964f, 1.3333334f);
    m_near = 1.0f;
    m_far = 1000.0f;
    m_worldToCamera.Identity();
    m_cameraToWorld.Identity();
    m_valid = true;
}

// 0x80141B70
tCamera::~tCamera() {}

// 0x80141BD4
void tCamera::SetFOV(float fov, float aspect) {
    m_fov = fov;
    m_aspect = aspect;
    m_scaleX = 1.5707964f / m_fov;
    m_scaleY = 1.5707964f / m_fov;
    float vfov = ATan(Tan(m_fov / 2.0f) / m_aspect);
    float sh, ch, sv, cv;
#ifdef PORT
    // Widescreen: the left / right planes of the widest (16:9) view; the vertical ones as they were.
    SinCos(ATan(Tan(m_fov / 2.0f) * port_ws_cull_scale()), &sh, &ch);
#else
    SinCos(m_fov / 2.0f, &sh, &ch);
#endif
    SinCos(vfov, &sv, &cv);
    m_planes[0].n.x = ch;
    m_planes[0].n.y = 0.0f;
    m_planes[0].n.z = sh;
    m_planes[1].n.x = -ch;
    m_planes[1].n.y = 0.0f;
    m_planes[1].n.z = sh;
    m_planes[2].n.x = 0.0f;
    m_planes[2].n.y = -cv;
    m_planes[2].n.z = sv;
    m_planes[3].n.x = 0.0f;
    m_planes[3].n.y = cv;
    m_planes[3].n.z = sv;
}

// 0x80141CD4
void tCamera::GetFOV(float* fov, float* aspect) {
    *fov = m_fov;
    *aspect = m_aspect;
}

// 0x80141CE8
void tCamera::SetNearPlane(float nearPlane) {
    m_near = nearPlane;
}

// 0x80141CF0
void tCamera::SetFarPlane(float farPlane) {
    m_far = farPlane;
}

// 0x80141CF8
float tCamera::GetNearPlane() {
    return m_near;
}

// 0x80141D00
float tCamera::GetFarPlane() {
    return m_far;
}

// 0x80141D08
const rmt::Matrix* tCamera::GetWorldToCameraMatrix() {
    if (!m_valid) {
        UpdateMatrices();
    }
    return &m_worldToCamera;
}

// 0x80141D54
const rmt::Matrix* tCamera::GetCameraToWorldMatrix() {
    if (!m_valid) {
        UpdateMatrices();
    }
    return &m_cameraToWorld;
}

// 0x80141DA0
void tCamera::CameraToWorld(const rmt::Vector& in, rmt::Vector* out) {
    if (!m_valid) {
        UpdateMatrices();
    }
    m_cameraToWorld.Transform(in, out);
}

// 0x80141E10
void tCamera::WorldToCamera(const rmt::Vector& in, rmt::Vector* out) {
    if (!m_valid) {
        UpdateMatrices();
    }
    m_worldToCamera.Transform(in, out);
}

// 0x80141E80
bool tCamera::CameraToView(const rmt::Vector& in, rmt::Vector* out) {
    if (in.z != 0.0f) {
        float inv = 1.0f / in.z;
        out->x = 0.5f * (m_scaleX * (in.x * inv));
        out->y = 0.5f * (m_scaleY * (in.y * inv));
        out->z = in.z;
        return true;
    }
    return false;
}

// 0x80141EE4
bool tCamera::WorldToView(const rmt::Vector& in, rmt::Vector* out) {
    rmt::Vector p;
    WorldToCamera(in, &p);
    return CameraToView(p, out);
}

// 0x80141F48
bool tCamera::PointVisible(const rmt::Vector& p) {
    return ClipCode(p) == 0;
}

// 0x80141F80
bool tCamera::SphereVisible(const rmt::Vector& centre, float radius) {
    float z = centre.z;
    if (z + radius < m_near) {
        return false;
    }
    if (z - radius > m_far) {
        return false;
    }
    float a, b;
    a = centre.x * m_planes[0].n.x;
    b = z * m_planes[0].n.z;
    if (a + b < -radius) {
        return false;
    }
    a = centre.x * m_planes[1].n.x;
    b = z * m_planes[1].n.z;
    if (a + b < -radius) {
        return false;
    }
    a = centre.y * m_planes[2].n.y;
    b = z * m_planes[2].n.z;
    if (a + b < -radius) {
        return false;
    }
    a = centre.y * m_planes[3].n.y;
    b = z * m_planes[3].n.z;
    if (a + b < -radius) {
        return false;
    }
    return true;
}

// 0x80142058
bool tCamera::WorldPointVisible(const rmt::Vector& p) {
    rmt::Vector c;
    WorldToCamera(p, &c);
    return PointVisible(c);
}

// 0x801420AC
bool tCamera::WorldSphereVisible(const rmt::Vector& centre, float radius) {
    rmt::Vector c;
    WorldToCamera(centre, &c);
    return SphereVisible(c, radius);
}

// 0x80142110
unsigned int tCamera::ClipCode(const rmt::Vector& p) {
    unsigned int code = 0;
    float z = p.z;
    float x = p.x * m_scaleX;
    float y = p.y * m_scaleY;
    if (z > m_far) {
        code |= 2;
    } else if (z < m_near) {
        code |= 1;
    }
    if (y * m_aspect > z) {
        code |= 4;
    } else if (-y * m_aspect > z) {
        code |= 8;
    }
#ifdef PORT
    x /= port_ws_cull_scale(); // widescreen: the 16:9 view's sides
#endif
    if (x > z) {
        code |= 0x20;
    } else if (-x > z) {
        code |= 0x10;
    }
    return code;
}

// 0x801421A8
void tCamera::GetWorldToCameraTranslation(rmt::Vector* out) {
    if (!m_valid) {
        UpdateMatrices();
    }
    const rmt::Vector& t = m_worldToCamera.Row(3);
    out->x = t.x;
    out->y = t.y;
    out->z = t.z;
}

// 0x80142214
void tCamera::SetCameraToWorldMatrix(const rmt::Matrix& m) {
    m_cameraToWorld = m;
    tCamera::UpdateMatrices();
}

// 0x801422B4
void tCamera::SetProjection() {
    if (!m_valid) {
        UpdateMatrices();
    }
    tPlatform::Get()->GetContext()->GetRenderContext()->SetProjection(m_near, m_far, m_fov, m_aspect);
}

// 0x80142328
void tCamera::UpdateMatrices() {
    m_worldToCamera = m_cameraToWorld;
    m_worldToCamera.InvertOrtho();
}

// 0x801423D0
tCameraLoader::tCameraLoader() : tSimpleChunkHandler(0x2200) {}

// 0x8014242C
tEntity* tCameraLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    int version;
    char name[256];
    file->GetPString(name);
    tVectorCamera* camera = new tVectorCamera;
    camera->SetName(name);
    version = file->GetLong();
    float fov = file->GetFloat();
    float aspect = file->GetFloat();
    float nearPlane = file->GetFloat();
    float farPlane = file->GetFloat();
    rmt::Vector position;
    position.x = file->GetFloat();
    position.y = file->GetFloat();
    position.z = file->GetFloat();
    rmt::Vector direction;
    direction.x = file->GetFloat();
    direction.y = file->GetFloat();
    direction.z = file->GetFloat();
    rmt::Vector up;
    up.x = file->GetFloat();
    up.y = file->GetFloat();
    up.z = file->GetFloat();
    camera->SetFOV(fov, aspect);
    camera->SetNearPlane(nearPlane);
    camera->SetFarPlane(farPlane);
    camera->SetPosition(position);
    camera->SetDirection(direction);
    camera->SetVUp(up);
    return camera;
}

// 0x801426FC
tCameraLoader::~tCameraLoader() {}
