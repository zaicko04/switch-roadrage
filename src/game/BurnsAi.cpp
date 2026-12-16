// UNIT-NOTE: the BurnsAi TU: .text 0x8008C1AC-0x8008CEEC (__sinit 0x8008CE84; weak tail
// 0x8008CED8-0x8008CEEC = the two EventListener thunks and vf6C, the provisional unit
// game/BurnsAi_2.cpp), __vt__7BurnsAi 0x802125E4, __vt__19BurnsEventRecipient 0x80212708, .sdata
// 0x802A2C10.. ("burns", "Cars", "sit"), .sbss 0x802A91E0-0x802A91E8, .sdata2
// 0x802AA760-0x802AA788, .bss 0x8027C1A8-0x8027C1D8.
#include "pure3d/tEvent.h" // first: the real tEntity / tFrameController win over the game stand-ins
#include "pure3d/tCamera.h"
#include "game/BurnsAi.h"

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

// TODO(header): pure3d context, inventory, matrix stack and camera (see game/Pedestrian.cpp and
// game/cGridRenderable.cpp)
struct tInventoryFlags {
    bool GetFlag() { return m_unk10; }
    void SetFlag(bool b) { m_unk10 = b; }
    unsigned char m_pad0[0x10];
    bool m_unk10; // 0x10
};
struct tContext {
    tInventoryFlags* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tInventoryFlags* p3dInventory() { return (*fn_801402F0())->m_inventory; }
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();               // 0x10
    virtual void Push();                       // 0x14
    virtual void Pop();                        // 0x18
    virtual void Multiply(const rmt::Matrix* matrix); // 0x1C
};
extern "C" tMatrixStack* fn_80143198(tContext* context, int i); // tContext::GetMatrixStack
inline tMatrixStack* p3dStack() { return fn_80143198(*fn_801402F0(), 0); }
struct tSphere {
    rmt::Vector centre; // 0x0
    float radius;       // 0xC
};
extern "C" void fn_801558CC(tCamera* camera, rmt::Vector* out); // GetWorldPosition
class tDrawable : public tEntity {
public:
    virtual void Display();                          // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void GetBoundingSphere(tSphere* sphere); // 0x1C
};
// end TODO(header)

// TODO(header): the current camera (game/CGameSettings.cpp)
tCamera* fn_80018C18();
// end TODO(header)

// TODO(header): tWorldObject slot 0x14 takes the transform by value
class tWorldObjectTransform : public tEntity {
public:
    virtual void vf0C();
    virtual void vf10();
#ifdef PORT
    // tWorldObject::SetFullTransform(const rmt::Matrix*): PowerPC passes a struct "by value" as
    // a pointer to a copy; x86 copies it onto the stack.
    virtual void SetTransformByValue(const rmt::Matrix* m); // 0x14
#else
    virtual void SetTransformByValue(rmt::Matrix m); // 0x14
#endif
};
// end TODO(header)

// TODO(header): tAIMoveableObject / radmath helpers
extern "C" void fn_80081448(tAIMoveableObject* object);
extern "C" rmt::Matrix* fn_8008B434(tWorldObject* object);  // GetTransform
extern "C" void fn_801A24CC(rmt::Matrix* m, rmt::Vector* v); // FillTranslate
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
#ifdef PORT
inline void SetTransformV(tAIMoveableObject* o, rmt::Matrix m) { ((tWorldObjectTransform*)o)->SetTransformByValue(&m); }
#else
inline void SetTransformV(tAIMoveableObject* o, rmt::Matrix m) { ((tWorldObjectTransform*)o)->SetTransformByValue(m); }
#endif
inline float Distance(const rmt::Vector& a, const rmt::Vector& b) {
    rmt::Vector d;
    d.Sub(a, b);
    return d.Magnitude();
}
// end TODO(header)

// TODO(header): animation event recipients (game side)
class animEventRecipient : public tEventRecipient {
public:
    animEventRecipient(void* owner) : m_owner(owner) {}
    void* m_owner; // 0x10
    unsigned int m_unk14; // 0x14 (never set here; the objects are newed with size 0x18)
};
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;              // 0x0
    int m_unk4;            // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// .sbss 0x802A91E4
unsigned int BurnsAi::s_waitTime;

// where Burns sits in his car
static rmt::Vector s_seatOffset(4.3f, 1.4f, -9.08f);

// Forwards the animation events of Burns' model. vtable 0x80212708, size 0x18
class BurnsEventRecipient : public animEventRecipient {
public:
    BurnsEventRecipient(BurnsAi* burns) : animEventRecipient(burns) {}
    virtual ~BurnsEventRecipient();
    virtual void HandleEvent(tEvent* event, void* userData);
};

// 0x8008C1AC
BurnsAi::BurnsAi(int unk) {
    m_unk120 = 0.0f;
    m_unk124 = unk;
    m_unk12C = 0.0f;
}

// NONMATCHING: frame 0xF0 vs 0xF8 (8 bytes of slack above the identity matrix); code and all
// stack offsets otherwise identical.
// 0x8008C21C
void BurnsAi::Init() {
    bool flag = p3dInventory()->GetFlag();
    p3dInventory()->SetFlag(false);
    fn_8008122C(this, "burns", "burns", "Cars", "burns");
    p3dInventory()->SetFlag(flag);
    tEventRecipient* recipient = new BurnsEventRecipient(this);
    fn_80081920(this, recipient);
    fn_80080514(this, 0x80000001, this, 0, 0);
    rmt::Matrix transform;
    transform.Identity();
    SetTransformV(this, transform);
    fn_80081448(this);
    fn_80081794(this, "sit");
    lbl_80269D84.AddListener(this, 0x49, 0);
    lbl_80269D84.AddListener(this, 0x4A, 0);
    lbl_80269D84.AddListener(this, 0x48, 0);
    lbl_80269D84.AddListener(this, 0x47, 0);
    lbl_80269D84.AddListener(this, 0x45, 0);
}

// 0x8008C468
void BurnsEventRecipient::HandleEvent(tEvent* event, void* userData) {}

// 0x8008C46C
bool BurnsAi::HandleMessage(unsigned int state, AIMessage* message, int unk) {
    if (state == 0) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_800804B8(this, 1, true);
            return true;
        } else if (type == 5) {
            fn_800804B8(this, 7, false);
            return true;
        }
    } else if (state == 1) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        } else if (type == AI_UPDATE) {
            return true;
        } else if (type == 6) {
            fn_800804B8(this, 2, false);
            return true;
        } else if (type == 7) {
            fn_800804B8(this, 2, false);
            return true;
        } else if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 10) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            m_unk130 = s_waitTime;
            return true;
        } else if (type == AI_UPDATE) {
            m_unk130 -= m_unkB0;
            if (m_unk130 < 0.0f) {
                fn_800804B8(this, 1, true);
            }
            return true;
        } else if (type == AI_EXIT) {
            m_unk130 = 0.0f;
            return true;
        }
    } else if (state == 2) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        } else if (type == AI_UPDATE) {
            m_unk120 += m_unkB0;
            return true;
        } else if (type == 8) {
            fn_800804B8(this, 5, true);
            return true;
        } else if (type == 3) {
            fn_800804B8(this, 4, true);
            return true;
        } else if (type == 4) {
            fn_800804B8(this, 8, true);
            return true;
        } else if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 6) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        } else if (type == AI_UPDATE) {
            return true;
        } else if (type == 8) {
            fn_800804B8(this, 3, true);
            return true;
        } else if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 7) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        } else if (type == AI_UPDATE) {
            return true;
        } else if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 8) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        } else if (type == AI_UPDATE) {
            fn_800804B8(this, 9, true);
            return true;
        } else if (type == 4) {
            return true;
        } else if (type == 3) {
            return true;
        }
    } else if (state == 4) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_800804B8(this, 9, true);
            return true;
        } else if (type == AI_UPDATE) {
            return true;
        } else if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 9) {
    } else if (state == 5) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            m_unk120 = 0.0f;
            return true;
        } else if (type == AI_UPDATE) {
            m_unk120 += m_unkB0;
            if (m_unk120 > 3.0f) {
                fn_800804B8(this, 9, true);
            }
            return true;
        } else if (type == 3) {
            fn_800804B8(this, 4, true);
            return true;
        } else if (type == 4) {
            fn_800804B8(this, 8, true);
            return true;
        } else if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 3) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            m_unk120 = 0.0f;
            return true;
        } else if (type == AI_UPDATE) {
            m_unk120 += m_unkB0;
            fn_800804B8(this, 7, true);
            return true;
        } else if (type == AI_EXIT) {
            return true;
        }
    } else {
        return false;
    }
    return false;
}

#ifdef PORT
extern "C" float port_drawdist(int kind);
#endif

// NONMATCHING: frame 0x138 vs 0x140 (the target has 4 bytes between the sphere and the saved
// registers, which shifts every local); code otherwise identical.
// 0x8008CA20
void BurnsAi::Display() {
    tCamera* camera = fn_80018C18();
    fn_80081448(this);
    fn_80081154(this);
    float farPlane = camera->GetFarPlane();
#ifdef PORT
    camera->SetFarPlane(250.0f * port_drawdist(1)); // draw distance (gx_state.cpp)
#else
    camera->SetFarPlane(250.0f);
#endif
    tSphere sphere;
    ((tDrawable*)m_drawable)->GetBoundingSphere(&sphere);
    rmt::Vector centre = sphere.centre;
    rmt::Matrix transform = *fn_8008B434(this);
    rmt::Vector position = *GetPosition();
    fn_801A24CC(&transform, &position);
    centre.Transform(transform);
    if (camera->WorldSphereVisible(centre, sphere.radius)) {
        p3dStack()->Push();
        rmt::Vector offset(0.0f, -0.5f, 0.0f);
        rmt::Matrix seat;
        seat.Identity();
        fn_801A24CC(&seat, &offset);
        p3dStack()->Multiply(&seat);
        rmt::Matrix world = *fn_8008B434(this);
        p3dStack()->Multiply(&world);
        rmt::Vector cameraPos;
        fn_801558CC(camera, &cameraPos);
        vf78(Distance(cameraPos, position));
        ((tDrawable*)m_drawable)->Display();
        p3dStack()->Pop();
    }
    camera->SetFarPlane(farPlane);
}

// 0x8008CD84
void BurnsAi::HandleEvent(int id, void* data, unsigned int userData) {}

// 0x8008CD88
BurnsAi::~BurnsAi() {}

// 0x8008CE00
BurnsEventRecipient::~BurnsEventRecipient() {}

// @rename 0x8008CE84 __sinit_BurnsAi_cpp

// (merged from game/BurnsAi_2.cpp)
// @rename 0x8008CED8 @280@HandleEvent__7BurnsAiFiPvUi
// @rename 0x8008CEE0 @280@__dt__7BurnsAiFv
// @rename 0x8008CEE8 vf6C__7BurnsAiFUi
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
