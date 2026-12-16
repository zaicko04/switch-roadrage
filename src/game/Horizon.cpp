// The Horizon TU: .text 0x80061D60-0x80062244, .data 0x8020DB50-0x8020DCE0, sdata2 0x802AA288-0x802AA2A0.
// UNIT-NOTE: game/unk_80062208.cpp (0x80062208-0x80062244) is this TU's __sinit (the header-level
// statics below); it #includes this file. The tSafeEntityCaster<tMultiController>/<tDrawable>
// vtables used here are the deduplicated copies from other TUs (0x802064A8, 0x8020B9C0).
#include "game/Horizon.h"

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
#ifndef RMT_VECTOR_TODO
#define RMT_VECTOR_TODO
namespace rmt {
class Vector {
public:
    Vector() {}
    Vector(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    float x, y, z;
};
}
#endif
// Kept as a stand-in (not radmath/radmath.hpp): Horizon::Display's copied matrix lands 4 bytes
// higher in the frame with the real rmt::Matrix (user-declared Matrix()) than in the original.
namespace rmt {
class Matrix {
public:
    Vector Row(int i) const { return Vector(m[i][0], m[i][1], m[i][2]); }
    float m[4][4];
};
}
// end TODO(header)

// TODO(header): Pure3D stand-ins (tRefCounted, tEntity, tDrawable, tMultiController, inventory,
// context, matrix stack, pddi render context)
class tRefCounted;
extern "C" void fn_8015A4C0(tRefCounted* obj); // tRefCounted::Release

class tRefCounted {
public:
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }

    int m_refCount; // 0x4
};

class tEntity : public tRefCounted {
public:
    unsigned long long m_uid; // 0x8
};

class tDrawable : public tEntity {
public:
    virtual void Display(); // 0xC
};

class tFrameController : public tEntity {
public:
    virtual void Advance(float deltaTime, bool update); // 0xC
};

class tMultiController : public tFrameController {};

extern "C" unsigned long long fn_80146F38(const char* name); // tEntity::MakeUID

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
    virtual void SetZWrite(bool enable); // 0x148
    virtual bool GetZWrite();            // 0x14C
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                 // 0x10
    virtual void Push();                         // 0x14
    virtual void Pop();                          // 0x18
    virtual void Multiply(const rmt::Matrix& m); // 0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Translate(float x, float y, float z); // 0x38
    void Translate(const rmt::Vector& v) { Translate(v.x, v.y, v.z); }
};

struct tContextData {
    tInventory* m_inventory;            // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_renderContext; // 0xEC
};

struct tContext {
    tContextData* m_data; // 0x0
};

extern "C" tContext* fn_801402F0();                             // p3d context accessor
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor

inline tContextData* p3dData() {
    tContextData* data = fn_801402F0()->m_data;
    return data;
}
inline tInventory* p3dInventory() { return p3dData()->m_inventory; }

template <class T>
inline T* p3dFind(const char* name) {
    T* result = p3dInventory()->Find<T>(name);
    return result;
}
inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dData()->m_renderContext;
    return pddi;
}
inline tMatrixStack* p3dStack() { return fn_80143198(p3dData(), 0); }
// end TODO(header)

// TODO(header): the local player's vehicle (lbl_8026AA48)
struct VehiclePart {
    unsigned char m_pad0[0x84];
    rmt::Matrix m_transform; // 0x84
};
struct Vehicle {
    unsigned char m_pad0[0x120];
    VehiclePart* m_part; // 0x120
};
struct Player {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" Player lbl_8026AA48[2];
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

// 0x80061D60
Horizon::Horizon() {
    m_horizon = 0;
    m_clouds = 0;
    m_controller = 0;
}

// 0x80061D8C
Horizon::~Horizon() {
    Unload();
}

// 0x80061E00
void Horizon::Update(unsigned int elapsed) {
    if (m_controller) {
        m_controller->Advance((float)elapsed / 5.0f, true);
    }
}

// 0x80061E5C
void Horizon::Load() {
    m_controller = p3dFind<tMultiController>("CloudController");
    if (m_controller) {
        m_controller->AddRef();
    }
    m_horizon = p3dFind<tDrawable>("horizonShape1");
    if (m_horizon) {
        m_horizon->AddRef();
    }
    m_clouds = p3dFind<tDrawable>("CloudGroup");
    if (m_clouds) {
        m_clouds->AddRef();
    }
}

// 0x80061FD0
void Horizon::Unload() {
    if (m_controller) {
        fn_8015A4C0(m_controller);
        m_controller = 0;
    }
    if (m_horizon) {
        fn_8015A4C0(m_horizon);
        m_horizon = 0;
    }
    if (m_clouds) {
        fn_8015A4C0(m_clouds);
        m_clouds = 0;
    }
}

// 0x80062040
// NONMATCHING: the copied transform sits 4 bytes lower in the frame than in the original (0x78 vs 0x74); code otherwise identical
void Horizon::Display() {
    if (m_clouds) {
        rmt::Matrix transform = lbl_8026AA48[0].m_vehicle->m_part->m_transform;
        p3dStack()->Push();
        tMatrixStack* stack = p3dStack();
        rmt::Vector pos = transform.Row(3);
        stack->Translate(pos);
        bool zwrite = p3dPddi()->GetZWrite();
        if (!zwrite) {
#ifdef PORT
            // PORT_WORLD: the panorama of the location the player is in.
            tDrawable* zoneHorizon = (tDrawable*)port_world_horizon();
            if (zoneHorizon) {
                zoneHorizon->Display();
            } else
#endif
            m_horizon->Display();
        }
        p3dPddi()->SetZWrite(false);
        m_clouds->Display();
        p3dPddi()->SetZWrite(zwrite);
        p3dStack()->Pop();
    }
}

// (merged from game/unk_80062208.cpp)
// @rename 0x80062208 __sinit_Horizon_cpp
