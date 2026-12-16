// The VehicleAIRenderData TU: .text 0x800AA5AC-0x800AE3EC, .data 0x80215E18-0x80216140,
// .sdata 0x802A3580-0x802A35F4, .sdata2 0x802AAB70-0x802AABF0, .bss 0x8027CAB8,
// .sbss 0x802A92D0-0x802A92E0.
// UNIT-NOTE: the provisional units game/DriverDialogCallback.cpp (0x800AA5AC-0x800AE394),
// pure3d/tCompositeDrawable.cpp (0x800AE394, the weak inline tCompositeDrawable::Display) and
// game/DriverDialogCallback_2.cpp (0x800AE3B4, the weak inline DriverDialogCallback::vf08) are
// this one TU; the other two #include this file. The TU's last weak function,
// tSafeEntityCaster<tPoseAnimation>::Cast (0x800AE3B8), is renamed below. The
// other tSafeEntityCaster vtables used here are the deduplicated copies from other TUs.
// TODO(header): MSL math.h sqrtf body (inlined everywhere in this TU)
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
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}
}
// end TODO(header)

#include "game/VehicleAIRenderData.h"
#include "game/TripManager.h"
#include "game/Vehicle.h"
#include "game/DialogManager.h"
#include "game/UnkCarEngine.h"
#include "game/TireSFX.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int strcmp(const char* a, const char* b);


// TODO(header): radmath matrix / vector helpers (called by fn_ name)
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
inline float FAbs(float x) {
    int i = *(int*)&x & 0x7FFFFFFF;
    return *(float*)&i;
}
inline void VectorSet(rmt::Vector& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}
inline void VectorCopy(rmt::Vector& dst, const rmt::Vector& src) {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}
struct Sphere {
    rmt::Vector centre; // 0x0
    float radius;       // 0xC
};
// end TODO(header)

// TODO(header): Pure3D stand-ins (drawables, skeleton, pose animation, particle systems,
// inventory, context, matrix stack, pddi render context, view / camera). The real pure3d headers
// (tPoseAnimation.h -> tAnimation.h -> tVectorCamera.h, tParticleSystem.h, ...) clash with the
// tCamera / tDrawable / tInventory stand-ins below; tPoseAnimationController here only declares
// the slots it calls on top of the real tFrameController.
class tDrawable : public tEntity {
public:
    virtual void Display(); // 0xC
};

class tPose;
class tDrawablePose : public tDrawable {
public:
    virtual void Display();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
#ifndef PORT // CodeWarrior embeds the tPosable base's vtable (RTTI, offset, GetPose thunk)
             // here; GCC keeps it separate, so these three slots do not exist there
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
#endif
    virtual void vf2C();
    virtual void vf30();
    virtual tPose* GetPose(); // 0x34
};
extern "C" void fn_8016C83C(tDrawablePose* self); // tDrawablePose::Display

class tCompositeDrawable : public tDrawablePose {
public:
    virtual void Display() { fn_8016C83C(this); }
};

struct tSkeletonJoint {
    unsigned char m_pad0[0x10];
    rmt::Matrix m_restPose; // 0x10
};
class tSkeleton : public tEntity {};
extern "C" tSkeletonJoint* fn_80178C2C(tSkeleton* skeleton, unsigned long long uid); // FindJoint
extern "C" int fn_801716D4(tPose* pose, unsigned long long uid);                  // FindJoint
extern "C" void fn_80171734(tPose* pose, rmt::Matrix* m);

// pure3d tAnimation / tPoseAnimation (pure3d/tAnimation.h, tPoseAnimation.h; only the fields used)
class tAnimation : public tEntity {
public:
    int m_numFrames;   // 0x10
    float m_frameRate; // 0x14
    bool m_cyclic;     // 0x18
};
class tPoseAnimation : public tAnimation {};

// pure3d tPoseAnimationController (pure3d/tPoseAnimation.h): the real frame-controller bases from
// pure3d/tFrameController.h with the two pure slots it implements.
class tPoseAnimationController : public tBlendFrameController {
public:
    virtual void UpdateSingle();  // 0x44
    virtual void UpdateBlended(); // 0x48
};
extern "C" void fn_80172134(tPoseAnimationController* self);              // ctor (size 0xC8)
extern "C" void fn_801722B4(tPoseAnimationController* self, tPose* pose); // SetPose

class tParticleSystemInstance : public tDrawable {
public:
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void Advance(float ms); // 0x28
    void SetParameter(int index, float value); // 0x80185558
};

extern "C" void fn_80146EEC(tEntity* entity, const char* name);   // tEntity::SetName
extern "C" unsigned long long fn_80146F38(const char* name);      // tEntity::MakeUID
extern "C" void fn_8015A4C0(tRefCounted* obj);                    // tRefCounted::Release

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC

    template <class T>
    T* Find(const char* name) {
        return FindUID<T>(fn_80146F38(name));
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void Push();                         // 0x14
    virtual void Pop();                          // 0x18
    virtual void Multiply(const rmt::Matrix& m); // 0x1C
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
    virtual void vfD0(int value); // 0xD0
    virtual int vfD4();           // 0xD4
    PDDI_VF(D8) PDDI_VF(DC) PDDI_VF(E0) PDDI_VF(E4) PDDI_VF(E8) PDDI_VF(EC)
    PDDI_VF(F0) PDDI_VF(F4) PDDI_VF(F8) PDDI_VF(FC) PDDI_VF(100) PDDI_VF(104) PDDI_VF(108)
    PDDI_VF(10C) PDDI_VF(110) PDDI_VF(114) PDDI_VF(118) PDDI_VF(11C) PDDI_VF(120) PDDI_VF(124)
    PDDI_VF(128) PDDI_VF(12C) PDDI_VF(130) PDDI_VF(134) PDDI_VF(138) PDDI_VF(13C) PDDI_VF(140)
    PDDI_VF(144)
#undef PDDI_VF
    virtual void SetZWrite(bool enable); // 0x148
    virtual bool GetZWrite();            // 0x14C
};

class tCamera {
public:
#define CAM_VF(n) virtual void vf##n();
    CAM_VF(08)
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    CAM_VF(0C) CAM_VF(10) CAM_VF(14) CAM_VF(18)
    virtual void SetFarPlane(float f); // 0x1C
    virtual float GetFarPlane();       // 0x20
    CAM_VF(24) CAM_VF(28) CAM_VF(2C) CAM_VF(30) CAM_VF(34) CAM_VF(38) CAM_VF(3C) CAM_VF(40)
    CAM_VF(44)
#undef CAM_VF
    virtual bool SphereVisible(const rmt::Vector& centre, float radius); // 0x48
};

struct tView {
    unsigned char m_pad0[0x18];
    tCamera* m_camera; // 0x18
};

struct tContextData {
    tInventory* m_inventory;            // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_renderContext; // 0xEC
};
struct tContext {
    tContextData* m_data; // 0x0
};
extern "C" tContext* fn_801402F0();                             // p3d context
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor
extern "C" tView* fn_8014315C(tContextData* ctx);               // current view

inline tContextData* p3dData() {
    tContextData* data = fn_801402F0()->m_data;
    return data;
}
inline tInventory* p3dInventory() { return p3dData()->m_inventory; }
inline tMatrixStack* p3dStack() { return fn_80143198(p3dData(), 0); }
inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dData()->m_renderContext;
    return pddi;
}
// Display's z-write save / restore goes through one more accessor level (its frame layout)
inline pddiRenderContext* p3dPddiZ() {
    pddiRenderContext* pddi = p3dPddi();
    return pddi;
}
inline tView* p3dView() {
    tView* view = fn_8014315C(p3dData());
    return view;
}
inline tCamera* p3dCamera() { return p3dView()->m_camera; }
template <class T>
inline T* p3dFind(const char* name) {
    T* result = p3dInventory()->Find<T>(name);
    return result;
}
// end TODO(header)

// TODO(header): Vehicle wheels / ground planes (game/Vehicle.h declares them only)
class VehicleWheel {
public:
    unsigned char m_pad0[0x2C];
    float m_unk2C;            // 0x2C
    unsigned char m_pad30[0x4];
    rmt::Vector m_position;   // 0x34
    unsigned char m_pad40[0x44];
    float m_radius;           // 0x84
};
extern "C" void fn_800B537C(VehicleWheel* wheel); // reset
struct VehicleGroundPlane {
    unsigned char m_pad0[0x8];
    float m_height; // 0x8
};
extern "C" float fn_800B2B70(Vehicle* vehicle); // Vehicle::GetWheelBase
extern "C" float fn_800B4EA0(Vehicle* vehicle); // Vehicle::GetSpeedKPH
extern "C" float fn_800B4EB8(Vehicle* vehicle); // Vehicle::GetTopSpeed
// end TODO(header)

// TODO(header): the driver voice dialog (IVoiceDialog, game/IVoiceDialog.h; slot 0x20 takes
// the callback here)
class IVoiceDialog {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void SetCallback(DialogCallback* callback);   // 0x1C
    virtual void ClearCallback(DialogCallback* callback); // 0x20
};
extern "C" DialogManager lbl_8026AD9C;
inline IVoiceDialog* GetDriverDialog(int player) {
    IVoiceDialog* dialog = lbl_8026AD9C.m_drivers[player];
    return dialog;
}
// end TODO(header)

// TODO(header): SFXManager (game/SFXManager.h; its Task stand-in clashes with TripManager.h's)
struct SFXManagerView {
    unsigned char m_pad0[0x10];
    TireSFX* m_tireSFX;    // 0x10
    SkidMark* m_skidMarks; // 0x14
};
extern "C" SFXManagerView lbl_8026AD44;
// end TODO(header)

// TODO(header): CPrimGroupShadow / the vehicle shadow renderer
class CPrimGroupShadow;
extern "C" void fn_800BCD6C(CPrimGroupShadow* shadow, rmt::Vector position);
extern "C" void fn_8005BB64(VehicleShadowGeometry* geometry, CPrimGroupShadow* shadow);
extern "C" void fn_8005BE38(VehicleShadowGeometry* geometry);
// end TODO(header)

extern "C" TripManager lbl_8026A434;
// TODO(header): TripManager inline (the player index is evaluated before the call)
inline bool IsTripPlayer(int player) {
    int current = lbl_8026A434.GetPlayer();
    return current == player;
}

// Header-level statics seen in many game TUs (each TU has its own copy). In this TU the handle
// is a single word (.sbss 0x802A92D0).
// TODO(header): unknown type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id; // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

static const float PI = 3.1415927f;

inline void SpringSetup(VehicleAISpring& s, float gravity) {
    s.m_stiffness = s.m_scale * ((gravity * s.m_mass) / (0.5f * s.m_limitY));
    s.m_damping = 2.0f * s.m_dampingRatio * sqrtf(s.m_stiffness * s.m_mass);
}

inline void SpringReset(VehicleAISpring& s, rmt::Matrix* transform) {
    VectorCopy(s.m_local, s.m_rest);
    VectorCopy(s.m_world, s.m_local);
    s.m_world.Transform(*transform);
    s.m_velocityY = 0.0f;
    s.m_velocityX = 0.0f;
}

// NONMATCHING: frame 0x40 vs 0x38 (the target has 8 more bytes of inline-temporary slots below the two inlined sqrtf volatiles); code otherwise identical
// 0x800AA5AC
VehicleAIRenderData::VehicleAIRenderData(Vehicle* vehicle, const char* name) {
    m_swaying = false;
    m_unk508 = false;
    m_vehicle = vehicle;
    m_name = fn_800757E0(name);
    if (strcmp(name, "frinkcar") == 0) {
        m_hasWheels = false;
    } else {
        m_hasWheels = true;
    }
    m_driver = 0;
    m_animController = 0;
    m_swayLeft = 0;
    m_swayRight = 0;
    m_turnBack = 0;
    m_goodbye = 0;
    m_waveLeft = 0;
    m_waveRight = 0;
    m_accel = 0;
    m_decel = 0;
    m_speed = 0.0f;
    m_unk3E0 = false;
    m_unk3E1 = false;
    m_unk3E4 = 0.0f;
    m_brakeThreshold = -40.0f;
    m_accelerating = false;
    m_braking = false;
    m_brakeDone = false;
    m_accelDone = false;
    m_accelFrames = 0;
    m_decelFrames = 0;
    m_unk400 = 0.0f;
    m_accelFrame = 0.0f;
    m_decelFrame = 0.0f;
    m_unk7C = 0;
    m_neckJoint = 0;
    m_swayLeftFrames = 0;
    m_swayRightFrames = 0;
    m_turnBackFrames = 0;
    m_swayLeftFrame = 0.0f;
    m_swayRightFrame = 0.0f;
    m_turnBackFrame = 0.0f;
    m_waving = false;
    m_sayingGoodbye = false;
    m_turningBack = false;
    m_isPolice = false;
    m_gravity = -9.81f;
    m_unk474 = false;
    m_unk475 = false;

    m_headSpring.m_limitY = 0.3f;
    m_headSpring.m_limitX = 0.15f;
    m_headSpring.m_mass = 1000.0f;
    m_headSpring.m_scale = -2.0f;
    m_headSpring.m_dampingRatio = 0.2f;
    SpringSetup(m_headSpring, m_gravity);
    m_headSpring.m_velocityY = 0.0f;
    m_headSpring.m_velocityX = 0.0f;

    m_passengerSpring.m_limitY = 0.6f;
    m_passengerSpring.m_limitX = 0.15f;
    m_passengerSpring.m_mass = 1000.0f;
    m_passengerSpring.m_scale = -2.0f;
    m_passengerSpring.m_dampingRatio = 0.2f;
    SpringSetup(m_passengerSpring, m_gravity);
    m_passengerSpring.m_velocityY = 0.0f;
    m_passengerSpring.m_velocityX = 0.0f;

    m_blendTime = 0.0f;
    m_unk2E8 = 0;
    m_unk2E4 = false;
    m_dialogCallback = new DriverDialogCallback(this);
    m_dialogActive = false;
    m_particleMode = 0;
    Init();
    m_maxSteer = vehicle->m_engine->m_unk3C;
    Reset();
}

// NONMATCHING: frame 0x50 vs 0x48 (the sqrtf volatiles sit 0x10 higher in the target, as in the ctor) and the first loop's induction registers are initialised in a different order
// 0x800AA968
void VehicleAIRenderData::Reset() {
    m_transform.Identity();
    m_bodyTransform.Identity();
    int i;
    for (i = 0; i < 4; i++) {
        m_wheelSpin[i].Identity();
        m_wheelLocked[i] = false;
        m_wheelSpeed[i] = 0.0f;
        fn_800B537C(m_vehicle->m_wheels[i]);
    }
    m_wheelSteerLeft.Identity();
    m_wheelSteerRight.Identity();
    m_steer = 0.0f;
    m_swayLeftFrame = 0.0f;
    m_swayRightFrame = 0.0f;
    m_turnBackFrame = 0.0f;
    m_turningBack = false;
    m_waving = false;
    m_sayingGoodbye = false;
    m_speed = 0.0f;
    m_unk3E0 = false;
    m_unk3E1 = false;
    m_accelerating = false;
    m_braking = false;
    m_brakeDone = false;
    m_accelDone = false;
    m_accelFrame = 0.0f;
    m_decelFrame = 0.0f;
    m_unk400 = 0.0f;
    m_vehicle->m_physics->GetTransform(&m_transform);

    SpringReset(m_headSpring, &m_transform);
    SpringSetup(m_headSpring, m_gravity);
    SpringReset(m_passengerSpring, &m_transform);
    SpringSetup(m_passengerSpring, m_gravity);
    m_unk474 = false;
    m_unk475 = false;

    for (i = 0; i < 4; i++) {
        if (lbl_8026AD44.m_skidMarks) {
            lbl_8026AD44.m_skidMarks->Stop(i + m_vehicle->m_player * 4);
        }
    }
    for (i = 0; i < 2; i++) {
        TireSFX* tires = lbl_8026AD44.m_tireSFX;
        if (tires) {
            tires->Update(m_transform, i + GetPlayerIndex() * 4, 0, 0.0f);
        }
    }
    m_wheelTimer = 0.0f;
    Update(1, 0.0f);
}

// 0x800AAD1C
VehicleAIRenderData::~VehicleAIRenderData() {
    fn_80075830(m_name);
    if (m_chassis) {
        fn_8015A4C0(m_chassis);
    }
    if (m_shadow) {
        fn_8015A4C0((tRefCounted*)m_shadow);
    }
    if (m_wheels[0]) {
        fn_8015A4C0(m_wheels[0]);
    }
    if (m_wheels[1]) {
        fn_8015A4C0(m_wheels[1]);
    }
    if (m_wheels[2]) {
        fn_8015A4C0(m_wheels[2]);
    }
    if (m_wheels[3]) {
        fn_8015A4C0(m_wheels[3]);
    }
    if (m_steeringWheel) {
        fn_8015A4C0(m_steeringWheel);
    }
    if (m_windshield) {
        fn_8015A4C0(m_windshield);
    }
    if (m_animController) {
        fn_8015A4C0(m_animController);
    }
    if (m_driver) {
        fn_8015A4C0(m_driver);
    }
    if (m_swayLeft) {
        fn_8015A4C0(m_swayLeft);
    }
    if (m_swayRight) {
        fn_8015A4C0(m_swayRight);
    }
    if (m_turnBack) {
        fn_8015A4C0(m_turnBack);
    }
    if (m_goodbye) {
        fn_8015A4C0(m_goodbye);
    }
    if (m_waveLeft) {
        fn_8015A4C0(m_waveLeft);
    }
    if (m_waveRight) {
        fn_8015A4C0(m_waveRight);
    }
    if (m_accel) {
        fn_8015A4C0(m_accel);
    }
    if (m_decel) {
        fn_8015A4C0(m_decel);
    }
    if (m_brakes) {
        fn_8015A4C0(m_brakes);
    }
    IVoiceDialog* dialog = GetDriverDialog(GetPlayerIndex());
    if (dialog) {
        if (m_dialogActive) {
            dialog->ClearCallback(m_dialogCallback);
            m_dialogActive = false;
        }
        if (m_dialogCallback) {
            delete m_dialogCallback;
            m_dialogCallback = 0;
        }
        if (m_unk2E8) {
            fn_8015A4C0(m_unk2E8);
            m_unk2E8 = 0;
        }
    }
}

// NONMATCHING: frame 0x568 vs 0x540 and the stack slots of buf / casters / the joint matrix shifted accordingly (another inline level with locals in the original's Find/joint lookups); instructions otherwise identical
// 0x800AAF2C
void VehicleAIRenderData::Init() {
    char buf[128];
    rmt::Matrix m;

    sprintf(buf, "%s_chassis", m_name);
    m_chassis = p3dFind<tDrawable>(buf);
    m_chassis->AddRef();
    sprintf(buf, "%s_shadow", m_name);
    m_shadow = (VehicleShadowGeometry*)p3dFind<tDrawable>(buf);
    ((tRefCounted*)m_shadow)->AddRef();
    sprintf(buf, "%s_brakes", m_name);
    m_brakes = p3dFind<tDrawable>(buf);
    if (m_brakes) {
        m_brakes->AddRef();
    }
    sprintf(buf, "%s_wheel_0", m_name);
    m_wheels[0] = p3dFind<tDrawable>(buf);
    m_wheels[0]->AddRef();
    sprintf(buf, "%s_wheel_1", m_name);
    m_wheels[1] = p3dFind<tDrawable>(buf);
    m_wheels[1]->AddRef();
    sprintf(buf, "%s_wheel_2", m_name);
    m_wheels[2] = p3dFind<tDrawable>(buf);
    m_wheels[2]->AddRef();
    sprintf(buf, "%s_wheel_3", m_name);
    m_wheels[3] = p3dFind<tDrawable>(buf);
    m_wheels[3]->AddRef();
    sprintf(buf, "%s_sw", m_name);
    m_steeringWheel = p3dFind<tDrawable>(buf);
    m_steeringWheel->AddRef();

    sprintf(buf, "%s", m_name);
    tSkeleton* skeleton = p3dFind<tSkeleton>(buf);
    sprintf(buf, "%s_dl", m_name);
    m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
    VectorSet(m_headJoint, m.m[3][0], m.m[3][1], m.m[3][2]);
    VectorCopy(m_headSpring.m_rest, m_headJoint);
    VectorCopy(m_headSpring.m_local, m_headSpring.m_rest);
    sprintf(buf, "%s_pl", m_name);
    m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
    VectorSet(m_passengerJoint, m.m[3][0], m.m[3][1], m.m[3][2]);
    VectorCopy(m_passengerSpring.m_rest, m_passengerJoint);
    VectorCopy(m_passengerSpring.m_local, m_passengerSpring.m_rest);
    sprintf(buf, "%s_jr", m_name);
    m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
    VectorSet(m_rightJawJoint, m.m[3][0], m.m[3][1], m.m[3][2]);
    sprintf(buf, "%s_jl", m_name);
    m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
    VectorSet(m_leftJawJoint, m.m[3][0], m.m[3][1], m.m[3][2]);
    sprintf(buf, "%s_sw_trans", m_name);
    m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
    m_steeringWheelTransform = m;
    sprintf(buf, "%s_lh", m_name);
    m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
    VectorSet(m_leftHandJoint, m.m[3][0], m.m[3][1], m.m[3][2]);
    sprintf(buf, "%s_rh", m_name);
    m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
    VectorSet(m_rightHandJoint, m.m[3][0], m.m[3][1], m.m[3][2]);

    m_windshield = 0;
    sprintf(buf, "%s_windshield", m_name);
    m_windshield = p3dFind<tDrawable>(buf);
    if (m_windshield) {
        m_windshield->AddRef();
        sprintf(buf, "%s_windshield_trans", m_name);
        m = fn_80178C2C(skeleton, fn_80146F38(buf))->m_restPose;
        m_windshieldTransform = m;
    }

    m_driver = 0;
    sprintf(buf, "%s_driver", m_name);
    m_driver = p3dFind<tCompositeDrawable>(buf);
    if (m_driver) {
        m_driver->AddRef();
        tPoseAnimationController* controller =
            (tPoseAnimationController*)operator new(0xC8);
        if (controller) {
            fn_80172134(controller);
        }
        m_animController = controller;
        m_animController->AddRef();
        fn_80146EEC((tEntity*)m_animController, buf);
        m_animController->SetUID(m_driver->GetUID());
        fn_801722B4(m_animController, m_driver->GetPose());
        m_neckJoint = fn_801716D4(m_driver->GetPose(), fn_80146F38("Neck2"));

        sprintf(buf, "%s_sway_left1", m_name);
        m_swayLeft = p3dFind<tPoseAnimation>(buf);
        sprintf(buf, "%s_sway_right1", m_name);
        m_swayRight = p3dFind<tPoseAnimation>(buf);
        if (m_swayLeft && m_swayRight) {
            m_swayLeft->AddRef();
            m_swayRight->AddRef();
            m_swayLeftFrames = m_swayLeft->m_numFrames;
            m_swayRightFrames = m_swayRight->m_numFrames;
            m_animController->SetAnimation(m_swayRight, 0.0f, m_blendTime);
            m_animController->SetFrame(0.0f);
            m_animController->Advance(0.0f, true);
        }
        sprintf(buf, "%s_turnback1", m_name);
        m_turnBack = p3dFind<tPoseAnimation>(buf);
        if (m_turnBack) {
            m_turnBack->AddRef();
            m_turnBackFrames = m_turnBack->m_numFrames;
        }
        sprintf(buf, "%s_accel1", m_name);
        m_accel = p3dFind<tPoseAnimation>(buf);
        if (m_accel) {
            m_accelFrames = m_accel->m_numFrames;
            m_accel->AddRef();
        }
        sprintf(buf, "%s_decel1", m_name);
        m_decel = p3dFind<tPoseAnimation>(buf);
        if (m_decel) {
            m_decelFrames = m_decel->m_numFrames;
            m_decel->AddRef();
        }
        sprintf(buf, "%s_waveover_left1", m_name);
        m_waveLeft = p3dFind<tPoseAnimation>(buf);
        if (m_waveLeft) {
            m_waveLeft->AddRef();
        }
        sprintf(buf, "%s_waveover_right1", m_name);
        m_waveRight = p3dFind<tPoseAnimation>(buf);
        if (m_waveRight) {
            m_waveRight->AddRef();
        }
        sprintf(buf, "%s_goodbye1", m_name);
        m_goodbye = p3dFind<tPoseAnimation>(buf);
        if (m_goodbye) {
            m_goodbye->AddRef();
        }
        m_driverTransform.Identity();
        m_unk334.Identity();
        m_unk374.Identity();
        m_animController->SetFrame(0.0f);
        m_animController->Advance(0.0f, true);
    }

    sprintf(buf, "%s_particlesShape", m_name);
    m_particles = p3dFind<tParticleSystemInstance>(buf);
    if (m_particles) {
        if (strcmp("frinkcar", m_name) == 0) {
            m_particleMode = 1;
        }
        if (strcmp("police", m_name) == 0) {
            m_isPolice = true;
        }
    }
}

#ifdef PORT
extern "C" float port_drawdist(int kind);
extern "C" void port_dd_detail(float gcFar);
#endif

// 0x800AC1DC
bool VehicleAIRenderData::IsVisible() {
    tCamera* camera = p3dCamera();
    float farPlane = camera->GetFarPlane();
    camera->SetFarPlane(250.0f);
    Sphere sphere;
    sphere.radius = fn_800B2B70(m_vehicle);
    VectorSet(sphere.centre, m_transform.m[3][0], m_transform.m[3][1], m_transform.m[3][2]);
    if (camera->SphereVisible(sphere.centre, sphere.radius)) {
        camera->SetFarPlane(farPlane);
        return true;
    }
    camera->SetFarPlane(farPlane);
    return false;
}

// 0x800AC2DC
void VehicleAIRenderData::DisplayParticles() {
    if (m_particles) {
        if (m_isPolice) {
            if (m_unk508) {
                p3dStack()->Push();
                p3dStack()->Multiply(m_bodyTransform);
                m_particles->Display();
                p3dStack()->Pop();
            }
        } else {
            p3dStack()->Push();
            p3dStack()->Multiply(m_bodyTransform);
            m_particles->Display();
            p3dStack()->Pop();
        }
    }
}

// 0x800AC41C
void VehicleAIRenderData::DisplayWindshield() {
    if (m_windshield) {
        p3dStack()->Push();
        p3dStack()->Multiply(m_transform);
        p3dStack()->Multiply(m_windshieldTransform);
        m_windshield->Display();
        p3dStack()->Pop();
    }
}

// 0x800AC4EC
int VehicleAIRenderData::GetPlayerIndex() {
    return m_vehicle->GetPlayerIndex();
}

// 0x800AC4F8
void VehicleAIRenderData::Display() {
    bool zWrite = p3dPddiZ()->GetZWrite();
    p3dPddi()->SetZWrite(false);
    tCamera* camera = p3dCamera();
    float farPlane = camera->GetFarPlane();
#ifdef PORT
    camera->SetFarPlane(400.0f * port_drawdist(1)); // draw distance (gx_state.cpp)
    port_dd_detail(400.0f); // past the GameCube's distance small parts are left out
#else
    camera->SetFarPlane(400.0f);
#endif
    Sphere sphere;
    sphere.radius = fn_800B2B70(m_vehicle);
    VectorSet(sphere.centre, m_transform.m[3][0], m_transform.m[3][1], m_transform.m[3][2]);
    if (camera->SphereVisible(sphere.centre, sphere.radius)) {
        p3dStack()->Push();
        p3dStack()->Multiply(m_bodyTransform);
        int unkD4 = p3dPddi()->vfD4();
        p3dPddi()->vfD0(1);
        m_chassis->Display();
        p3dPddi()->vfD0(unkD4);
        if (m_hasWheels) {
            p3dStack()->Push();
            p3dStack()->Multiply(m_wheelSpin[0]);
            m_wheels[0]->Display();
            p3dStack()->Pop();
            p3dStack()->Push();
            p3dStack()->Multiply(m_wheelSpin[1]);
            m_wheels[1]->Display();
            p3dStack()->Pop();
            p3dStack()->Push();
            p3dStack()->Multiply(m_wheelSteerLeft);
            p3dStack()->Multiply(m_wheelSpin[2]);
            m_wheels[2]->Display();
            p3dStack()->Pop();
            p3dStack()->Push();
            p3dStack()->Multiply(m_wheelSteerRight);
            p3dStack()->Multiply(m_wheelSpin[3]);
            m_wheels[3]->Display();
            p3dStack()->Pop();
        }
        p3dStack()->Push();
        p3dStack()->Multiply(m_steeringWheelTransform);
        m_steeringWheel->Display();
        p3dStack()->Pop();
        p3dStack()->Pop();
        if (m_driver) {
            m_driver->Display();
        }
    }
#ifdef PORT
    port_dd_detail(0.0f);
#endif
    camera->SetFarPlane(farPlane);
    p3dPddiZ()->SetZWrite(zWrite);
}

// 0x800AC9E4
float VehicleAIRenderData::GetRideHeight() {
    Vehicle* vehicle = m_vehicle;
    return vehicle->m_wheels[0]->m_unk2C -
           ((VehicleGroundPlane*)vehicle->m_groundPlanes[0])->m_height -
           vehicle->m_wheels[0]->m_radius;
}

// 0x800ACA08
void VehicleAIRenderData::DisplayShadow(CPrimGroupShadow* shadow) {
    tCamera* camera = p3dCamera();
    static float s_farPlane = 120.0f;
    float farPlane = camera->GetFarPlane();
    camera->SetFarPlane(s_farPlane);
    Sphere sphere;
    sphere.radius = 5.0f;
    VectorSet(sphere.centre, m_bodyTransform.m[3][0], m_bodyTransform.m[3][1],
              m_bodyTransform.m[3][2]);
    if (camera->SphereVisible(sphere.centre, sphere.radius)) {
        rmt::Vector position;
        position.x = m_bodyTransform.m[3][0];
        position.z = m_bodyTransform.m[3][2];
        position.y = 0.0f;
        fn_800BCD6C(shadow, position);
        p3dStack()->Push();
        p3dStack()->Multiply(m_bodyTransform);
        VehicleShadowGeometry* geometry = m_shadow;
        fn_8005BB64(geometry, shadow);
        fn_8005BE38(geometry);
        p3dStack()->Pop();
    }
    camera->SetFarPlane(farPlane);
}

// 0x800ACBC0
void VehicleAIRenderData::ClearWheelLocks() {
    m_wheelLocked[0] = false;
    m_wheelLocked[1] = false;
    m_wheelLocked[2] = false;
    m_wheelLocked[3] = false;
}

// NONMATCHING: frame 0x2D0 vs 0x118 (the original reserves a lot more inline-temporary space; all stack offsets differ), plus fp register allocation in the forward-speed dot product and the sway step / current-frame pair
// 0x800ACBD8
void VehicleAIRenderData::Update(unsigned int flags, float dt) {
    m_vehicle->m_physics->GetTransform(&m_transform);
    m_bodyTransform = m_transform;
    int i;
    for (i = 0; i < 4; i++) {
        if (!m_wheelLocked[i]) {
            float revolutions =
                m_wheelSpeed[i] / (2.0f * (PI * m_vehicle->m_wheels[i]->m_radius));
            float angle = 2.0f * (PI * (revolutions * dt));
            rmt::Matrix rotation;
            rotation.Identity();
            rotation.FillRotateX(angle);
            rmt::Matrix result;
            result.Mult(m_wheelSpin[i], rotation);
            m_wheelSpin[i] = result;
        }
    }
    m_wheelTimer += dt;
    if (m_wheelTimer > 300.0f) {
        m_wheelSpin[0].Identity();
        m_wheelSpin[1].Identity();
        m_wheelSpin[2].Identity();
        m_wheelSpin[3].Identity();
        m_wheelTimer = 0.0f;
    }
    m_wheelSteerLeft.FillRotateY(-m_steer);
    m_wheelSteerRight.FillRotateY(-m_steer);
    rmt::Vector position;
    VehicleWheel* wheel;
    wheel = m_vehicle->m_wheels[0];
    position.x = wheel->m_position.x;
    position.y = wheel->m_position.y;
    position.z = wheel->m_position.z;
    m_wheelSpin[0].FillTranslate(position);
    wheel = m_vehicle->m_wheels[1];
    position.x = wheel->m_position.x;
    position.y = wheel->m_position.y;
    position.z = wheel->m_position.z;
    m_wheelSpin[1].FillTranslate(position);
    wheel = m_vehicle->m_wheels[2];
    position.x = wheel->m_position.x;
    position.y = wheel->m_position.y;
    position.z = wheel->m_position.z;
    m_wheelSteerLeft.FillTranslate(position);
    wheel = m_vehicle->m_wheels[3];
    position.x = wheel->m_position.x;
    position.y = wheel->m_position.y;
    position.z = wheel->m_position.z;
    m_wheelSteerRight.FillTranslate(position);
    m_steeringWheelTransform.FillRotateZ(m_steer * 1.5f);
    if (flags == 1) {
        return;
    }

    float topSpeed = fn_800B4EB8(m_vehicle);
    float speedRatio = fn_800B4EA0(m_vehicle) / topSpeed;
    if (speedRatio > 1.0f) {
        speedRatio = 1.0f;
    }
    if (m_particles) {
        float rate = speedRatio;
        if (speedRatio < 0.2f) {
            rate = 0.2f;
        }
        if (m_particleMode == 1) {
            m_particles->SetParameter(0, rate);
            m_particles->SetParameter(5, rate);
        } else {
            m_particles->SetParameter(0, 1.0f);
            m_particles->SetParameter(5, 1.0f);
        }
        m_particles->Advance(1000.0f * dt);
    }
    if (!m_driver) {
        return;
    }
    if (flags != 0x20) {
        m_accelerating = false;
        m_braking = false;
        m_brakeDone = false;
        m_accelDone = false;
        m_unk3E0 = false;
        m_unk3E1 = false;
        m_accelFrame = 0.0f;
        m_decelFrame = 0.0f;
        m_unk400 = 0.0f;
    }
    m_driverTransform = m_transform;
    UpdateHeadSpring(dt);
    if (IsTripPlayer(m_vehicle->m_player)) {
        UpdatePassengerSpring(dt);
    } else {
        VectorCopy(m_passengerJoint, m_passengerSpring.m_rest);
    }
    if ((flags & 0x180) && m_vehicle->m_player >= 2) {
        m_animController->Advance(0.0f, true);
    }

    if (flags == 0x80) {
        if (m_waveLeft && m_waveRight) {
            if (!m_waving) {
                Passenger* passenger = lbl_8026A434.GetPassenger();
                if (passenger) {
                    rmt::Vector* target = passenger->GetPosition();
                    float dx = target->x - m_transform.m[3][0];
                    float dy = target->y - m_transform.m[3][1];
                    float dz = target->z - m_transform.m[3][2];
                    if (m_transform.m[0][0] * dx + m_transform.m[0][1] * dy +
                            m_transform.m[0][2] * dz >
                        0.0f) {
                        m_animController->SetAnimation(m_waveRight, 0.0f, m_blendTime);
                    } else {
                        m_animController->SetAnimation(m_waveLeft, 0.0f, m_blendTime);
                    }
                    m_animController->Advance(0.0f, true);
                    m_waving = true;
                }
            } else {
                m_animController->Advance(1000.0f * dt, true);
            }
        }
    } else if (flags == 0x100) {
        if (m_goodbye) {
            if (!m_sayingGoodbye) {
                m_animController->SetAnimation(m_goodbye, 0.0f, m_blendTime);
                m_animController->Advance(0.0f, true);
                m_sayingGoodbye = true;
            } else {
                m_animController->Advance(1000.0f * dt, true);
            }
        }
    } else {
        m_waving = false;
        m_sayingGoodbye = false;
        m_unk475 = m_unk474;
        rmt::Vector& velocity = m_vehicle->m_physics->m_velocity;
        float speed = velocity.x * m_transform.m[2][0] + velocity.y * m_transform.m[2][1] +
                      velocity.z * m_transform.m[2][2];
        float previous = m_speed;
        m_speed = speed;
        if (speed - previous < m_brakeThreshold || m_braking) {
            if (!m_braking) {
                Passenger* passenger = lbl_8026A434.GetPassenger();
                if (passenger && IsTripPlayer(m_vehicle->m_player)) {
                    passenger->vf74("deccelerate");
                }
            }
            m_braking = true;
            m_accelerating = false;
            m_accelDone = false;
            m_accelFrame = 0.0f;
        } else if (speed < 13.0f && m_vehicle->m_engine->m_unkD4 > 0.0f &&
                   FAbs(m_steer) < 0.1f) {
            if (!m_accelerating) {
                Passenger* passenger = lbl_8026A434.GetPassenger();
                if (passenger && IsTripPlayer(m_vehicle->m_player)) {
                    passenger->vf74("accelerate");
                }
            }
            m_accelerating = true;
            m_braking = false;
            m_brakeDone = false;
            m_decelFrame = 0.0f;
        }

        if (m_driver && m_turnBack && m_turningBack) {
            m_animController->SetAnimation(m_turnBack, m_turnBackFrame, m_blendTime);
            m_animController->Advance(1000.0f * dt, true);
            m_turnBackFrame = m_animController->GetFrame();
        } else if (m_driver && m_turnBack && m_turnBackFrame > 0.0f) {
            m_turnBackFrame -= m_turnBack->m_frameRate * dt;
            if (m_turnBackFrame < 0.0f) {
                m_turnBackFrame = 0.0f;
            }
            m_animController->SetAnimation(m_turnBack, m_turnBackFrame, m_blendTime);
            m_animController->Advance(0.0f, true);
        } else if (m_braking && m_decel) {
            if (!m_brakeDone) {
                m_animController->SetAnimation(m_decel, m_decelFrame, m_blendTime);
                m_animController->Advance(1.5f * (1000.0f * dt), true);
                m_decelFrame = m_animController->GetFrame();
                if (m_decelFrame >= (float)(m_decelFrames - 1)) {
                    m_brakeDone = true;
                }
            } else {
                m_decelFrame -= m_decel->m_frameRate * dt;
                if (m_decelFrame > 0.0f) {
                    m_animController->SetAnimation(m_decel, m_decelFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                } else {
                    m_decelFrame = 0.0f;
                    m_animController->SetAnimation(m_decel, m_decelFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                    m_braking = false;
                    Passenger* passenger = lbl_8026A434.GetPassenger();
                    if (passenger && IsTripPlayer(m_vehicle->m_player)) {
                        fn_80081860(passenger);
                    }
                    m_brakeDone = false;
                }
            }
        } else if (m_accelerating && m_accel) {
            if (!m_accelDone) {
                m_animController->SetAnimation(m_accel, m_accelFrame, m_blendTime);
                m_animController->Advance(1000.0f * dt, true);
                m_accelFrame = m_animController->GetFrame();
                if (m_accelFrame >= (float)(m_accelFrames - 1)) {
                    m_accelDone = true;
                }
            } else {
                m_accelFrame -= m_accel->m_frameRate * dt;
                if (m_accelFrame > 0.0f) {
                    m_animController->SetAnimation(m_accel, m_accelFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                } else {
                    m_accelFrame = 0.0f;
                    m_animController->SetAnimation(m_accel, m_accelFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                    m_accelerating = false;
                    Passenger* passenger = lbl_8026A434.GetPassenger();
                    if (passenger && IsTripPlayer(m_vehicle->m_player)) {
                        fn_80081860(passenger);
                    }
                    m_accelDone = false;
                }
            }
        } else if (m_swayLeft && m_swayRight) {
            float steer = FAbs(m_steer) / m_maxSteer;
            if (steer > 1.0f) {
                steer = 1.0f;
            }
            if (steer > 0.95f && speedRatio > 0.7f) {
                if (m_steer > 0.0f) {
                    Passenger* passenger = lbl_8026A434.GetPassenger();
                    if (passenger && IsTripPlayer(m_vehicle->m_player)) {
                        passenger->vf74("swayright");
                        m_swaying = true;
                    }
                } else {
                    Passenger* passenger = lbl_8026A434.GetPassenger();
                    if (passenger && IsTripPlayer(m_vehicle->m_player)) {
                        passenger->vf74("swayleft");
                        m_swaying = true;
                    }
                }
            } else if (m_swaying) {
                Passenger* passenger = lbl_8026A434.GetPassenger();
                if (passenger && IsTripPlayer(m_vehicle->m_player)) {
                    fn_80081860(passenger);
                }
                m_swaying = false;
            }

            if (m_steer > 0.0f) {
                if (m_swayRightFrame > 0.0f) {
                    m_swayRightFrame -= m_swayRight->m_frameRate * dt;
                    if (m_swayRightFrame < 0.0f) {
                        m_swayRightFrame = 0.0f;
                    }
                    m_animController->SetAnimation(m_swayRight, m_swayRightFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                } else {
                    float target = speedRatio * ((float)(m_swayLeftFrames - 1) * steer);
                    float current = m_swayLeftFrame;
                    float step = m_swayLeft->m_frameRate * dt;
                    if (target - current > step) {
                        m_swayLeftFrame = current + step;
                        if (m_swayLeftFrame > target) {
                            m_swayLeftFrame = target;
                        }
                        if (m_swayLeftFrame > (float)(m_swayLeftFrames - 1)) {
                            m_swayLeftFrame = (float)(m_swayLeftFrames - 1);
                        }
                    } else if (current - target > step) {
                        m_swayLeftFrame = current - step;
                        if (m_swayLeftFrame < 0.0f) {
                            m_swayLeftFrame = 0.0f;
                        }
                    }
                    m_animController->SetAnimation(m_swayLeft, m_swayLeftFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                }
            } else {
                if (m_swayLeftFrame > 0.0f) {
                    m_swayLeftFrame -= m_swayLeft->m_frameRate * dt;
                    if (m_swayLeftFrame < 0.0f) {
                        m_swayLeftFrame = 0.0f;
                    }
                    m_animController->SetAnimation(m_swayLeft, m_swayLeftFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                } else {
                    float target = speedRatio * ((float)(m_swayRightFrames - 1) * steer);
                    float current = m_swayRightFrame;
                    float step = m_swayRight->m_frameRate * dt;
                    if (target - current > step) {
                        m_swayRightFrame = current + step;
                        if (m_swayRightFrame > target) {
                            m_swayRightFrame = target;
                        }
                        if (m_swayRightFrame > (float)(m_swayRightFrames - 1)) {
                            m_swayRightFrame = m_swayRightFrame - 1.0f;
                        }
                    } else if (current - target > step) {
                        m_swayRightFrame = current - step;
                        if (m_swayRightFrame < 0.0f) {
                            m_swayRightFrame = 0.0f;
                        }
                    }
                    m_animController->SetAnimation(m_swayRight, m_swayRightFrame, m_blendTime);
                    m_animController->Advance(0.0f, true);
                }
            }
        } else if (m_driver) {
            m_animController->Advance(1000.0f * dt, true);
        }

        if (m_unk2E8 && m_unk2E4) {
            m_unk2E8->Advance(1000.0f * dt, false);
        }
    }
    fn_80171734(m_driver->GetPose(), &m_driverTransform);
}

// NONMATCHING: frame 0xD8 vs 0xD0 (one 8-byte slot short below rest; stack offsets of restWorld / translation / the fabs temps shift), the target schedules the rest.x load before the up/right row loads, and offset x/z land in swapped fp registers; fp register assignment otherwise identical
// 0x800ADD78
void VehicleAIRenderData::UpdateHeadSpring(float dt) {
    rmt::Vector up = *(rmt::Vector*)m_transform.m[1];
    rmt::Vector right = *(rmt::Vector*)m_transform.m[0];
    rmt::Vector rest = m_headSpring.m_rest;
    rest.Transform(m_transform);
    rmt::Vector d;
    d.Sub(rest, m_headSpring.m_world);
    float localY = d.DotProduct(up);
    float localX = d.DotProduct(right);
    float forceX = localX * m_headSpring.m_stiffness;
    float forceY = localY * m_headSpring.m_stiffness;
    if (localY > 0.0f) {
        forceY *= 2.0f;
    }
    float dampX = -1.0f * (m_headSpring.m_velocityX * m_headSpring.m_damping);
    float dampY = -1.0f * (m_headSpring.m_velocityY * m_headSpring.m_damping);
    m_headSpring.m_velocityX += dt * (forceX + dampX) / m_headSpring.m_mass;
    float gravity = 0.0f;
    m_headSpring.m_velocityY += dt * (dampY + (forceY + gravity)) / m_headSpring.m_mass;
    float stepX = m_headSpring.m_velocityX * dt;
    float stepY = m_headSpring.m_velocityY * dt;
    m_headSpring.m_local.x += stepX;
    if (m_unk474) {
        m_headSpring.m_local.y += 0.5f * FAbs(stepY);
    } else {
        m_headSpring.m_local.y += stepY;
    }
    if (m_headSpring.m_local.y < m_headSpring.m_rest.y - m_headSpring.m_limitY) {
        m_headSpring.m_local.y = m_headSpring.m_rest.y - m_headSpring.m_limitY;
    }
    if (m_headSpring.m_local.y > m_headSpring.m_rest.y + m_headSpring.m_limitY) {
        m_headSpring.m_local.y = m_headSpring.m_rest.y + m_headSpring.m_limitY;
    }
    if (m_headSpring.m_local.x < m_headSpring.m_rest.x - m_headSpring.m_limitX) {
        m_headSpring.m_local.x = m_headSpring.m_rest.x - m_headSpring.m_limitX;
    }
    if (m_headSpring.m_local.x > m_headSpring.m_rest.x + m_headSpring.m_limitX) {
        m_headSpring.m_local.x = m_headSpring.m_rest.x + m_headSpring.m_limitX;
    }
    m_headSpring.m_world.x = m_headSpring.m_local.x;
    m_headSpring.m_world.y = m_headSpring.m_local.y;
    m_headSpring.m_world.z = m_headSpring.m_local.z;
    m_headSpring.m_world.Transform(m_transform);
    rmt::Vector restWorld = m_headSpring.m_rest;
    restWorld.Transform(m_transform);
    rmt::Vector offset;
    offset.Sub(m_headSpring.m_world, restWorld);
    rmt::Vector translation = *(rmt::Vector*)m_driverTransform.m[3];
    translation.Add(offset);
    m_driverTransform.FillTranslate(translation);
}

// NONMATCHING: frame 0xB0 vs 0xA8 and rest.x load scheduling, as in UpdateHeadSpring
// 0x800AE064
void VehicleAIRenderData::UpdatePassengerSpring(float dt) {
    rmt::Vector up = *(rmt::Vector*)m_transform.m[1];
    rmt::Vector right = *(rmt::Vector*)m_transform.m[0];
    rmt::Vector rest = m_passengerSpring.m_rest;
    rest.Transform(m_transform);
    rmt::Vector d;
    d.Sub(rest, m_passengerSpring.m_world);
    float localY = d.DotProduct(up);
    float localX = d.DotProduct(right);
    float forceX = localX * m_passengerSpring.m_stiffness;
    float forceY = localY * m_headSpring.m_stiffness;
    if (localY > 0.0f) {
        forceY *= 2.0f;
    }
    float dampX = -1.0f * (m_passengerSpring.m_velocityX * m_passengerSpring.m_damping);
    float dampY = -1.0f * (m_passengerSpring.m_velocityY * m_passengerSpring.m_damping);
    m_passengerSpring.m_velocityX += dt * (forceX + dampX) / m_passengerSpring.m_mass;
    float gravity = 0.0f;
    m_passengerSpring.m_velocityY += dt * (dampY + (forceY + gravity)) / m_passengerSpring.m_mass;
    float stepX = m_passengerSpring.m_velocityX * dt;
    float stepY = m_passengerSpring.m_velocityY * dt;
    m_passengerSpring.m_local.x += stepX;
    if (m_unk474) {
        m_passengerSpring.m_local.y += 0.5f * FAbs(stepY);
    } else {
        m_passengerSpring.m_local.y += stepY;
    }
    if (m_passengerSpring.m_local.y < m_passengerSpring.m_rest.y - 0.5f * m_passengerSpring.m_limitY) {
        m_passengerSpring.m_local.y = m_passengerSpring.m_rest.y - 0.5f * m_passengerSpring.m_limitY;
    }
    if (m_passengerSpring.m_local.y > m_passengerSpring.m_rest.y + m_passengerSpring.m_limitY) {
        m_passengerSpring.m_local.y = m_passengerSpring.m_rest.y + m_passengerSpring.m_limitY;
    }
    if (m_passengerSpring.m_local.x < m_passengerSpring.m_rest.x - m_passengerSpring.m_limitX) {
        m_passengerSpring.m_local.x = m_passengerSpring.m_rest.x - m_passengerSpring.m_limitX;
    }
    if (m_passengerSpring.m_local.x > m_passengerSpring.m_rest.x + m_passengerSpring.m_limitX) {
        m_passengerSpring.m_local.x = m_passengerSpring.m_rest.x + m_passengerSpring.m_limitX;
    }
    m_passengerSpring.m_world.x = m_passengerSpring.m_local.x;
    m_passengerSpring.m_world.y = m_passengerSpring.m_local.y;
    m_passengerSpring.m_world.z = m_passengerSpring.m_local.z;
    m_passengerSpring.m_world.Transform(m_transform);
    VectorCopy(m_passengerJoint, m_passengerSpring.m_local);
}

// 0x800AE2E4
void VehicleAIRenderData::OnDialogStart(IVoiceDialog* dialog, int event) {}

// 0x800AE2E8
void VehicleAIRenderData::OnDialogStop(IVoiceDialog* dialog) {}

// 0x800AE2EC
void DriverDialogCallback::vf0C(int event) {}

// 0x800AE2F0
void DriverDialogCallback::vf10(int event) {
    GetDriverDialog(m_owner->GetPlayerIndex())->ClearCallback(m_owner->m_dialogCallback);
    m_owner->m_dialogActive = false;
}

// 0x800AE358
// (__sinit_VehicleAIRenderData_cpp: the statics above)

// (merged from pure3d/tCompositeDrawable.cpp)
// @rename 0x800AE394 Display__18tCompositeDrawableFv
// (merged from game/DriverDialogCallback_2.cpp)
// @rename 0x800AE3B4 vf08__20DriverDialogCallbackFv
// @rename 0x800AE3B8 Cast__35tSafeEntityCaster<14tPoseAnimation>FP7tEntity
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
