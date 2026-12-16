// UNIT-NOTE: the Pedestrian TU: .text 0x8008696C-0x80087A54 (__sinit 0x800879EC, .ctors
// 0x801FC464; weak tail 0x80087A28-0x80087A54 = vf6C, vf84 and rmt::Vector::MagnitudeSqr, which
// the provisional split put at the start of game/PedestrianManager_3.cpp), .data from 0x80211960
// (the "Passengers" / "passenger" / "goofball" / "%s_VisAnim" string block),
// __vt__24PedestrianEventRecipient 0x80211A3C, __vt__10Pedestrian 0x80211BDC, .sdata
// 0x802A2A10-0x802A2A48, .sdata2 0x802AA6BC-0x802AA6F0, .sbss 0x802A91C0-0x802A91C8.
#include "pure3d/tEvent.h" // first: the real tEntity / tFrameController win over the game stand-ins
#include "radmath/vector.hpp" // rmt::CartesianToPolar
#include "game/Pedestrian.h"
#include "game/CGameSettings.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* buf, const char* format, ...);
// end TODO(header)

// TODO(header): pure3d inventory lookup (see game/Passenger_2.cpp)
class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity);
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
};
struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
extern "C" unsigned long long fn_80146F38(const char* name); // tEntity::MakeUID
struct tInventoryFlags {
    bool GetFlag() { return m_unk10; }
    void SetFlag(bool b) { m_unk10 = b; }
    unsigned char m_pad0[0x10];
    bool m_unk10; // 0x10
};
inline tInventoryFlags* p3dInventory() { return (tInventoryFlags*)(*fn_801402F0())->m_inventory; }
template <class T>
inline T* p3dFind(const char* name) {
    tInventory* inventory = (*fn_801402F0())->m_inventory;
    unsigned long long uid = fn_80146F38(name);
    T* result;
    {
        tSafeEntityCaster<T> caster;
        result = (T*)inventory->Find(&caster, uid);
    }
    return result;
}
class tCompDrawVisibilityAnimationController : public tEntity {};
class tDrawable : public tEntity {};
class tGeometry : public tDrawable {};
// end TODO(header)

// TODO(header): animation event recipients (game side)
class animEventRecipient : public tEventRecipient {
public:
    animEventRecipient(void* owner) : m_owner(owner) {}
    void* m_owner; // 0x10
    unsigned int m_unk14; // 0x14 (never set here; the objects are newed with size 0x18)
};
// end TODO(header)

// TODO(header): voice manager
class VoiceManager {
    unsigned char m_pad0[0x100];
};
extern "C" void fn_8008EF9C(VoiceManager* manager, const char* name, PedestrianVoice** out);
extern "C" VoiceManager lbl_8026AD9C;
extern "C" const char* __RTTI__18passenger_shadow01; // "passenger_shadow01"
// end TODO(header)

// TODO(header): cGridManager (only what is used here; see game/cGridManager.h)
class cGridManager {
public:
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x, float z);
    unsigned char m_pad0[0x94];
};
extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

// TODO(header): players, their cars and misc (see game/Passenger_2.cpp)
class tPlayerDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual rmt::Vector* GetPosition(); // 0x14
    void GetVelocity(rmt::Vector* out) {
        out->x = m_velocity.x;
        out->y = m_velocity.y;
        out->z = m_velocity.z;
    }
    unsigned char m_pad4[0xAC];
    rmt::Vector m_velocity; // 0xB0
};
struct tPlayerCar {
    unsigned char m_pad0[0x128];
    tPlayerDrawable* m_drawable; // 0x128
};
struct tPlayerInfo {
    unsigned char m_pad0[0xC];
    tPlayerCar* m_car; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" tPlayerInfo lbl_8026AA48[];
extern "C" float fn_80081488(tAIMoveableObject* object, tPlayerCar* car); // distance
extern "C" rmt::Matrix* fn_8008B434(tWorldObject* object);              // GetTransform
extern "C" bool fn_8009FB68(tPlayerInfo* players, rmt::Vector* pos);     // is inside a car
extern "C" void fn_801A1FE4(rmt::Matrix* m);                             // clear the translation
extern "C" void fn_801A2094(rmt::Matrix* m, float angle);                // FillRotateY
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" int fn_800FF94C();                                            // rand
struct tCollisionOwner {
    unsigned char m_pad0[0x114];
    int m_unk114; // 0x114
};
struct tCollision {
    unsigned char m_pad0[0x10];
    tCollisionOwner* m_owner; // 0x10
};
struct tPhysicsShape {
    unsigned char m_pad0[0x1C];
    float m_unk1C; // 0x1C
};
// end TODO(header)

#include "game/EventListener.h"
extern "C" EventManager lbl_80269D84;

// TODO(header): AIMessage (game/CAIMessageRouter.h)
struct AIMessage {
    tAIMoveableObject* m_target; // 0x0
    int m_unk4;                  // 0x4
    unsigned int m_time;         // 0x8
    unsigned int m_type;         // 0xC
};
// end TODO(header)

// AI message types delivered by the router
enum {
    AI_ENTER = 0x80000001,
    AI_EXIT = 0x80000002,
    AI_UPDATE = 0x80000003
};

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

inline void VScale(rmt::Vector& v, float s) {
    v.x *= s;
    v.y *= s;
    v.z *= s;
}
inline void VAdd(rmt::Vector& v, const rmt::Vector& a) {
    v.x += a.x;
    v.y += a.y;
    v.z += a.z;
}
inline float Pedestrian::PredictMiss(const rmt::Vector& carPos, const rmt::Vector& velocity,
                                      float distance, float& time) {
    rmt::Vector predicted;
    predicted.x = velocity.x;
    predicted.y = velocity.y;
    predicted.z = velocity.z;
    time = distance / predicted.Magnitude();
    VScale(predicted, time);
    VAdd(predicted, carPos);
    rmt::Vector diff;
    diff.x = predicted.x;
    diff.y = predicted.y;
    diff.z = predicted.z;
    rmt::Vector* p = GetPosition();
    diff.x -= p->x;
    diff.y -= p->y;
    diff.z -= p->z;
    return diff.Magnitude();
}
inline float Fabs(float x) {
    float r = rmt::Abs(x);
    return r;
}
inline bool IsBetween(float v, float lo, float hi) {
    return v >= lo && v <= hi;
}

// the heading the pedestrian runs away in
static float s_heading;

// Forwards the animation events of a pedestrian's model to it. vtable 0x80211A3C, size 0x18
class PedestrianEventRecipient : public animEventRecipient {
public:
    PedestrianEventRecipient(Pedestrian* pedestrian) : animEventRecipient(pedestrian) {}
    virtual ~PedestrianEventRecipient();
    virtual void HandleEvent(tEvent* event, void* userData);
};

// 0x8008696C
Pedestrian::Pedestrian() {
    m_voice = 0;
    m_unk124 = false;
    m_unk134 = 0;
    m_unkD8 = false;
}

// 0x800869BC
Pedestrian::~Pedestrian() {
    if (m_voice != 0) {
        m_voice->Release();
    }
}

// 0x80086A3C
// NONMATCHING: frame 0x260 vs 0x2E0 (the p3dFind inline-temporary gap, see game/Passenger_2.cpp); code identical
void Pedestrian::Init(const char* name) {
    bool flag = p3dInventory()->GetFlag();
    p3dInventory()->SetFlag(false);
    fn_8008122C(this, name, name, "Passengers", "passenger");
    fn_8008EF9C(&lbl_8026AD9C, "goofball", &m_voice);
    p3dInventory()->SetFlag(flag);
    tEventRecipient* recipient = new PedestrianEventRecipient(this);
    fn_80081920(this, recipient);
    fn_80080514(this, 0x80000001, this, 0, 0);
    vf80();
    char visName[256];
    sprintf(visName, "%s_VisAnim", name);
    fn_80081944(this, p3dFind<tCompDrawVisibilityAnimationController>(visName));
    vf78(999999.0f);
    char shadowName[256];
    sprintf(shadowName, __RTTI__18passenger_shadow01);
    m_shadow = p3dFind<tGeometry>(shadowName);
}

// 0x80086C50
void Pedestrian::vf80() {
    m_unk138 = GetDrawData()->m_unk224;
}

// 0x80086C6C
float Pedestrian::vf7C() {
    return m_unk138 - 0.73f;
}

// 0x80086C7C
// NONMATCHING: frame 0x180 vs 0x148 (inline-local stack slots laid out differently); instructions otherwise identical
bool Pedestrian::HandleMessage(unsigned int state, AIMessage* message, int unk) {
    if (state == 0) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == 0) {
            fn_800804B8(this, 9, true);
            return true;
        }
    } else if (state == 9) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_80081794(this, "hit");
            m_unk10C = false;
            return true;
        }
        if (type == AI_UPDATE) {
            rmt::Matrix transform = *GetTransform();
            rmt::Vector up(0.0f, 1.0f, 0.0f);
            float dot = Fabs(up.x * transform.m[2][0] + up.y * transform.m[2][1] +
                                 up.z * transform.m[2][2]);
            if (Fabs(m_physics->m_velocity.y) < 5.0f && IsBetween(dot, 0.9f, 1.1f)) {
                vf74("dead");
            } else {
                vf74("hit");
            }
            if (m_physics->GetType() == 2) {
                rmt::Matrix identity;
                identity.Identity();
                rmt::Vector* p = GetPosition();
                rmt::Vector pos;
                pos.x = p->x;
                pos.y = p->y;
                pos.z = p->z;
                rmt::Vector normal;
                lbl_8026A92C.GetHeight(this, &pos.y, &normal, 0, pos.x, pos.z);
                SetPosition(&pos);
                SetTransform(&identity);
                fn_800804B8(this, 1, true);
            }
            return true;
        }
        if (type == 0) {
            return true;
        }
        if (type == AI_EXIT) {
            m_unkB5 = false;
            return true;
        }
    } else if (state == 3) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            int count = 4;
            if (lbl_80269DA4.m_unk4 == 5) {
                count = 2;
            }
            switch (fn_800FF94C() % count) {
            case 0:
                fn_800804B8(this, 5, true);
                break;
            case 1:
                fn_800804B8(this, 6, true);
                break;
            case 2:
                fn_800804B8(this, 4, true);
                break;
            case 3:
                fn_800804B8(this, 4, true);
                break;
            }
            return true;
        }
        if (type == AI_UPDATE) {
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 5) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_80081794(this, "freeze");
            return true;
        }
        if (type == AI_UPDATE) {
            fn_800874CC();
            return true;
        }
        if (type == 2) {
            fn_80081794(this, "freeze");
            return true;
        }
        if (type == 3) {
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 6) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_80081794(this, "cower");
            return true;
        }
        if (type == AI_UPDATE) {
            fn_800874CC();
            return true;
        }
        if (type == 2) {
            fn_80081794(this, "cower1");
            return true;
        }
        if (type == 3) {
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 7) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_80081794(this, "cower2");
            return true;
        }
        if (type == AI_UPDATE) {
            fn_800874CC();
            return true;
        }
        if (type == 2) {
            fn_80081794(this, "cower2");
            return true;
        }
        if (type == 3) {
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 4) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            m_unkDC = m_unkE0 = s_heading;
            m_unkEC = 1.0f;
            fn_80081794(this, "run");
            rmt::Vector target(0.0f, 0.0f, -5.114822f);
            rmt::Matrix rotation;
            fn_801A2094(&rotation, m_unkE0);
            fn_801A1FE4(&rotation);
            target.Transform(rotation);
            rmt::Vector* p = GetPosition();
            target.x += p->x;
            target.y += p->y;
            target.z += p->z;
            rmt::Vector normal;
            lbl_8026A92C.GetHeight(this, &target.y, &normal, 0, target.x, target.z);
            target.y += ((tPhysicsShape*)m_physics->m_unk3C)->m_unk1C;
            fn_800809D8(this, &target);
            m_unkF8 = -3.0f;
            return true;
        }
        if (type == AI_UPDATE) {
            fn_80080728(this, m_unkB0);
            return true;
        }
        if (type == 1) {
            m_unkF8 = 0.0f;
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 1) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_80081794(this, "idle");
            m_unk10C = false;
            return true;
        }
        if (type == AI_UPDATE) {
            fn_800874CC();
            return true;
        }
        if (type == 4) {
            fn_800804B8(this, 3, false);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else {
        return false;
    }
    return false;
}

// 0x800874CC
// NONMATCHING: frame 0x120 vs 0xC8, and the nearest-car loop keeps the target car in an extra saved GPR (r26-r30 vs r27-r31) with f26/f28 swapped
void Pedestrian::fn_800874CC() {
    tPlayerCar* nearest = 0;
    float best = 0.0f;
    for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        if (lbl_8026AA48[i].m_car) {
            float closeness = 1.0f / fn_80081488(this, lbl_8026AA48[i].m_car);
            if (best < closeness) {
                best = closeness;
                nearest = lbl_8026AA48[i].m_car;
            }
        }
    }
    float distance = 1.0f / best;
    rmt::Vector carPos = *nearest->m_drawable->GetPosition();
    float time;
    float miss = PredictMiss(carPos, nearest->m_drawable->m_velocity, distance, time);
    if (time < 1.0f && miss < 3.0f) {
        rmt::Matrix* transform = fn_8008B434(this);
        float sx = transform->m[0][0];
        float sy = transform->m[0][1];
        float sz = transform->m[0][2];
        rmt::Vector* p = GetPosition();
        if ((p->x - carPos.x) * sx + (p->y - carPos.y) * sy + (p->z - carPos.z) * sz < 0.0f) {
        } else {
            sx *= -1.0f;
            sy *= -1.0f;
            sz *= -1.0f;
        }
        rmt::Vector target;
        target.x = sx;
        target.y = sy;
        target.z = sz;
        float scale = -5.114822f;
        target.x *= scale;
        target.y *= scale;
        target.z *= scale;
        p = GetPosition();
        target.x += p->x;
        target.y += p->y;
        target.z += p->z;
        if (fn_8009FB68(lbl_8026AA48, &target)) {
            sx *= -1.0f;
            sz *= -1.0f;
        }
        float r = 0.0f;
        rmt::CartesianToPolar(sz, sx, &r, &s_heading);
        fn_80080514(this, 4, this, 0, 0);
    } else if (distance < 300.0f) {
        rmt::Vector* p = GetPosition();
        float dx = p->x - carPos.x;
        float dz = p->z - carPos.z;
        float heading = 0.0f;
        float r = 0.0f;
        rmt::CartesianToPolar(dz, dx, &r, &heading);
        m_unkDC = m_unkE0 = heading;
        m_unkEC = 1.0f;
        fn_80080514(this, 3, this, 0, 0);
    } else {
        fn_80080514(this, 5, this, 0, 0);
    }
}

// 0x800878B0
void PedestrianEventRecipient::HandleEvent(tEvent* event, void* userData) {}

// 0x800878B4
// NONMATCHING: the two Fabs temporaries sit at 0x28/0x2C instead of 0x2C/0x30; code otherwise identical
void Pedestrian::OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse) {
    if (Fabs(impulse) < 0.00001f) {
        return;
    }
    if (!m_unkB5 && collision->m_owner->m_unk114 < 2) {
        Pedestrian* pedestrian = this;
        lbl_80269D84.TriggerEvent(0x27, &pedestrian);
    }
    tAIMoveableObject::OnCollision(collision, pos, impulse);
}

// 0x80087968
PedestrianEventRecipient::~PedestrianEventRecipient() {}

// @rename 0x800879EC __sinit_Pedestrian_cpp
// @rename 0x80087A28 vf6C__10PedestrianFUi
// @rename 0x80087A2C vf84__10PedestrianFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
