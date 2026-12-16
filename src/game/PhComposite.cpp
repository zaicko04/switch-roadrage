// UNIT-NOTE: the PhComposite TU (a physics skeleton built from a tCompositeDrawable):
// .text 0x8012C930-0x8012D808, .data 0x8024BD10-0x8024BF68, .sdata2 0x802AB660-0x802AB667.
// Built -O4,p with GC/1.2.5n, no fused multiply-add, no static constructors.

extern "C" float sqrtf(float x);

// TODO(header): PhVector (pure3d physics vector; copies component-wise)
#ifndef GAME_PHVECTOR_TODO
#define GAME_PHVECTOR_TODO
class PhVector {
public:
    PhVector() {}
    PhVector(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    PhVector(const PhVector& v) : x(v.x), y(v.y), z(v.z) {}
    PhVector& operator=(const PhVector& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    float x, y, z;
};
#endif
// end TODO(header)
inline float PhVectorDot(const PhVector& a, const PhVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

#include "game/PhCollData.h"
#include "game/PhSymMat.h"
#include "game/PhCollEl.h"

// @rename 0x8013BE24 __ct__8PhSymMatFv
// @rename 0x8013BE34 __dt__8PhSymMatFv
// @rename 0x8013FC70 __ct__13VoidPListLockFP15PhCollisionList
// @rename 0x8013FC84 __dt__13VoidPListLockFv

// TODO(header): the PhBasicObj family (only the collision virtuals defined in this TU)
struct PhBasicObjParams {
    unsigned char m_pad0[0xC];
    float m_restitution;     // 0xC
    float m_unk10;           // 0x10
    float m_friction;        // 0x14
    float m_mass;            // 0x18
};
struct PhBasicObjBlock {
    int m_words[6];
};
class PhBasicObj {
public:
    virtual ~PhBasicObj();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual float vf34();
    virtual void vf38();
    virtual void fn_8012C004(PhVector* point, PhSymMat* mat, PhBasicObj* other);       // 0x3C
    virtual bool fn_8012C028(PhVector* point, PhVector* impulse, PhSymMat* mat,
                             PhBasicObj* other);                                       // 0x40
    virtual void fn_8012C8EC(PhVector* point, PhVector* out);                          // 0x44
    virtual void fn_8012C0C4(PhVector* point, PhVector* normal, PhBasicObj* other);    // 0x48
    virtual void fn_8012C104(unsigned char flag);                                      // 0x4C
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void* GetGroup();                                                          // 0x5C

    float GetVf34() { return vf34(); }
    short GetType() { return m_type; }
    float GetMass() { return m_params->m_mass; }
    float GetFriction() { return m_params->m_friction; }

    PhBasicObj& operator=(const PhBasicObj& o);

    int m_refCount;               // 0x4
    unsigned long long m_uid;     // 0x8
    int m_unk10;                  // 0x10
    PhBasicObjBlock m_unk14;      // 0x14
    PhVector m_unk2C;             // 0x2C
    short m_type;                 // 0x38
    short m_unk3A;                // 0x3A
    int m_unk3C;                  // 0x3C
    unsigned char m_unk40;        // 0x40
    int m_unk44;                  // 0x44
    PhBasicObjParams* m_params;   // 0x48
    unsigned char m_marked;       // 0x4C
    unsigned char m_unk4D;        // 0x4D
    int m_unk50;                  // 0x50
    unsigned char m_unk54;        // 0x54
};
// end TODO(header)



extern "C" void* memset(void* dst, int c, unsigned long n);

// TODO(header): pure3d tRefCounted / tEntity (ctor 0x80146E40, dtor 0x80146E88)
class tRefCounted {
public:
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
extern "C" void fn_8015A4C0(tRefCounted* object); // tRefCounted::Release
class tEntity : public tRefCounted {
public:
    tEntity();
    virtual ~tEntity();
    unsigned long long m_uid; // 0x8
};
// end TODO(header)

// TODO(header): pure3d tCompositeDrawable and its elements
struct tPoseLite {
    unsigned char m_pad0[0x8];
    int m_numJoints; // 0x8
};
class DisplayListDrawable {
public:
#ifdef PORT
    // the real order (pure3d/tDrawList.h, tCompositeDrawable.h): GetDrawable, GetMatrix, then the
    // element's destructor (one CodeWarrior slot at 0x10, two GCC slots)
    virtual void vf08();
    virtual void vf0C();
    virtual ~DisplayListDrawable();
#else
    virtual ~DisplayListDrawable();
    virtual void vf0C();
    virtual void vf10();
#endif
    virtual void vf14();
    virtual void vf18();
};
class tCompositeDrawable : public tEntity {
public:
    class DrawableElement : public DisplayListDrawable {
    public:
        virtual unsigned long long GetUID() { return m_entity->m_uid; } // 0x1C
        virtual void vf20();
        virtual void vf24();
        bool m_visible;      // 0x4
        unsigned char m_pad5[0x7];
        tEntity* m_entity;   // 0xC
        int m_joint;         // 0x10
    };
    class DrawablePropElement : public DrawableElement {
    public:
        virtual void vf20();
    };
    class DrawablePoseElement : public DrawableElement {
    public:
        virtual unsigned long long GetUID() { return m_entity->m_uid; }
    };

    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
#ifndef PORT
    // 0x20-0x28: CodeWarrior's embedded tPosable vtable group (header, offset, GetPose thunk),
    // which GCC puts after the primary vtable. Without this, GetPose called the typeinfo slot.
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
#endif
    virtual void vf2C();
    virtual void vf30();
    virtual tPoseLite* GetPose(); // 0x34

    unsigned char m_pad10[0x3C];
    int m_numElements;              // 0x4C
    DrawableElement** m_elements;   // 0x50
};
// end TODO(header)

// TODO(header): pure3d inventory lookups (see game/LaneManager.cpp)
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
class tInventory : public tRefCounted {
public:
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC

    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* found = (T*)Find(&caster, uid);
        return found;
    }
};
struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
// end TODO(header)


// TODO(header): the physics skeleton (PhSTreeObj, vtable 0x8024CF50 for its nodes)
class PhCollObj; // size 0x40 (ctor fn_8012AC50)
struct PhCollObjLite {
    unsigned char m_pad0[0x24];
    int m_node;                  // 0x24
    unsigned char m_pad28[0x4];
    PhCollisionList* m_contacts; // 0x2C
};
extern "C" void fn_8012AC50(void* obj);                    // PhCollObj::PhCollObj
extern "C" void fn_801295DC(void* obj, int node);          // PhCollObj: set node
extern "C" void fn_8012913C(void* group, void* obj);       // PhCollObj: add child
extern "C" void* fn_801286D0(void* obj);                   // PhCollObj: clone
class PhSubSTreeObj { // size 0x138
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
    virtual void* GetUnk64() { return m_unk64; } // 0x5C
    virtual int GetUnk58() { return m_unk58; }   // 0x60

    unsigned char m_pad4[0x38];
    PhCollObjLite* m_coll;   // 0x3C
    unsigned char m_pad40[0x18];
    int m_unk58;             // 0x58
    int m_parent;            // 0x5C
    unsigned char m_pad60[0x4];
    void* m_unk64;           // 0x64
    unsigned char m_pad68[0x4];
    bool m_massValid;        // 0x6C
    unsigned char m_pad6D[0x3];
    PhSymMat m_inertia;      // 0x70
    PhVector m_center;       // 0x8C
    unsigned char m_pad98[0xC];
    float m_mass;            // 0xA4
    float m_centerDist;      // 0xA8
    unsigned char m_padAC[0x8C];
};
extern "C" void fn_80139244(PhSubSTreeObj* node, void* obj, bool attach);
extern "C" void fn_80139024(PhSubSTreeObj* node, void* obj); // detach
extern "C" void* fn_8013945C(PhSubSTreeObj* node);
extern "C" void fn_801368AC(PhSubSTreeObj* node);
struct PhSTreeParams {
    unsigned char m_pad0[0xC];
    float m_unkC; // 0xC
};
class PhSTreeObj : public tEntity { // size 0x1E0
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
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
    virtual void SetRoot(PhCollObjLite* obj); // 0x6C

    unsigned char m_pad10[0x90];
    float m_invMass;          // 0xA0
    float m_mass;             // 0xA4
    float m_unkA8;            // 0xA8
    float m_unkAC;            // 0xAC
    unsigned char m_padB0[0xC];
    PhSTreeParams* m_params;  // 0xBC
    unsigned char m_padC0[0xD0];
    PhSubSTreeObj* m_nodes;   // 0x190
    int m_numNodes;           // 0x194
};
#ifdef PORT
// PhSTreeObj::PhSTreeObj(float, float, PhSubSTreeObj*, int): the real parameter order (the
// GameCube passes the floats in f1/f2 wherever they are declared).
extern "C" void fn_80139708(void* obj, float mass, float scale, PhSubSTreeObj* nodes, int count);
#else
extern "C" void fn_80139708(void* obj, PhSubSTreeObj* nodes, int count, float mass, float scale);
#endif
extern "C" void* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}
// end TODO(header)

// vtable 0x8024BE68
class PhComposite : public tEntity {
public:
    struct PhCompositeElement {
        tCompositeDrawable::DrawableElement* m_element; // 0x0
        void* m_obj;                                    // 0x4
        int m_joint;                                    // 0x8
        bool m_attached;                                // 0xC
    };

    PhComposite(PhSubSTreeObj* nodes);
    virtual ~PhComposite();
    void fn_8012CBC8(tCompositeDrawable* drawable, tInventory* inventory);
    void fn_8012CDB0(tInventory* inventory);
    void fn_8012CEE4();
    bool fn_8012D1E4(tInventory* inventory, tCompositeDrawable::DrawableElement* element);
    void fn_8012D410();
    void fn_8012D480(tCompositeDrawable::DrawableElement* element);
    bool fn_8012D5C0(int ancestor, int node);
    void fn_8012D600(PhSubSTreeObj* node);
    void fn_8012D748();

    tCompositeDrawable* m_drawable;        // 0x10
    PhSubSTreeObj* m_nodes;                // 0x14
    PhSTreeObj* m_tree;                    // 0x18
    TList<PhCompositeElement*> m_elements; // 0x1C
    float m_mass;                          // 0x30
    int* m_jointRefs;                      // 0x34
    bool m_visible;                        // 0x38
};

// 0x8012C930
PhComposite::PhComposite(PhSubSTreeObj* nodes)
    : m_drawable(0), m_nodes(nodes), m_tree(0), m_elements(2), m_mass(0.0f), m_jointRefs(0),
      m_visible(false) {}

// @rename 0x8012C9CC __dt__43TList<PQ211PhComposite18PhCompositeElement>Fv

// 0x8012CA30
PhComposite::~PhComposite() {
    fn_8015A4C0(m_drawable);
    fn_8015A4C0(m_tree);
    delete[] m_jointRefs;
    for (int i = 0; i < m_elements.m_count; i++) {
        PhCompositeElement*& el = m_elements.Get(i);
        delete el;
    }
}

// 0x8012CB0C
PhBasicObj& PhBasicObj::operator=(const PhBasicObj& o) {
    m_refCount = o.m_refCount;
    m_uid = o.m_uid;
    m_unk10 = o.m_unk10;
    m_unk14 = o.m_unk14;
    m_unk2C = o.m_unk2C;
    m_type = o.m_type;
    m_unk3A = o.m_unk3A;
    m_unk3C = o.m_unk3C;
    m_unk40 = o.m_unk40;
    m_unk44 = o.m_unk44;
    m_params = o.m_params;
    m_marked = o.m_marked;
    m_unk4D = o.m_unk4D;
    m_unk50 = o.m_unk50;
    m_unk54 = o.m_unk54;
    return *this;
}

// 0x8012CBC8
// NONMATCHING: register choice around the inventory lookup (98.2%)
void PhComposite::fn_8012CBC8(tCompositeDrawable* drawable, tInventory* inventory) {
    m_drawable = drawable;
    if (!m_drawable) {
        if (inventory) {
            m_drawable = inventory->FindUID<tCompositeDrawable>(m_uid);
        } else {
            m_drawable = (*fn_801402F0())->m_inventory->FindUID<tCompositeDrawable>(m_uid);
        }
    }
    m_drawable->AddRef();
    fn_8012CDB0(inventory);
    if (m_elements.m_count != 0) {
        fn_8012D410();
        m_mass = 0.0f;
        for (int i = 0; i < m_drawable->GetPose()->m_numJoints; i++) {
            fn_8012D600(&m_nodes[i]);
            m_mass += m_nodes[i].m_mass;
        }
        fn_8012CEE4();
        PhSTreeObj* tree = (PhSTreeObj*)operator new(0x1E0);
        if (tree) {
#ifdef PORT
            fn_80139708(tree, m_mass, 1.0f, m_nodes, m_drawable->GetPose()->m_numJoints);
#else
            fn_80139708(tree, m_nodes, m_drawable->GetPose()->m_numJoints, m_mass, 1.0f);
#endif
        }
        m_tree = tree;
        m_tree->m_uid = m_uid;
        m_tree->AddRef();
    }
}

// TODO(header): tCompositeDrawable element / pose joint-count accessors (named-result inlines, cost frame slots)
static inline tCompositeDrawable::DrawableElement* GetE(tCompositeDrawable* d, int i) { tCompositeDrawable::DrawableElement* e = d->m_elements[i]; return e; }
static inline tPoseLite* GP(tCompositeDrawable* d) { tPoseLite* p = d->GetPose(); return p; }
static inline int NJ(tCompositeDrawable* d) { int n = GP(d)->m_numJoints; return n; }
// end TODO(header)

// 0x8012CDB0
void PhComposite::fn_8012CDB0(tInventory* inventory) {
    m_jointRefs = new int[m_drawable->GetPose()->m_numJoints];
    memset(m_jointRefs, 0, m_drawable->GetPose()->m_numJoints * sizeof(int));
    int i;
    for (i = 0; i < m_drawable->m_numElements; i++) {
        fn_8012D1E4(inventory, GetE(m_drawable, i));
    }
    for (i = 0; i < NJ(m_drawable); i++) {
        if (m_jointRefs[i] > 1) {
            void* group = operator new(0x40);
            if (group) {
                fn_8012AC50(group);
            }
            fn_801295DC(group, i);
            fn_80139244(&m_nodes[i], group, 1);
        }
    }
}

// 0x8012CEE4
// NONMATCHING: register allocation of the contact-list rewrite (94.2%)
void PhComposite::fn_8012CEE4() {
    int roots[100];
    int numRoots = 0;
    int i;
    for (i = 0; i < m_drawable->GetPose()->m_numJoints; i++) {
        if (m_nodes[i].m_coll) {
            PhSubSTreeObj* parent = &m_nodes[m_nodes[i].m_parent];
            while (parent && !parent->m_coll) {
                if (parent->GetUnk58() == 0) {
                    parent = 0;
                } else {
                    parent = &m_nodes[parent->m_parent];
                }
            }
            if (parent) {
                fn_80139244(parent, m_nodes[i].m_coll, 0);
            } else {
                roots[numRoots++] = i;
            }
        }
    }
    for (i = 0; i < m_drawable->GetPose()->m_numJoints; i++) {
        PhCollObjLite* coll = m_nodes[i].m_coll;
        if (coll) {
            PhCollisionList* contacts = coll->m_contacts;
            if (contacts) {
                bool changed = false;
                {
                    VoidPListLock lock(contacts);
                    for (int k = 0; k < contacts->m_count; k++) {
                        PhCollObjLite* item = (PhCollObjLite*)contacts->m_data[k];
                        int node = item->m_node;
                        PhCollObjLite* other = m_nodes[node].m_coll;
                        if (node != i && item != other) {
                            contacts->Set(k, 0);
                            if (!contacts->Contains(other)) {
                                contacts->Set(k, other);
                            }
                            changed = true;
                        }
                    }
                }
                if (changed) {
                    contacts->Compact();
                }
            }
        }
    }
    if (numRoots > 1) {
        int root = m_nodes[roots[0]].m_parent;
        bool found;
        do {
            found = true;
            for (int k = 0; k < numRoots; k++) {
                if (!fn_8012D5C0(root, roots[k])) {
                    root = m_nodes[root].m_parent;
                    found = false;
                    break;
                }
            }
        } while (!found);
        void* group = operator new(0x40);
        if (group) {
            fn_8012AC50(group);
        }
        fn_801295DC(group, root);
        for (int k = 0; k < numRoots; k++) {
            fn_8012913C(group, m_nodes[roots[k]].m_coll);
        }
        fn_80139244(&m_nodes[root], group, 1);
    }
}

// @rename 0x8012D1DC GetUnk58__13PhSubSTreeObjFv

// 0x8012D1E4
// NONMATCHING: register allocation of the prop/pose branches (94.1%)
bool PhComposite::fn_8012D1E4(tInventory* inventory, tCompositeDrawable::DrawableElement* element) {
    bool found = false;
    tCompositeDrawable::DrawablePropElement* prop =
        dynamic_cast<tCompositeDrawable::DrawablePropElement*>(element);
    if (prop) {
        PhSubSTreeObj* phys = PhFind<PhSubSTreeObj>(7, inventory, prop->GetUID());
        if (phys && phys->m_coll) {
            found = true;
            void* obj = fn_801286D0(phys->m_coll);
            fn_801295DC(obj, prop->m_joint);
            PhCompositeElement* el = new PhCompositeElement;
            if (el) {
                el->m_element = prop;
                el->m_obj = obj;
                el->m_joint = prop->m_joint;
                el->m_attached = false;
            }
            m_elements.Add(el);
            m_jointRefs[prop->m_joint]++;
        }
    } else {
        tCompositeDrawable::DrawablePoseElement* pose =
            dynamic_cast<tCompositeDrawable::DrawablePoseElement*>(element);
        if (pose) {
            PhSTreeObj* tree = PhFind<PhSTreeObj>(7, inventory, pose->GetUID());
            if (tree) {
                for (int i = 1; i < tree->m_numNodes; i++) {
                    void* obj = fn_8013945C(&tree->m_nodes[i]);
                    if (obj) {
                        fn_801295DC(obj, i);
                        found = true;
                        PhCompositeElement* el = new PhCompositeElement;
                        if (el) {
                            el->m_element = pose;
                            el->m_obj = obj;
                            el->m_joint = i;
                            el->m_attached = false;
                        }
                        m_elements.Add(el);
                        m_jointRefs[i]++;
                    }
                }
            }
        }
    }
    return found;
}

// @rename 0x8012D3B0 PhFind<10PhSTreeObj>__FiP10tInventoryUx
// @rename 0x8012D3D0 GetUID__Q218tCompositeDrawable19DrawablePoseElementFv
// @rename 0x8012D3E0 PhFind<13PhSubSTreeObj>__FiP10tInventoryUx
// @rename 0x8012D400 GetUID__Q218tCompositeDrawable15DrawableElementFv

// 0x8012D410
void PhComposite::fn_8012D410() {
    m_visible = false;
    for (int i = 0; i < m_drawable->m_numElements; i++) {
        tCompositeDrawable::DrawableElement* e = GetE(m_drawable, i);
        fn_8012D480(e);
    }
}

// Named-result inline (costs a frame slot, as in the target)
static inline float NodeMass(PhSubSTreeObj* n) { float m = n->m_mass; return m; }

// 0x8012D480
void PhComposite::fn_8012D480(tCompositeDrawable::DrawableElement* element) {
    if (element->m_visible) {
        m_visible = true;
    }
    bool changed = false;
    for (int i = 0; i < m_elements.m_count; i++) {
        PhCompositeElement* el = (PhCompositeElement*)m_elements.m_data[i];
        if (el->m_element == element && el->m_attached != element->m_visible) {
            el->m_attached = element->m_visible;
            if (element->m_visible) {
                fn_80139244(&m_nodes[el->m_joint], el->m_obj, 1);
            } else {
                fn_80139024(&m_nodes[el->m_joint], el->m_obj);
            }
            float oldMass = NodeMass(&m_nodes[el->m_joint]);
            fn_8012D600(&m_nodes[el->m_joint]);
            if (oldMass != m_nodes[el->m_joint].m_mass) {
                changed = true;
                m_mass += m_nodes[el->m_joint].m_mass - oldMass;
            }
        }
    }
    if (changed && m_tree) {
        fn_8012D748();
    }
}

// 0x8012D5C0
bool PhComposite::fn_8012D5C0(int ancestor, int node) {
    PhSubSTreeObj* n = &m_nodes[node];
    int parent = n->m_parent;
    while (parent >= 0 && parent > ancestor) {
        parent = m_nodes[parent].m_parent;
    }
    return parent == ancestor;
}

// Named-result inlines (cost frame slots, as in the target)
static inline float Dot2(const PhVector& a, const PhVector& b) { float d = a.x * b.x + a.y * b.y + a.z * b.z; return d; }
static inline float Mag(const PhVector& v) { float d = Dot2(v, v); float m = sqrtf(d); return m; }
// 0x8012D600
// NONMATCHING: frame size matches, but the inertia/center/mass locals sit 4 bytes low (one unused
// 4-byte slot above them instead of one more inline temp below)
void PhComposite::fn_8012D600(PhSubSTreeObj* node) {
    if (node->m_coll) {
        PhSymMat inertia;
        PhVector center;
        float mass;
        float density = 1.0f;
        ((PhCollEl*)node->m_coll)->fn_8012B24C(&inertia, (rmt::Vector*)&center, &mass, density);
        node->m_mass = mass;
        node->m_center = center;
        node->m_centerDist = Mag(node->m_center);
        node->m_inertia = inertia;
        if (node->GetUnk64()) {
            fn_801368AC(node);
        }
        node->m_massValid = true;
        if (node->m_parent > 0) {
            m_nodes[node->m_parent].m_massValid = true;
        }
    } else {
        node->m_mass = 0.0f;
        node->m_massValid = false;
    }
}

// @rename 0x8012D740 GetUnk64__13PhSubSTreeObjFv

// 0x8012D748
// NONMATCHING: target copies this to r7 and reuses r3 for m_tree (78.3%)
void PhComposite::fn_8012D748() {
    m_tree->m_unkA8 = m_mass;
    m_tree->m_unkAC = m_tree->m_unkA8;
    m_tree->m_mass = m_tree->m_unkAC * m_tree->m_params->m_unkC;
    m_tree->m_invMass = 1.0f / m_tree->m_mass;
    int i;
    for (i = 0; i < m_tree->m_numNodes; i++) {
        if (m_nodes[i].m_coll) {
            break;
        }
    }
    m_tree->SetRoot(m_nodes[i].m_coll);
}
