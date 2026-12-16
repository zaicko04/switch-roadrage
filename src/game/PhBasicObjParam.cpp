// UNIT-NOTE: the PhizObjectManager TU: .text 0x80088B54-0x8008AB38 (PhBasicObjParam's dtor
// 0x8008AA80 and __sinit 0x8008AAEC, then the MI thunks 0x8008AB28-0x8008AB38),
// .data 0x80212138-0x802121E0 (RTTI names, the PhBasicObjParam and PhizObjectManager vtables), .sdata2 0x802AA728-0x802AA74C, .bss 0x8027BF88-0x8027C118 (header
// statics, then the 100 pose controllers lbl_8027BFAC), .sbss lbl_802A91D0.
#include "game/PhizObjectManager.h"
#include "game/cGridManager.h"
#include "game/iPhBasicObjParam.h"

extern "C" cGridManager lbl_8026A92C;
extern "C" float lbl_802A2D74; // 2.0, PhizSim's .sdata

// TODO(header): MSL
extern "C" void* memset(void* dst, int value, unsigned long size);
// end TODO(header)

// TODO(header): physics (only what the object manager uses)
struct PhVolume {
    virtual void vf08();
    rmt::Vector m_position; // 0x4
    unsigned char m_pad10[0xC];
    float m_radius;         // 0x1C
    unsigned char m_pad20[0x20];
    rmt::Vector m_normal;   // 0x40
};
class PhPlaneVolume : public PhVolume {
public:
    PhPlaneVolume(const rmt::Vector* position, const rmt::Vector* normal); // 0x8012A934
    unsigned char m_pad4C[0xC];
};
extern "C" void fn_801285C4(PhVolume* volume, int mode);
// PhBasicObj (game/PhBasicObj.h; its tEntity stand-in clashes here), only the slots used
class PhBasicObj : public tEntity {
public:
    PhBasicObj(); // 0x80132E98
    virtual PhBasicObj* Clone(); // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void SetMode(int mode); // 0x2C
    virtual short GetType();        // 0x30
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void SetParam(iPhBasicObjParam* param); // 0x58
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void SetVolume(PhVolume* volume); // 0x6C (SetCollEl)

    void fn_801332B8(); // update the bounds

    void* m_owner;          // 0x10
    unsigned char m_pad14[0x28];
    PhVolume* m_volume;     // 0x3C
    unsigned char m_pad40[0x18];
};
class PhObj : public PhBasicObj {};
// The rigid body of the moveable objects (only the velocities this file touches).
class PhRgdBody : public PhObj {
public:
    void SetVelocity(float x, float y, float z) {
        rmt::Vector v(x, y, z);
        SetVelocity(v);
    }
    void SetVelocity(const rmt::Vector& v) {
        m_velocity.x = v.x;
        m_velocity.y = v.y;
        m_velocity.z = v.z;
    }

    unsigned char m_pad58[0x58];
    rmt::Vector m_velocity; // 0xB0
    unsigned char m_padBC[0x44];
    void SetAngularVelocity(float x, float y, float z);

    rmt::Vector m_angular;  // 0x100
};
// PhWorld (game/PhWorld.h; includes the real PhBasicObj)
class PhWorld {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Add(PhObj* obj, int unk); // 0xC

    void Remove(PhBasicObj* obj);
    void EnablePair(PhBasicObj* a, PhBasicObj* b);
    void DisablePair(PhBasicObj* a, PhBasicObj* b);
};
// end TODO(header)

// TODO(header): tMoveableObject (see game/tMoveableObject.h; its tWorldObject stand-in conflicts
// with game/tWorldObject.h)
class tMoveableObject : public tWorldObject {
public:
    virtual ~tMoveableObject();
    virtual bool vf5C(); // 0x5C
    void fn_8008289C();
    void SetController(tPoseController* controller);
    tPoseController* fn_80082CD0();
    PhObj* fn_80082CEC();
};
// end TODO(header)

// TODO(header): the car and the grid's dynamic objects
extern "C" float fn_800B2B70(PhizCar* car);                     // speed
extern "C" void fn_800B29B4(PhizCar* car, rmt::Vector* out);    // GetPosition
struct DynamicDataObj { // game/DynamicDataObj.h (m_object typed tRefCounted* there)
    int GetState();

    unsigned char m_pad0[0x18];
    tWorldObject* m_object; // 0x18
};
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

extern "C" {
tPoseController* lbl_8027BFAC[100];
}

inline void DampVelocity(PhRgdBody* physics) {
    rmt::Vector& v = physics->m_velocity;
    physics->SetVelocity(0.8f * v.x, v.y, 0.8f * v.z);
    rmt::Vector a = physics->m_angular;
    a.x *= 0.9f;
    a.y *= 0.9f;
    a.z *= 0.9f;
    physics->SetAngularVelocity(a.x, a.y, a.z);
}

inline void AssignController(tMoveableObject* object) {
    if (object->fn_80082CD0() == 0) {
        int i;
        for (i = 0; i < 100; i++) {
            if (!lbl_8027BFAC[i]->m_inUse) {
                object->SetController(lbl_8027BFAC[i]);
                lbl_8027BFAC[i]->m_inUse = true;
                break;
            }
        }
    }
}

// Inline element access with a local: costs the frame slot the target has (see DECOMP.md)
static inline tWorldObject* StatAt(PhizObjectManager* m, int i) {
    tWorldObject* o = m->m_statics[i];
    return o;
}
static inline tMoveableObject* MovAt(PhizObjectManager* m, int i) {
    tMoveableObject* o = m->m_moveables[i];
    return o;
}

// 0x80088B54
PhizObjectManager::PhizObjectManager(PhWorld* world, int player, PhizCar* car) {
    m_world = world;
    m_car = car;
    m_player = player;
    m_numStatics = 0;
    m_statics = new tWorldObject*[30];
    for (int i = 0; i < 30; i++) {
        m_statics[i] = 0;
    }
    m_numMoveables = 0;
    m_moveables = new tMoveableObject*[25];
    for (int i = 0; i < 25; i++) {
        m_moveables[i] = 0;
    }
    m_staticRadius = 10.0f;
    m_moveableRadius = 10.0f;
    m_numNearStatics = 0;
    m_numNearMoveables = 0;
    memset(m_nearStatics, 0, sizeof(m_nearStatics));
    memset(m_nearMoveables, 0, sizeof(m_nearMoveables));
}

// 0x80088DE4
PhizObjectManager::~PhizObjectManager() {
    delete[] m_statics;
    delete[] m_moveables;
}

// 0x80088E4C
void PhizObjectManager::Reset() {
    int i;
    for (i = 0; i < 30; i++) {
        if (m_statics[i]) {
            m_statics[i]->SetPlayerFlag(m_player, false);
            m_statics[i]->SetPlayerHit(m_player, false);
        }
    }
    ReleaseStatics();
    for (i = 0; i < 25; i++) {
        if (m_moveables[i]) {
            m_moveables[i]->m_physics->SetMode(2);
            m_moveables[i]->SetPlayerFlag(m_player, false);
            MovAt(this, i)->SetPlayerHit(m_player, false);
            ((PhRgdBody*)MovAt(this, i)->m_physics)->SetVelocity(rmt::Vector(0.0f, 0.0f, 0.0f));
        }
    }
    ReleaseMoveables(0);
}

// 0x80088F6C
void PhizObjectManager::ClearStatics() {
    for (int i = 0; i < 30; i++) {
        if (m_statics[i]) {
            m_statics[i]->SetPlayerFlag(m_player, false);
        }
    }
    m_numNearStatics = 0;
}

// 0x80088FE0
void PhizObjectManager::ClearMoveables() {
    for (int i = 0; i < 25; i++) {
        if (m_moveables[i]) {
            m_moveables[i]->SetPlayerFlag(m_player, false);
        }
    }
    m_numNearMoveables = 0;
}

// The original reads the static branch's state through an inline with a local (one frame slot)
static inline int DynState(DynamicDataObj* d) {
    int s = d->GetState();
    return s;
}

// 0x80089054
void PhizObjectManager::Collect(void* context, CellObject* cell) {
    PhizObjectManager* self = (PhizObjectManager*)context;
    if (cell->m_flags & 0x20000001) {
        tWorldObject* object;
        if (cell->m_flags & 0x20000000) {
            DynamicDataObj* dynamic = (DynamicDataObj*)cell->m_object;
            if (DynState(dynamic) == 0) {
                object = dynamic->m_object;
            } else {
                return;
            }
        } else {
            object = (tWorldObject*)cell->m_object;
        }
        int count = self->m_numNearStatics;
        if (count < 100) {
            bool add = true;
            for (int i = 0; i < count; i++) {
                if (self->m_nearStatics[i] == object) {
                    add = false;
                    break;
                }
            }
            if (add) {
                self->m_nearStatics[count] = object;
                self->m_numNearStatics++;
            }
        }
    } else {
        tMoveableObject* object;
        if (cell->m_flags & 0x40000000) {
            DynamicDataObj* dynamic = (DynamicDataObj*)cell->m_object;
            if (dynamic->GetState() == 0) {
                object = (tMoveableObject*)dynamic->m_object;
            } else {
                return;
            }
        } else {
            object = (tMoveableObject*)cell->m_object;
        }
        int count = self->m_numNearMoveables;
        if (count < 100) {
            bool add = true;
            for (int i = 0; i < count; i++) {
                if (self->m_nearMoveables[i].m_object == object) {
                    add = false;
                    break;
                }
            }
            if (add) {
                self->m_nearMoveables[count].m_object = object;
                self->m_nearMoveables[self->m_numNearMoveables].m_level = 0;
                self->m_numNearMoveables++;
            }
        }
    }
}

inline void PhizObjectManager::UpdateBounds() {
    for (int i = 0; i < m_numNearStatics; i++) {
        tWorldObject* object = m_nearStatics[i];
        object->m_physics->fn_801332B8();
    }
    for (int i = 0; i < m_numNearMoveables; i++) {
        tMoveableObject* object = m_nearMoveables[i].m_object;
        object->m_physics->fn_801332B8();
    }
}

inline void PhizObjectManager::ActivateNear(float radius) {
    for (int i = 0; i < m_numNearStatics; i++) {
        if (m_nearStatics[i]) {
            tWorldObject* object = m_nearStatics[i];
            if (InRange(object, radius, &m_carPosition) && AddStatic(object)) {
                AddCarCollisions(object->m_physics);
            }
        }
    }
    for (int i = 0; i < m_numNearMoveables; i++) {
        if (m_nearMoveables[i].m_object) {
            tMoveableObject* object = m_nearMoveables[i].m_object;
            bool inRange;
            if (object->vf5C()) {
                inRange = InRange(object, radius, &m_carPosition);
            } else {
                inRange = InRange(object, radius, &m_carPosition);
            }
            if ((object->m_physics->GetType() & 0xC) || inRange) {
                if (AddMoveable(object, true)) {
                    m_nearMoveables[i].m_level = 1;
                    SetCarCollision(object->m_physics, true);
                }
            }
        }
    }
}

inline void PhizObjectManager::LinkStatic(tWorldObject* object, tWorldObject* other) {
    if (other->TestPlayerFlag(m_player)) {
        m_world->EnablePair(object->m_physics, other->m_physics);
    } else if (AddStatic(other)) {
        m_world->EnablePair(object->m_physics, other->m_physics);
    }
}

inline void PhizObjectManager::Propagate() {
    bool changed = true;
    int level = 1;
    while (changed) {
        int current = level++;
        changed = false;
        for (int i = 0; i < m_numNearMoveables; i++) {
            if (m_nearMoveables[i].m_object->TestPlayerFlag(m_player) &&
                m_nearMoveables[i].m_level == current) {
                tMoveableObject* object = m_nearMoveables[i].m_object;
                PhVolume* volume = object->m_physics->m_volume;
                rmt::Vector center = volume->m_position;
                float reach = 1.5f * volume->m_radius;
                for (int j = 0; j < m_numNearStatics; j++) {
                    tWorldObject* other = m_nearStatics[j];
                    if (other && InRange(other, reach, &center)) {
                        LinkStatic(object, other);
                    }
                }
                for (int j = 0; j < m_numNearMoveables; j++) {
                    if (j != i) {
                        tMoveableObject* other = m_nearMoveables[j].m_object;
                        if (other && InRange(other, reach, &center)) {
                            if (other->TestPlayerFlag(m_player)) {
                                m_world->EnablePair(object->m_physics, other->m_physics);
                            } else if (AddMoveable(other, false)) {
                                m_nearMoveables[j].m_level = level;
                                changed = true;
                                m_world->EnablePair(object->m_physics, other->m_physics);
                            }
                        }
                    }
                }
            }
        }
    }
}

inline void PhizObjectManager::WakeMoveables() {
    for (int i = 0; i < 25; i++) {
        tMoveableObject* object = m_moveables[i];
        if (object) {
            PhObj* physics = object->m_physics;
            if (!object->TestPlayerFlag(m_player) && (physics->GetType() & 0xC) &&
                InRange(object, 2.0f * m_staticRadius, &m_carPosition)) {
                PhVolume* volume = object->m_physics->m_volume;
                rmt::Vector center = volume->m_position;
                float reach = 1.5f * volume->m_radius;
                for (int j = 0; j < m_numNearStatics; j++) {
                    tWorldObject* other = m_nearStatics[j];
                    if (other && InRange(other, reach, &center)) {
                        if (!object->TestPlayerFlag(m_player)) {
                            AddMoveable(object, false);
                        }
                        if (object->TestPlayerFlag(m_player)) {
                            DampVelocity((PhRgdBody*)object->m_physics);
                            LinkStatic(object, other);
                        }
                    }
                }
            }
        }
    }
}

// NONMATCHING: regalloc and frame (0xd0 vs 0x80); the target keeps each near object in a callee-saved register (lwz r0; cmplwi r0; mr r25,r0), not reproduced
// 0x800891C0
void PhizObjectManager::Update() {
    float radius = 2.0f * fn_800B2B70(m_car);
    UpdateBounds();
    ActivateNear(radius);
    Propagate();
    WakeMoveables();
}

// 0x80089758
void PhizObjectManager::QueryStatics(float x, float z, float radius) {
    m_staticRadius = radius;
    fn_800B29B4(m_car, &m_carPosition);
    lbl_8026A92C.ForEach(0x20000001, Collect, this, false, 0, x, z, radius);
}

// 0x800897E8
void PhizObjectManager::QueryMoveables(float x, float z, float radius) {
    m_moveableRadius = radius;
    fn_800B29B4(m_car, &m_carPosition);
    lbl_8026A92C.ForEach(0x40000006, Collect, this, false, 0, x, z, radius);
}

// NONMATCHING: regalloc: the controller search loop (AssignController) swaps its index and pointer registers
// 0x80089878
bool PhizObjectManager::AddMoveable(tMoveableObject* object, bool keep) {
    int i;
    int j;
    if (object->IsActive()) {
        if (!object->TestPlayerHit(m_player)) {
            for (i = 0; i < 25; i++) {
                if (m_moveables[i] == 0) {
                    m_moveables[i] = object;
                    object->SetPlayerHit(m_player, true);
                    object->SetPlayerFlag(m_player, true);
                    AssignController(object);
                    object->fn_80082CD0()->m_keep = keep;
                    m_numMoveables++;
                    return true;
                }
            }
            if (i == 25) {
                if (keep) {
                    for (int k = 0; k < 25; k++) {
                        if (m_moveables[k] && !m_moveables[k]->fn_80082CD0()->m_keep) {
                            RemoveMoveable(m_moveables[k]);
                            m_moveables[k] = object;
                            object->SetPlayerHit(m_player, true);
                            object->SetPlayerFlag(m_player, true);
                            AssignController(object);
                            object->fn_80082CD0()->m_keep = keep;
                            m_numMoveables++;
                            return true;
                        }
                    }
                }
                return false;
            }
            return false;
        }
        object->fn_80082CD0()->m_keep = keep;
        object->SetPlayerFlag(m_player, true);
        return true;
    }
    for (j = 0; j < 25; j++) {
        if (m_moveables[j] == 0) {
            m_moveables[j] = object;
            AssignController(object);
            object->fn_80082CD0()->m_keep = keep;
            m_world->Add(object->m_physics, 0);
            m_world->Add(object->fn_80082CEC(), 0);
            PhObj* physics = object->m_physics;
            m_world->EnablePair(physics, object->fn_80082CEC());
            object->fn_8008289C();
            object->SetActive(true);
            object->SetPlayerFlag(m_player, true);
            object->SetPlayerHit(m_player, true);
            m_numMoveables++;
            return true;
        }
    }
    if (j == 25) {
        if (keep) {
            for (int k = 0; k < 25; k++) {
                if (m_moveables[k] && !m_moveables[k]->fn_80082CD0()->m_keep) {
                    RemoveMoveable(m_moveables[k]);
                    m_moveables[k] = object;
                    object->SetPlayerHit(m_player, true);
                    object->SetPlayerFlag(m_player, true);
                    AssignController(object);
                    object->fn_80082CD0()->m_keep = keep;
                    m_world->Add(object->m_physics, 0);
                    m_world->Add(object->fn_80082CEC(), 0);
                    PhObj* physics = object->m_physics;
                    m_world->EnablePair(physics, object->fn_80082CEC());
                    object->fn_8008289C();
                    object->SetActive(true);
                    m_numMoveables++;
                    return true;
                }
            }
        }
        return false;
    }
    return false;
}

// 0x80089DA4
void PhizObjectManager::SetCarCollision(PhObj* physics, bool enable) {
    PhObj* car = m_car->m_physics;
    if (enable) {
        m_world->EnablePair(physics, car);
    } else {
        m_world->DisablePair(physics, car);
    }
}

// 0x80089DE4
void PhizObjectManager::AddCarCollisions(PhObj* physics) {
    m_world->EnablePair(physics, m_car->m_physics);
    PhizCarWheel* wheels[4];
    PhObj* objects[4];
    rmt::Vector unused[3]; // never touched; the target frame has these 0x24 bytes below objects
    for (int i = 0; i < 4; i++) {
        wheels[i] = m_car->m_wheels[i];
        objects[i] = wheels[i]->m_physics;
        m_world->EnablePair(physics, objects[i]);
    }
}

// 0x80089E74
bool PhizObjectManager::InRange(tWorldObject* object, float radius, const rmt::Vector* center) {
    PhVolume* volume = object->m_physics->m_volume;
    float dx = center->x - volume->m_position.x;
    float dz = center->z - volume->m_position.z;
    float size = volume->m_radius;
    if (dx * dx + dz * dz < size * size + (radius * radius + 2.0f * radius * size)) {
        return true;
    }
    return false;
}

// 0x80089ED8
bool PhizObjectManager::AddStatic(tWorldObject* object) {
    int i;
    int j;
    if (object->IsActive()) {
        if (!object->TestPlayerHit(m_player)) {
            for (i = 0; i < 30; i++) {
                if (m_statics[i] == 0) {
                    m_statics[i] = object;
                    object->SetPlayerHit(m_player, true);
                    object->SetPlayerFlag(m_player, true);
                    m_numStatics++;
                    return true;
                }
            }
            if (i == 30) {
                return false;
            }
            return false;
        }
        object->SetPlayerFlag(m_player, true);
        return true;
    }
    for (j = 0; j < 30; j++) {
        if (m_statics[j] == 0) {
            m_statics[j] = object;
            m_world->Add(object->m_physics, 0);
            object->SetActive(true);
            object->SetPlayerFlag(m_player, true);
            object->SetPlayerHit(m_player, true);
            m_numStatics++;
            return true;
        }
    }
    if (j == 30) {
        return false;
    }
    return false;
}

// 0x8008A06C
void PhizObjectManager::ReleaseStatics() {
    for (int i = 0; i < 30; i++) {
        if (m_statics[i] && !m_statics[i]->TestPlayerFlag(m_player)) {
            StatAt(this, i)->SetPlayerHit(m_player, false);
            int j;
            bool hit = false;
            for (j = 0; j < 4; j++) {
                hit |= m_statics[i]->TestPlayerHit(j);
            }
            if (!hit) {
                m_world->Remove(m_statics[i]->m_physics);
                m_statics[i]->SetActive(false);
            }
            m_statics[i] = 0;
            m_numStatics--;
        }
    }
}

// NONMATCHING: frame 0x78 vs 0x60 (the inline-slot helpers MovAt/StatAt only add 8) and f0/f2 swapped in DampVelocity's x/y velocity stores
// 0x8008A14C
void PhizObjectManager::ReleaseMoveables(int unused) {
    for (int i = 0; i < 25; i++) {
        if (m_moveables[i] && !m_moveables[i]->TestPlayerFlag(m_player)) {
            if (m_moveables[i]->m_physics->GetType() == 2) {
                m_moveables[i]->SetPlayerHit(m_player, false);
                int j;
                bool hit = false;
                for (j = 0; j < 4; j++) {
                    hit |= m_moveables[i]->TestPlayerHit(j);
                }
                if (!hit) {
                    m_world->Remove(m_moveables[i]->m_physics);
                    m_world->Remove(m_moveables[i]->fn_80082CEC());
                    m_moveables[i]->SetActive(false);
                    m_moveables[i]->vf44();
                    m_moveables[i]->fn_80082CD0()->m_inUse = false;
                    m_moveables[i]->SetController(0);
                }
                m_moveables[i] = 0;
                m_numMoveables--;
            } else {
                DampVelocity((PhRgdBody*)m_moveables[i]->m_physics);
            }
        }
    }
}

// 0x8008A30C
void PhizObjectManager::RemoveMoveable(tMoveableObject* object) {
    for (int i = 0; i < 25; i++) {
        if (m_moveables[i] == object) {
            MovAt(this, i)->SetPlayerHit(m_player, false);
            int j;
            bool hit = false;
            for (j = 0; j < 4; j++) {
                hit |= MovAt(this, i)->TestPlayerHit(j);
            }
            if (!hit) {
                m_moveables[i]->m_physics->SetMode(2);
                m_world->Remove(m_moveables[i]->m_physics);
                m_world->Remove(m_moveables[i]->fn_80082CEC());
                m_moveables[i]->SetActive(false);
                m_moveables[i]->vf44();
                m_moveables[i]->fn_80082CD0()->m_inUse = false;
                m_moveables[i]->SetController(0);
            }
            m_moveables[i] = 0;
            m_numMoveables--;
            return;
        }
    }
}

// 0x8008A470
void PhizObjectManager::SyncMoveables() {
    for (int i = 0; i < 25; i++) {
        if (MovAt(this, i)) {
            bool sync = true;
            for (int j = 0; j < m_player; j++) {
                if (MovAt(this, i)->TestPlayerHit(j)) {
                    sync = false;
                    break;
                }
            }
            if (sync) {
                MovAt(this, i)->fn_8008289C();
            }
        }
    }
}

// 0x8008A510
void PhizObjectManager::UpdateMoveables(float dt) {
    for (int i = 0; i < 25; i++) {
        if (m_moveables[i] && m_moveables[i]->m_physics->GetType() == 12) {
            bool update = true;
            for (int j = 0; j < m_player; j++) {
                if (m_moveables[i]->TestPlayerHit(j)) {
                    update = false;
                    break;
                }
            }
            if (update) {
                MovAt(this, i)->Update(dt);
            }
        }
    }
}

// 0x8008A5EC
PhizSpeedHistory::PhizSpeedHistory() {
    m_index = 0;
    Reset();
}

// 0x8008A624
void PhizSpeedHistory::Reset() {
    memset(this, 0, sizeof(m_speeds));
}

// 0x8008A64C
void PhizSpeedHistory::Add(float speed) {
    m_index++;
    if (m_index == 10) {
        m_index = 0;
    }
    m_speeds[m_index] = speed;
}

// NONMATCHING: code identical; CW emits a second trailing blr here, which is the 4-byte
// "fn_8008A700" (unreferenced) that symbols.txt splits off: GetAverage really is 0x88 bytes
// 0x8008A67C
float PhizSpeedHistory::GetAverage() {
    float sum = 0.0f;
    for (int i = 0; i < 10; i++) {
        sum += m_speeds[i];
    }
    sum /= 10.0f;
    return sum;
}

// 0x8008A700
void PhizSpeedHistory::fn_8008A700() {}

// 0x8008A704
PhizPose::PhizPose() {
    rmt::Vector position(0.0f, 0.0f, 0.0f);
    rmt::Vector normal(0.0f, 1.0f, 0.0f);
    m_param = new PhBasicObjParam;
    m_param->AddRef();
    m_param->SetMargin(lbl_802A2D74);
    m_param->SetFriction(0.8f);
    m_param->SetRestitution(1.5f);
    m_object = new PhBasicObj;
    m_object->AddRef();
    m_object->SetParam(m_param);
    m_volume = new PhPlaneVolume(&position, &normal);
    fn_801285C4(m_volume, 3);
    m_object->SetVolume(m_volume);
    m_object->fn_801332B8();
    m_object->m_owner = 0;
}

// 0x8008A864
PhizPose::~PhizPose() {
    m_param->Release();
    fn_8015A4C0(m_object);
}

// 0x8008A8C0
PhBasicObj* PhizPose::GetObject() {
    return m_object;
}

inline void CopyVector(rmt::Vector* d, const rmt::Vector& v) {
    d->x = v.x;
    d->y = v.y;
    d->z = v.z;
}

inline void SetVector(rmt::Vector* d, float x, float y, float z) {
    d->x = x;
    d->y = y;
    d->z = z;
}

// NONMATCHING: frame 0x20 larger in the target (two 12-byte temporaries not reproduced)
// 0x8008A8C8
void PhizPose::SnapToGround(tMoveableObject* object) {
    cGridManager* grid = &lbl_8026A92C;
    const rmt::Vector* position = object->GetPosition();
    float x = position->x;
    float y = position->y;
    float z = position->z;
    rmt::Vector normal;
    float height;
    if (grid->GetHeight(this, &height, &normal, 0, x, z) && normal.y > 0.0f) {
        if (height - y > 250.0f || rmt::Abs(height - y) > 250.0f) {
            object->m_physics->SetMode(2);
        } else if (height > y) {
            rmt::Vector snapped(x, y, z);
            snapped.y = height + 0.01f;
            object->SetPosition(&snapped);
        }
        float h = height;
        CopyVector(&m_volume->m_normal, normal);
        SetVector(&m_volume->m_position, x, h, z);
    } else if (height - y > 250.0f || rmt::Abs(height - y) > 250.0f) {
        object->m_physics->SetMode(2);
    }
}

// @rename 0x8008AA80 __dt__15PhBasicObjParamFv
// @rename 0x8008AAEC __sinit_PhBasicObjParam_cpp

// the MI thunks
// @rename 0x8008AB28 @8@UpdateUnits__16iPhBasicObjParamFv
// @rename 0x8008AB30 @8@__dt__15PhBasicObjParamFv
