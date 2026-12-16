// UNIT-NOTE: the AnimatingObject TU, .text 0x800BE7D0-0x800BF0DC: Normalize, AnimatingTex,
// AnimatingObject, the weak tSafeEntityCaster<tWorldObject>::Cast and its __sinit 0x800BF0A0
// (currently the provisional unit game/unk_800BF0A0.cpp; its ranges should be merged into this one).
#include "game/AnimatingObject.h"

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

// TODO(header): pure3d context
class pddiRenderContext;
class pddiDisplay;
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity(); // 0x10
    virtual void Push();         // 0x14
    virtual void Pop();          // 0x18
    virtual void Multiply(const rmt::Matrix& m); // 0x1C
};
class tEntityStore;
struct tContext {
    tEntityStore* m_inventory; // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_context; // 0xEC
    pddiDisplay* m_display;       // 0xF0
};
extern "C" tMatrixStack* fn_80143198(tContext* context, int i); // tContext::GetMatrixStack
extern "C" tContext** fn_801402F0(); // p3d::context
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
// end TODO(header)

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

// 0x800BE7D0
inline float MagSqr(rmt::Vector* v) { return v->x * v->x + v->y * v->y + v->z * v->z; }
float Normalize(rmt::Vector* v) {
    float mag = MagSqr(v);
    if (mag > 1e-7f) {
        mag = rmt::Sqrt(mag);
        v->x *= 1.0f / mag;
        v->y *= 1.0f / mag;
        v->z *= 1.0f / mag;
    } else {
        mag = 0.0f;
        v->x = v->y = v->z = mag;
    }
    return mag;
}

// 0x800BE8AC
void fn_800BE8AC() {}

// 0x800BE8B0
void fn_800BE8B0() {}

// 0x800BE8B4
AnimatingTex::AnimatingTex() : m_controller(0), m_unk14(0), m_unk18(0) {}

// 0x800BE900
AnimatingTex::~AnimatingTex() {
    if (m_controller) {
        fn_8015A4C0(m_controller);
    }
}

// 0x800BE974
void AnimatingTex::SetFrameController(tAnimationFrameController* controller) {
    if (m_controller) {
        fn_8015A4C0(m_controller);
    }
    m_controller = controller;
    m_controller->AddRef();
}

// 0x800BE9CC
AnimatingObject::AnimatingObject()
    : m_controller(0), m_drawable(0), m_initialised(false), m_bindings(0), m_numBindings(0),
      m_unk28(0), m_unk2C(0), m_broken(false), m_hidden(false) {}

// 0x800BEA30
AnimatingObject::~AnimatingObject() {
    if (m_controller) {
        fn_8015A4C0(m_controller);
    }
    if (m_drawable) {
        fn_8015A4C0(m_drawable);
    }
    if (m_bindings) {
        delete[] m_bindings;
        m_numBindings = 0;
    }
}

// 0x800BEAD0
void AnimatingObject::SetFrameController(tAnimationFrameController* controller) {
    if (m_controller) {
        fn_8015A4C0(m_controller);
    }
    m_controller = controller;
    m_controller->AddRef();
}

// 0x800BEB28
void AnimatingObject::SetDrawable(tCompositeDrawable* drawable) {
    if (m_drawable) {
        fn_8015A4C0(m_drawable);
    }
    m_drawable = drawable;
    m_drawable->AddRef();
    m_initialised = false;
}

// TODO(header): world objects, the entity store, the grid and the game loop
class PhObj {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual short GetState(); // 0x30 12: knocked loose
    unsigned char m_pad4[0x38];
    void* m_unk3C; // 0x3C
};
extern "C" void fn_801285C4(void* obj, int state);
class CellObject {
public:
    unsigned char m_pad0[0x8];
    void* m_cell; // 0x8 the grid cell it is in (0: none)
};
class tWorldObject : public tEntity {
public:
    virtual void Display();                                // 0xC
    virtual void Update(float dt);                         // 0x10
    virtual void SetFullTransform(const rmt::Matrix* matrix); // 0x14
    virtual const rmt::Vector* GetPosition();              // 0x18
    virtual rmt::Matrix* GetTransform();                   // 0x1C
    virtual void SetPosition(const rmt::Vector* pos);      // 0x20
    virtual void SetTransform(const rmt::Matrix* matrix);  // 0x24
    void SetFlag28(bool set);

    unsigned char m_pad10[0x8];
    PhObj* m_physics; // 0x18
    unsigned char m_pad1C[0x64];
    CellObject* m_cellObject; // 0x80
};
class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase() {}
    virtual void* Cast(tEntity* entity) = 0;
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};
class tEntityStore {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
};
class cGridManager {
public:
    void Add(CellObject* object, rmt::Vector* pos);
    void Remove(CellObject* object);
    unsigned char m_pad0[0x94];
};
extern "C" cGridManager lbl_8026A92C;
class GameLoop {
public:
    unsigned int GetState();
    unsigned char m_pad0[0x64];
};
extern "C" GameLoop lbl_80269D14;
extern "C" void fn_80171734(tPose* pose, int i);  // tPose::Evaluate
extern "C" void fn_801A1FE4(rmt::Matrix* m);       // clears the translation
// end TODO(header)

template <class T>
inline T* p3dFind(unsigned long long uid) {
    T* found = p3dContext()->m_inventory->FindUID<T>(uid);
    return found;
}
inline int GetNumElements(tCompositeDrawable* d) {
    int n = d->m_numElements;
    return n;
}
inline tCompositeDrawable::DrawableElement* GetElement(tCompositeDrawable* d, int i) {
    tCompositeDrawable::DrawableElement* e = d->m_elements[i];
    return e;
}

// 0x800BEB88
// NONMATCHING: frame 0x98 vs 0xA0 (two more inline-local slots in the target); code identical
void AnimatingObject::Init() {
    if (m_bindings) {
        delete[] m_bindings;
        m_numBindings = 0;
    }
    int count = GetNumElements(m_drawable);
    Binding* bindings = new Binding[count];
    Binding* binding = bindings;
    int numBound = 0;
    for (int i = 0; i < count; i++) {
        tEntity* drawable = GetElement(m_drawable, i)->GetDrawable();
        tWorldObject* object = p3dFind<tWorldObject>(drawable->GetUID());
        if (object) {
            object->SetFlag28(true);
            binding->m_object = object;
            numBound++;
            binding->m_element = GetElement(m_drawable, i);
            binding++;
            m_hidden = true;
        }
    }
    m_numBindings = numBound;
    if (m_numBindings > 0) {
        m_bindings = new Binding[m_numBindings];
        for (int j = 0; j < m_numBindings; j++) {
            m_bindings[j].m_object = bindings[j].m_object;
            m_bindings[j].m_element = bindings[j].m_element;
        }
    }
    delete[] bindings;
}

// 0x800BED40
AnimatingObject::Binding::Binding() {}

// 0x800BED44
void AnimatingObject::Display() {
    if (!m_hidden) {
        m_drawable->Display();
    }
}

inline void GridAdd(cGridManager* grid, CellObject* object, rmt::Vector pos) {
    grid->Add(object, &pos);
}
inline void GridMove(cGridManager* grid, CellObject* object, rmt::Vector pos) {
    if (object->m_cell) {
        grid->Remove(object);
        GridAdd(grid, object, pos);
    } else {
        GridAdd(grid, object, pos);
    }
}

// 0x800BED80
// NONMATCHING: frame 0xB0 vs 0xD8, and the target hoists the grid manager and the two by-value
// position temporaries into r25/r26/r30/r31 (more callee-saved registers, r24-r31); its first
// loops also start the binding offset at 0 instead of i * 0x14. Logic identical
void AnimatingObject::Update(int elapsed) {
    if (!m_initialised) {
        Init();
        m_initialised = true;
    }
    if (m_broken) {
        return;
    }
    for (int i = 0; i < m_numBindings; i++) {
        if (m_bindings[i].m_object->m_physics->GetState() == 12) {
            m_broken = true;
            for (int i = 0; i < m_numBindings; i++) {
                fn_801285C4(m_bindings[i].m_object->m_physics->m_unk3C, 6);
            }
            return;
        }
    }
    if (lbl_80269D14.GetState() & 0x3B0) {
        m_controller->Advance(elapsed, true);
    }
    if (m_hidden) {
        fn_80171734(m_drawable->GetPose(), 0);
    }
    for (int i = 0; i < m_numBindings; i++) {
        int index = m_bindings[i].m_element->m_poseIndex;
        rmt::Matrix m = m_drawable->GetPose()->m_joints[index].m_worldMatrix;
        rmt::Vector pos = m.Row(3);
        fn_801A1FE4(&m);
        m_bindings[i].m_object->SetPosition(&pos);
        m_bindings[i].m_object->SetTransform(&m);
        GridMove(&lbl_8026A92C, m_bindings[i].m_object->m_cellObject, pos);
    }
}
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv

// 0x800BF0A0
// (__sinit_AnimatingObject_cpp: the header statics; the provisional unit game/unk_800BF0A0.cpp)
