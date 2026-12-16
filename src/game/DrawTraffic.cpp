// UNIT-NOTE: the DrawTraffic TU, .text 0x80053090-0x800538F0: DrawTraffic::Display and the traffic /
// lane drawing helpers, its __sinit (0x80053858) and the weak implicit ~DrawTraffic (0x80053894).
#include "game/DrawTraffic.h"
#include "game/CGameSettings.h"

#include "radmath/radmath.hpp"
#include "radmath/geometry.hpp" // rmt::Box3D, rmt::Sphere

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

// ---------------------------------------------------------------------------------------------
// The DrawTraffic TU
// ---------------------------------------------------------------------------------------------

// TODO(header): traffic lanes (LaneManager lbl_8026ABDC, TrafficManager lbl_8026ABF0)
class Lane {
public:
    void fn_800531D0(CPrimGroupShadow* shadow);
    void fn_80053540();

    unsigned char m_pad0[0x48];
    Vehicle* m_traffic; // 0x48 (circular list through Vehicle::m_next)
};
class LaneManager {
public:
    void fn_80053170(CPrimGroupShadow* shadow);
    void fn_800534D0();

    unsigned char m_pad0[0x4];
    Lane** m_lanes; // 0x4
    unsigned char m_pad8[0xC];
};
class TrafficManager {
public:
    void fn_800530C0(CPrimGroupShadow* shadow);
    void fn_800534A8();

    unsigned char m_pad0[0x10];
};
extern "C" LaneManager lbl_8026ABDC;
extern "C" TrafficManager lbl_8026ABF0;
extern "C" unsigned int lbl_802A9224; // the last lane index
inline int GetNumLanes() { return lbl_802A9224 + 1; }
// end TODO(header)

static tCamera* s_camera;
#ifdef PORT
extern "C" float port_drawdist(int kind);
extern "C" void port_dd_detail(float gcFar);
#endif
static bool s_zWrite;

// 0x80053090
void DrawTraffic::Display() {
    s_camera = (tCamera*)fn_80018C18();
    lbl_8026ABF0.fn_800534A8();
}

// 0x800530C0
void TrafficManager::fn_800530C0(CPrimGroupShadow* shadow) {
    s_camera = (tCamera*)fn_80018C18();
    static float s_shadowFarPlane = 120.0f;
    float farPlane = s_camera->GetFarPlane();
    s_camera->SetFarPlane(s_shadowFarPlane);
    lbl_8026ABDC.fn_80053170(shadow);
    s_camera->SetFarPlane(farPlane);
}

// 0x80053170
void LaneManager::fn_80053170(CPrimGroupShadow* shadow) {
    unsigned int i;
    unsigned int count = GetNumLanes();
    for (i = 0; i < count; i++) {
        m_lanes[i]->fn_800531D0(shadow);
    }
}

// 0x800531D0
// NONMATCHING: locals sit 8 bytes higher / the by-value Vector copy 0x38 lower than in the target (frame size matches);
// the constant loads in the prologue are scheduled around the vehicle copy differently
void Lane::fn_800531D0(CPrimGroupShadow* shadow) {
    Vehicle* vehicle = m_traffic;
    if (!vehicle) {
        return;
    }
    bool first = true;
    while (first || (vehicle != m_traffic && vehicle != 0)) {
        if (!vehicle->m_shadow) {
            continue;
        }
        rmt::Sphere sphere;
        rmt::Matrix m = GetVehicleTransform(vehicle);
        sphere.radius = 5.0f;
        sphere.centre.x = m.m[3][0];
        sphere.centre.y = m.m[3][1];
        sphere.centre.z = m.m[3][2];
        if (s_camera->SphereVisible(sphere.centre, sphere.radius)) {
            rmt::Box3D box;
            bool draw = false;
            vehicle->m_drawable->GetBoundingBox(&box);
            if (vehicle->m_onGround) {
                float height;
                rmt::Vector normal;
                fn_8005CF48(&lbl_8026A92C, this, &height, &normal, 0, m.m[3][0], m.m[3][2]);
                float above = m.m[3][1] - height;
                if (above < 3.5f) {
                    float y = 1.0f + (box.high.y + above);
                    if (!(y > 12.0f)) {
                        shadow->m_height = y;
                        draw = true;
                    }
                }
            } else {
                draw = true;
                shadow->m_height = 1.0f + box.high.y;
            }
            if (draw) {
                p3dStack()->Push();
                p3dStack()->Multiply(m);
                fn_8005BB64(vehicle->m_shadow->m_geometry, shadow);
                rmt::Vector position = sphere.centre;
                position.y = 0.0f;
                fn_800BCD6C(shadow, position);
                fn_8005BE38(vehicle->m_shadow->m_geometry);
                p3dStack()->Pop();
            }
        }
        vehicle = vehicle->m_next;
        first = false;
    }
}

// 0x800534A8
void TrafficManager::fn_800534A8() {
    lbl_8026ABDC.fn_800534D0();
}

// 0x800534D0
void LaneManager::fn_800534D0() {
    unsigned int i;
    unsigned int count = GetNumLanes();
    for (i = 0; i < count; i++) {
        m_lanes[i]->fn_80053540();
    }
}

// 0x80053540
// NONMATCHING: stack frame 0xC8 vs 0xF0; this/vehicle/settings registers rotated (r30/r31/r29 vs r29/r30/r31)
void Lane::fn_80053540() {
    Vehicle* vehicle = m_traffic;
    if (!vehicle) {
        return;
    }
    bool first = true;
    s_zWrite = p3dPddi()->GetZWrite();
    p3dPddi()->SetZWrite(false);
#ifdef PORT
    port_dd_detail(200.0f); // past the GameCube's distance small parts (wheels) are left out
#endif
    while (first || (vehicle != m_traffic && vehicle != 0)) {
        rmt::Sphere sphere;
        vehicle->m_drawable->GetBoundingSphere(&sphere);
        rmt::Vector centre;
        centre.x = sphere.centre.x;
        centre.y = sphere.centre.y;
        centre.z = sphere.centre.z;
        rmt::Matrix m = GetVehicleTransform(vehicle);
        centre.x = m.m[3][0];
        centre.y = m.m[3][1];
        centre.z = m.m[3][2];
        float farPlane = s_camera->GetFarPlane();
#ifdef PORT
        s_camera->SetFarPlane(200.0f * port_drawdist(1)); // draw distance (gx_state.cpp)
#else
        s_camera->SetFarPlane(200.0f);
#endif
        if (s_camera->SphereVisible(centre, 3.0f + sphere.radius)) {
            VehicleUnkDrawable* extra;
            if (lbl_80269DA4.fn_80017A8C(0x8000000) && fn_8008BE98(vehicle) &&
                (extra = vehicle->m_unk18->m_unk3C) != 0) {
                extra->vf1C();
                fn_8013DBD4(extra);
            }
            p3dStack()->Push();
            p3dStack()->Multiply(*fn_8008B434(vehicle));
            vehicle->m_drawable->Display();
            p3dStack()->Pop();
        }
        s_camera->SetFarPlane(farPlane);
        vehicle = vehicle->m_next;
        first = false;
    }
#ifdef PORT
    port_dd_detail(0.0f);
#endif
    p3dPddi()->SetZWrite(s_zWrite);
}

// 0x80053858
// (__sinit_DrawTraffic_cpp: the header statics above)

// (merged from game/DrawTraffic_2.cpp)
// @rename 0x80053894 __dt__11DrawTrafficFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
