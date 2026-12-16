// The CNavArrow TU: .text 0x8007B690-0x8007BBD4, .data 0x80210748-0x80210830 (the
// tSafeEntityCaster<tDrawable> vtable is the deduplicated copy at 0x8020B9C0), .sdata
// 0x802A2650-0x802A2688, .bss 0x8027BCE8.
// UNIT-NOTE: game/unk_8007BBB4.cpp (0x8007BBB4-0x8007BBD4) is this TU's __sinit (the static
// vector below, .ctors 0x801FC43C); it #includes this file.
#include "game/CNavArrow.h"

// TODO(header): Pure3D stand-ins (tRefCounted, tEntity, tDrawable, inventory, context, matrix
// stack, pddi render context)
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
    virtual void SetZCompare(int mode); // 0xD0
    virtual int GetZCompare();          // 0xD4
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
    virtual void RotateX(float radians);         // 0x20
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
inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = fn_80143198(p3dData(), 0);
    return stack;
}


// One call site in Display goes through one more inline level (an extra frame slot); which
// one is not determinable from the code (every choice gives the same instructions).
inline tMatrixStack* p3dStackX() {
    tMatrixStack* s = p3dStack();
    return s;
}

// radmath helpers
extern "C" void fn_801A2664(rmt::Matrix* m, const rmt::Vector* heading,
                            const rmt::Vector* up);                             // FillHeading
extern "C" void fn_801A24CC(rmt::Matrix* m, const rmt::Vector* pos);            // FillTranslate
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
// end TODO(header)


// The arrow's offset in camera space, set by CNavManager (.sbss).
extern "C" float lbl_802A9098;
extern "C" float lbl_802A909C;
extern "C" float lbl_802A90A0;

static float s_tilt = 10.0f; // degrees
static float s_smooth = 0.2f;

// TODO(header): header-level static of an unknown header (cGridManager has the same one)
static rmt::Vector s_unkVector(4.3f, 1.4f, -9.08f);
// end TODO(header)

// 0x8007B690
CNavArrow::CNavArrow(NavPlayer* player) {
    m_player = player;
    m_unk14 = 0.0f;
    m_visible = true;
    m_reset = true;
    m_target.x = 0.0f;
    m_target.y = 0.0f;
    m_target.z = 0.0f;
    m_shape = p3dFind<tDrawable>("ArrowShape");
    m_shape->AddRef();
}

// 0x8007B77C
CNavArrow::~CNavArrow() {
    fn_8015A4C0(m_shape);
}

// 0x8007B7F0
void CNavArrow::Display() {
    if (m_visible) {
        p3dStackX()->Push();
        p3dStack()->Multiply(m_transform);
        p3dStack()->RotateX(3.143f * (s_tilt / 180.0f));
        bool zwrite = p3dPddi()->GetZWrite();
        p3dPddi()->SetZWrite(false);
        int zcompare = p3dPddi()->GetZCompare();
        p3dPddi()->SetZCompare(1);
        m_shape->Display();
        p3dPddi()->SetZCompare(zcompare);
        p3dPddi()->SetZWrite(zwrite);
        p3dStack()->Pop();
    }
}

// 0x8007B9A0
void CNavArrow::Update() {
    rmt::Vector pos;
    fn_800B29B4(m_player->GetVehicle(), &pos);
    rmt::Vector heading;
    heading.x = m_target.x - pos.x;
    heading.y = m_target.y - pos.y;
    heading.z = m_target.z - pos.z;
    NavCamera* camera = m_player->GetCamera();
    rmt::Vector up;
    fn_801558E8(camera, &up);
    m_transform.Identity();
    fn_801A2664(&m_transform, &heading, &up);
    rmt::Matrix* cameraToWorld = camera->GetCameraToWorld();
    rmt::Vector offset(lbl_802A9098, lbl_802A909C, lbl_802A90A0);
    offset.Transform(*cameraToWorld);
    fn_801A24CC(&m_transform, &offset);
}

// 0x8007BA84
void CNavArrow::SetTarget(rmt::Vector* target) {
    if (m_reset == true) {
        m_target.x = target->x;
        m_target.y = target->y;
        m_target.z = target->z;
        m_reset = false;
        return;
    }
    float s = s_smooth;
    m_target.x *= s;
    m_target.y *= s;
    m_target.z *= s;
    float k = 1.0f - s_smooth;
    target->x *= k;
    target->y *= k;
    target->z *= k;
    m_target.x += target->x;
    m_target.y += target->y;
    m_target.z += target->z;
}

// 0x8007BB40
void CNavArrow::GetDirection(rmt::Vector* out) {
    rmt::Vector pos;
    fn_800B29B4(m_player->GetVehicle(), &pos);
    out->x = m_target.x - pos.x;
    out->y = m_target.y - pos.y;
    out->z = m_target.z - pos.z;
}

// (merged from game/unk_8007BBB4.cpp)
// @rename 0x8007BBB4 __sinit_CNavArrow_cpp
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
