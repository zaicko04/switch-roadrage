// UNIT-NOTE: the DrawPassenger TU, .text 0x80052A8C-0x80053090: DrawPassenger::Display, the non-weak
// ~DrawPassenger, its __sinit (0x80052FCC) and the weak MSL sqrtf (0x80053020).
#include "game/DrawPassenger.h"
#include "game/CGameSettings.h"

// TODO(header): MSL math.h sqrtf (the inline copy every TU using it gets as a weak function;
// its body follows DrawPassenger::Display, which calls it out of line)
extern "C" inline float sqrtf(float x);
// end TODO(header)

#include "radmath/radmath.hpp"
#include "radmath/geometry.hpp" // rmt::Box3D, rmt::Sphere
// TODO(header): (the Vector members DrawPassenger uses)
inline void VectorSub(rmt::Vector& a, const rmt::Vector& b) {
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
}
inline float VectorMagnitudeSqr(const rmt::Vector& a) { return a.x * a.x + a.y * a.y + a.z * a.z; }
inline float VectorMagnitude(const rmt::Vector& a) { return sqrtf(VectorMagnitudeSqr(a)); }
// end TODO(header)

// TODO(header): pure3d (tDrawable, context, matrix stack, pddi render context, camera)
class tDrawable {
public:
    virtual ~tDrawable();
    virtual void Display();                            // +0xC
    virtual void vf10();
    virtual void vf14();
    virtual void GetBoundingBox(rmt::Box3D* box);        // +0x18
    virtual void GetBoundingSphere(rmt::Sphere* s);    // +0x1C
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void Push();                          // +0x14
    virtual void Pop();                           // +0x18
    virtual void Multiply(const rmt::Matrix& m);  // +0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void Translate(const rmt::Vector& v); // +0x34
};

class pddiRenderContext {
public:
#define PDDI_VF(n) virtual void vf##n();
    PDDI_VF(08) PDDI_VF(0C) PDDI_VF(10) PDDI_VF(14)
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    PDDI_VF(18) PDDI_VF(1C) PDDI_VF(20) PDDI_VF(24)
    PDDI_VF(28) PDDI_VF(2C) PDDI_VF(30) PDDI_VF(34) PDDI_VF(38) PDDI_VF(3C) PDDI_VF(40) PDDI_VF(44)
    PDDI_VF(48) PDDI_VF(4C) PDDI_VF(50) PDDI_VF(54) PDDI_VF(58) PDDI_VF(5C) PDDI_VF(60) PDDI_VF(64)
    PDDI_VF(68) PDDI_VF(6C) PDDI_VF(70) PDDI_VF(74) PDDI_VF(78) PDDI_VF(7C) PDDI_VF(80) PDDI_VF(84)
    PDDI_VF(88) PDDI_VF(8C) PDDI_VF(90) PDDI_VF(94) PDDI_VF(98) PDDI_VF(9C) PDDI_VF(A0) PDDI_VF(A4)
    PDDI_VF(A8) PDDI_VF(AC) PDDI_VF(B0) PDDI_VF(B4) PDDI_VF(B8) PDDI_VF(BC) PDDI_VF(C0) PDDI_VF(C4)
    PDDI_VF(C8) PDDI_VF(CC)
    virtual void vfD0(int value);  // +0xD0
    virtual int vfD4();            // +0xD4
    PDDI_VF(D8) PDDI_VF(DC) PDDI_VF(E0) PDDI_VF(E4) PDDI_VF(E8) PDDI_VF(EC)
    PDDI_VF(F0) PDDI_VF(F4) PDDI_VF(F8) PDDI_VF(FC) PDDI_VF(100) PDDI_VF(104) PDDI_VF(108)
    PDDI_VF(10C) PDDI_VF(110) PDDI_VF(114) PDDI_VF(118) PDDI_VF(11C) PDDI_VF(120) PDDI_VF(124)
    PDDI_VF(128) PDDI_VF(12C) PDDI_VF(130) PDDI_VF(134) PDDI_VF(138) PDDI_VF(13C) PDDI_VF(140)
    PDDI_VF(144)
#undef PDDI_VF
    virtual void SetZWrite(bool enable); // +0x148
    virtual bool GetZWrite();            // +0x14C
};

struct tContextData {
    void* m_inventory;                  // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_renderContext; // 0xEC
};
struct tContext {
    tContextData* m_data; // 0x0
};
extern "C" tContext* fn_801402F0();                             // p3d context
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor

inline tMatrixStack* p3dStack() { return fn_80143198(fn_801402F0()->m_data, 0); }
inline pddiRenderContext* p3dPddi() { return fn_801402F0()->m_data->m_renderContext; }

// the camera returned by fn_80018C18
class tCamera {
public:
#define CAM_VF(n) virtual void vf##n();
    CAM_VF(08)
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    CAM_VF(0C) CAM_VF(10) CAM_VF(14) CAM_VF(18)
    virtual void SetFarPlane(float f);   // +0x1C
    virtual float GetFarPlane();         // +0x20
    CAM_VF(24) CAM_VF(28) CAM_VF(2C) CAM_VF(30) CAM_VF(34) CAM_VF(38) CAM_VF(3C) CAM_VF(40)
#undef CAM_VF
    virtual bool PointVisible(const rmt::Vector& p);                    // +0x44
    virtual bool SphereVisible(const rmt::Vector& centre, float radius); // +0x48

    bool SphereVisible(const rmt::Sphere& s) { return SphereVisible(s.centre, s.radius); }
};
extern "C" void fn_801558CC(tCamera* camera, rmt::Vector* position); // tCamera::GetPosition
// end TODO(header)

// TODO(header): the game vehicle (class unknown; only the members used here)
class VehicleShadowGeometry;
class VehicleUnkDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C(); // +0x1C
};
class Vehicle {
public:
#define VEH_VF(n) virtual void vf##n();
    VEH_VF(08)
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    VEH_VF(0C) VEH_VF(10) VEH_VF(14)
    virtual const rmt::Vector* GetPosition(); // +0x18
    VEH_VF(1C) VEH_VF(20) VEH_VF(24) VEH_VF(28) VEH_VF(2C) VEH_VF(30) VEH_VF(34) VEH_VF(38)
    VEH_VF(3C) VEH_VF(40) VEH_VF(44) VEH_VF(48) VEH_VF(4C) VEH_VF(50) VEH_VF(54) VEH_VF(58)
    VEH_VF(5C) VEH_VF(60) VEH_VF(64) VEH_VF(68) VEH_VF(6C) VEH_VF(70) VEH_VF(74)
#undef VEH_VF
    virtual void SetCameraDistance(float distance); // +0x78
    virtual float GetPassengerHeight();             // +0x7C

    struct Unk18 {
        unsigned char m_pad0[0x3C];
        VehicleUnkDrawable* m_unk3C;         // 0x3C
    };
    struct ShadowInfo {
        unsigned char m_pad0[0x4];
        VehicleShadowGeometry* m_geometry;   // 0x4
    };

    unsigned char m_pad4[0x10];
    tDrawable* m_drawable;                   // 0x14
    Unk18* m_unk18;                          // 0x18
    unsigned char m_pad1C[0x8C];
    unsigned int m_type;                     // 0xA8
    unsigned char m_padAC[0x2D];
    bool m_visible;                          // 0xD9
    unsigned char m_padDA[0x43];
    bool m_onGround;                         // 0x11D
    unsigned char m_pad11E[0x34];
    bool m_unk152;                           // 0x152
    unsigned char m_pad153[0x15];
    bool m_unk168;                           // 0x168
    unsigned char m_pad169[0xF];
    Vehicle* m_next;                         // 0x178
    unsigned char m_pad17C[0x4];
    ShadowInfo* m_shadow;                    // 0x180
};
extern "C" const rmt::Matrix* fn_8008B434(Vehicle* vehicle); // vehicle transform
inline rmt::Matrix GetVehicleTransform(Vehicle* vehicle) { return *fn_8008B434(vehicle); }
extern "C" void fn_80081154(Vehicle* vehicle);
extern "C" void fn_80081448(Vehicle* vehicle);
extern "C" bool fn_8008BE98(Vehicle* vehicle);
extern "C" void fn_8013DBD4(VehicleUnkDrawable* drawable);
// end TODO(header)

// TODO(header): TripManager (lbl_8026A434); only the calls made here
struct TripUnk {
    unsigned char m_pad0[0x10];
    void* m_unk10; // 0x10
};
class TripManager {
public:
    Vehicle* fn_8009A1BC(); // 0x8009A1BC
    TripUnk* fn_8009A200(); // 0x8009A200

    unsigned char m_pad0[0x84];
};
extern "C" TripManager lbl_8026A434;
extern "C" bool fn_800A3374(void* p);
// end TODO(header)

// TODO(header): ground height query (lbl_8026A92C) and the shadow renderers
struct GroundQuery;
extern "C" GroundQuery lbl_8026A92C;
extern "C" void fn_8005CF48(GroundQuery* q, void* owner, float* height, rmt::Vector* normal,
                            int flags, float x, float z);
extern "C" int lbl_802A9184;
extern "C" void fn_800BE434(rmt::Matrix m, int texture, rmt::Vector normal, int flags,
                            float height);
class CPrimGroupShadow {
public:
    unsigned char m_pad0[0x24];
    float m_height; // 0x24
};
extern "C" void fn_800BCD6C(CPrimGroupShadow* shadow, rmt::Vector position);
extern "C" void fn_8005BB64(VehicleShadowGeometry* geometry, CPrimGroupShadow* shadow);
extern "C" void fn_8005BE38(VehicleShadowGeometry* geometry);
// end TODO(header)

// ---------------------------------------------------------------------------------------------
// The DrawPassenger TU
// ---------------------------------------------------------------------------------------------

static rmt::Vector s_unkVectorDP(4.3f, 1.4f, -9.08f);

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

#ifdef PORT
extern "C" float port_drawdist(int kind);
#endif

// 0x80052A8C
// NONMATCHING: stack frame 0xF0 vs 0x190 (0xA0 of unidentified inline temporaries below the by-value argument copies); code and registers otherwise match.
// A caller-level filler lands above the fn_800BE434 argument copies; an inline by-value wrapper for fn_800BE434 adds 0x50 per level but reorders the copies.
void DrawPassenger::Display() {
    if (!m_vehicle->m_visible) {
        return;
    }
    Vehicle* current = lbl_8026A434.fn_8009A1BC();
    if (current && current == m_vehicle) {
        TripUnk* unk = lbl_8026A434.fn_8009A200();
        if (unk != 0 && !fn_800A3374(unk->m_unk10)) {
            fn_80081154(current);
            return;
        }
    }

    tCamera* camera = (tCamera*)fn_80018C18();
    rmt::Vector position = *m_vehicle->GetPosition();
    rmt::Vector delta;
    fn_801558CC(camera, &delta);
    VectorSub(delta, position);
    float distance = VectorMagnitude(delta);

    float farPlane = camera->GetFarPlane();
#ifdef PORT
    camera->SetFarPlane(200.0f * port_drawdist(1)); // draw distance (gx_state.cpp)
#else
    camera->SetFarPlane(200.0f);
#endif
    if (current == m_vehicle || m_vehicle->m_unk152 || camera->PointVisible(position)) {
        bool noShadow = m_vehicle->m_unk168 || m_vehicle->m_type == 14;
        if (!noShadow && distance < 50.0f) {
            rmt::Matrix m;
            m.Identity();
            m.m[3][0] = position.x;
            m.m[3][2] = position.z;
            float height;
            rmt::Vector normal;
            fn_8005CF48(&lbl_8026A92C, this, &height, &normal, 0, m.m[3][0], m.m[3][2]);
            fn_800BE434(m, lbl_802A9184, normal, 0, height);
        }

        p3dStack()->Push();
        p3dStack()->Multiply(*fn_8008B434(m_vehicle));
        rmt::Vector offset(0.0f, m_vehicle->GetPassengerHeight(), 0.0f);
        p3dStack()->Translate(offset);
        fn_80081154(m_vehicle);
        fn_80081448(m_vehicle);
        m_vehicle->SetCameraDistance(distance);

        bool zWrite = p3dPddi()->GetZWrite();
        int unkD4 = p3dPddi()->vfD4();
        if (lbl_80269DA4.fn_80017A8C(0x100)) {
            p3dPddi()->vfD0(1);
        }
        p3dPddi()->SetZWrite(false);
        m_vehicle->m_drawable->Display();
        p3dPddi()->SetZWrite(zWrite);
        if (lbl_80269DA4.fn_80017A8C(0x100)) {
            p3dPddi()->vfD0(unkD4);
        }
        p3dStack()->Pop();
    }
    camera->SetFarPlane(farPlane);
}

// TODO(header): MSL math.h sqrtf body
extern "C" {
inline float sqrtf(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}
}
// end TODO(header)
// 0x80052F70
DrawPassenger::~DrawPassenger() {}

// @rename 0x80052FCC __sinit_DrawPassenger_cpp
// @rename 0x80053020 sqrtf
