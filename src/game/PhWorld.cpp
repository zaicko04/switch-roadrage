// UNIT-NOTE: the PhWorld TU: .text 0x8013C65C-0x8013DBD4, .data 0x8024D3C0-0x8024D508,
// .sdata 0x802A5418-0x802A5470, .sdata2 0x802AB7A8-0x802AB7E0, .sbss 0x802A98C8-0x802A98D8.
// Built -O4,p, no fused multiply-add, with GC/1.2.5n.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhCollData.h"
#include "game/PhCollDetect.h"
#include "game/PhWorld.h"

PhCollDetect* PhWorld::s_detect;
PhCollSolver* PhWorld::s_solver;
bool PhWorld::s_carry;
float PhWorld::s_dtScale = 0.4f;

// TODO(header): a typed PhPairElList accessor returning a reference (game/PhPairEl.h)
static inline PhPairEl*& PairAt(PhPairElList& list, int i) {
    return (PhPairEl*&)list.Get(i);
}
// end TODO(header)

// MSL math.h's inline sqrtf
inline float PhSqrt(float x) {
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

// Inline helpers with a local: each costs the 8-byte frame slot the target functions have.
static inline bool HasObj(PhBasicObjList& l, PhBasicObj* o) { bool r = l.Contains(o); return r; }
static inline bool HasTree(PhSTreeObjList& l, PhSTreeObj* o) { bool r = l.Contains(o); return r; }
static inline PhCollEl* ElOf(PhBasicObj* o) { PhCollEl* e = o->m_collEl; return e; }

static inline PhBasicObj* ObjAt(PhBasicObjList& l, int i) { PhBasicObj* o = l[i]; return o; }
static inline float MassOf(PhParticle* p) { float m = p->GetMass(); return m; }

// 0x8013C65C
void PhWorld::SetSolver(PhCollSolver* solver) {
    if (s_solver != 0) {
        s_solver->Release();
    }
    s_solver = solver;
    if (solver != 0) {
        solver->AddRef();
    }
}

// 0x8013C6B0
PhCollDetect* PhWorld::GetDetect() {
    return s_detect;
}

// 0x8013C6B8
void PhWorld::ClearStatics() {
    s_detect = 0;
    s_solver = 0;
}

// 0x8013C6C8
// NONMATCHING: stack frame 8 bytes smaller (an inline layer is missing)
PhWorld::PhWorld()
    : m_pairs(2), m_env(0), m_unk48(0), m_unk4C(false), m_active(false), m_maxDt(0.0f), m_stepDt(0.0f),
      m_dt(0.0f), m_steps(1), m_time(0.0f), m_carry(0.0f), m_fixedDt(false), m_unk6C(0),
      m_unk70(0), m_hasTrees(false) {
    SetEnv(0);
    m_collData = new PhCollData;
    if (s_detect == 0) {
        s_detect = new PhCollDetect;
    }
    s_detect->AddRef();
    if (s_solver == 0) {
        SetSolver(new PhCollSolver);
    }
}

// @rename 0x8013C864 __dt__14PhSTreeObjListFv

#pragma auto_inline off

// 0x8013C8C8
PhWorld::~PhWorld() {
    Clear();
    PhPairEl::ClearPool();
    m_env->Release();
    s_detect->Release();
    delete m_collData;
}

// 0x8013C9C0
void PhWorld::Clear() {
    RemoveAll();
    ReleasePairs();
    m_collData->fn_801282C4();
    m_collData->fn_8012827C();
}

// 0x8013CA04
void PhWorld::RemoveAll() {
    for (int i = 0; i < m_objects.GetNum(); i++) {
        (m_objects[i])->m_world = 0;
        fn_8015A4C0(m_objects[i]);
    }
    m_objects.Clear();
    m_active = false;
}

// 0x8013CA94
void PhWorld::ReleasePairs() {
    for (int i = 0; i < m_pairs.GetCount(); i++) {
        PhPairEl::Release(PairAt(m_pairs, i));
    }
    m_pairs.Clear();
}

// 0x8013CB04
void PhWorld::Remove(PhBasicObj* obj) {
    if (HasObj(m_objects, obj)) {
        RemovePairs(obj);
        if (m_hasTrees && obj->m_class == 0x150) {
            RemoveTree((PhSTreeObj*)obj);
        }
        m_objects.Remove(obj);
        if (m_active && (obj->GetType() & 8)) {
            UpdateActive();
        }
        fn_8015A4C0(obj);
    }
}

// 0x8013CBBC
bool PhWorld::Add(PhBasicObj* obj, bool pairs) {
    bool added = !m_objects.Contains(obj);
    if (added) {
        obj->AddRef();
        obj->m_world = this;
        if (pairs) {
            AddPairs(obj);
        }
        m_objects.Add(obj);
        if (m_hasTrees && obj->m_class == 0x150) {
            AddTree((PhSTreeObj*)obj);
        }
        if (obj->GetType() & 0xC) {
            m_active = true;
        }
        UpdateMaxDt();
        if (obj->m_class == 0x150) {
            ((PhSTreeObj*)obj)->SetEnv(m_env);
        }
    }
    return added;
}

// 0x8013CCC0
void PhWorld::UpdateActive() {
    m_active = false;
    for (int i = 0; i < m_objects.GetNum(); i++) {
        if ((m_objects[i])->GetType() & 8) {
            m_active = true;
            break;
        }
    }
}

static inline bool PairHas(PhPairEl* pair, PhCollEl* el) {
    return pair->m_a == el || pair->m_b == el;
}

inline bool PhWorldHasPair(PhPairElList& pairs, PhCollEl* a, PhCollEl* b) {
    for (int i = pairs.GetCount() - 1; i >= 0; i--) {
        if (PairHas(PairAt(pairs, i), a) && PairHas(PairAt(pairs, i), b)) {
            return true;
        }
    }
    return false;
}

// 0x8013CD4C
void PhWorld::EnablePair(PhBasicObj* a, PhBasicObj* b) {
    if (!PhWorldHasPair(m_pairs, ElOf(a), b->m_collEl)) {
        m_pairs.Add(PhPairEl::Create(a->m_collEl, b->m_collEl));
    }
}

// 0x8013CE24
void PhWorld::DisablePair(PhBasicObj* a, PhBasicObj* b) {
    PhCollEl* elB = b->m_collEl;
    DisablePair(a->m_collEl, elB);
}

// 0x8013CE4C
void PhWorld::DisablePair(PhCollEl* a, PhCollEl* b) {
    for (int i = m_pairs.GetCount() - 1; i >= 0; i--) {
        if (PairHas(PairAt(m_pairs, i), a) && PairHas(PairAt(m_pairs, i), b)) {
            PhPairEl::Release(PairAt(m_pairs, i));
            m_pairs.RemoveAt(i);
        }
    }
}

// 0x8013CF0C
void PhWorld::RemovePairs(PhBasicObj* obj) {
    RemovePairs(obj->m_collEl);
}

// 0x8013CF30
void PhWorld::RemovePairs(PhCollEl* el) {
    int removed = 0;
    for (int i = m_pairs.GetCount() - 1; i >= 0; i--) {
        if (PairHas(PairAt(m_pairs, i), el)) {
            PhPairEl::Release(PairAt(m_pairs, i));
            m_pairs.Set(i, 0);
            removed++;
        }
    }
    if (removed > 0) {
        m_pairs.Compact();
    }
}

// 0x8013CFE4
// NONMATCHING: stack frame size and el register copy order
void PhWorld::AddPairs(PhBasicObj* obj) {
    PhCollEl* el = obj->m_collEl;
    RemovePairs(el);
    for (int i = 0; i < m_objects.GetNum(); i++) {
        PhBasicObj* other = m_objects[i];
        if (obj != other) {
            if (m_unk4C || (obj->m_class & 0x10) || (other->m_class & 0x10)) {
                m_pairs.Add(PhPairEl::Create(other->m_collEl, el));
            }
        }
    }
}

// 0x8013D088
void PhWorld::SetEnv(iPhEnv* env) {
    if (m_env != 0) {
        m_env->Release();
    }
    if (env == 0) {
        env = new iPhEnv;
    }
    m_env = env;
    m_env->AddRef();
    for (int i = 0; i < m_objects.GetNum(); i++) {
        if (ObjAt(m_objects, i)->m_class == 0x150) {
            ((PhSTreeObj*)m_objects[i])->SetEnv(m_env);
        }
    }
}

// 0x8013D148
iPhEnv* PhWorld::GetEnv() {
    return m_env;
}

// 0x8013D150
// NONMATCHING: stack frame 0x30 smaller (inline layers missing)
void PhWorld::Collide() {
    VoidPListLock lockObjects((PhCollisionList*)&m_objects);
    VoidPListLock lockPairs((PhCollisionList*)&m_pairs);
    int i;
    for (i = 0; i < m_objects.GetNum(); i++) {
        m_objects[i]->fn_80133238();
    }
    s_detect->m_data = m_collData;
    s_detect->m_pairs = &m_pairs;
    m_collData->fn_801282C4();
    if (m_unk70 > 0 && m_collData->m_list18.m_count > 0) {
        s_detect->fn_80123068();
        m_unk70--;
    } else {
        s_detect->fn_80122F90();
        if (m_unk6C != 0) {
            m_unk70 = m_unk6C;
            m_collData->fn_8012827C();
            m_collData->fn_80128240();
        }
    }
    for (i = 0; i < m_trees.GetNum(); i++) {
        s_detect->m_pairs = m_trees[i]->m_pairs;
        s_detect->fn_80122F90();
    }
}

// 0x8013D2A0
void PhWorld::Solve() {
    s_solver->Solve(m_env, &m_collData->m_list4);
}

// 0x8013D2E0
void PhWorld::ApplyGravity(PhParticle* obj) {
    if (obj->GetType() & 4) {
        rmt::Vector g = m_env->m_gravityInternal;
        float mass = MassOf(obj);
        g.x *= mass;
        g.y *= mass;
        g.z *= mass;
        obj->AddForce(g);
    }
}

// 0x8013D39C
void PhWorld::Update() {
    if (m_active) {
        for (int i = 0; i < m_steps; i++) {
            Step();
        }
    } else {
        m_stepDt = m_dt;
        Collide();
    }
}

// 0x8013D418
void PhWorld::Step() {
    for (int i = 0; i < m_objects.GetNum(); i++) {
        (m_objects[i])->Update(m_stepDt);
    }
    Collide();
    s_solver->Solve(m_env, &m_collData->m_list4);
    m_time += m_stepDt;
}

// 0x8013D4C8
// NONMATCHING: stack frame size
void PhWorld::SetDt(float dt) {
    if (m_dt > 0.0f && dt > 10.0f * m_dt) {
        dt = 2.0f * m_dt;
    }
    m_dt = dt;
    UpdateSteps();
}

// 0x8013D620
// NONMATCHING: stack frame size; fixed-step compare operand order in the inlined UpdateSteps
void PhWorld::UpdateMaxDt() {
    float size = 1.0e9f;
    float g = m_env->m_gravityMagnitude;
    if (0.0f == g) {
        PhLength length(980.0f);
        PhTime time(1.0f);
        g = length.Get() / (time.Get() * time.Get());
    }
    for (int i = 0; i < m_objects.GetNum(); i++) {
        float s = m_objects[i]->m_param->GetMargin();
        size = s < size ? s : size;
    }
    m_maxDt = s_dtScale * PhSqrt(2.0f * size / g);
    UpdateSteps();
}

// @rename 0x8013D8E8 __dt__8PhLengthFv

// 0x8013D95C
void PhWorld::AddTree(PhSTreeObj* tree) {
    if (tree != 0 && tree->m_pairs != 0 && !HasTree(m_trees, tree)) {
        m_trees.Add(tree);
    }
}

// 0x8013D9C0
void PhWorld::RemoveTree(PhSTreeObj* tree) {
    m_trees.Remove(tree);
}

// 0x8013D9E4
// NONMATCHING: stack frame size
void PhWorld::RestoreState(PhWorldState* state) {
    m_time = state->m_time;
    m_carry = 0.0f;
    m_collData->fn_801282C4();
    m_collData->fn_8012827C();
    for (int i = 0; i < state->m_count; i++) {
        (m_objects[i])->m_world = this;
        (m_objects[i])->RestoreState(state->m_states[i]);
        m_objects[i]->fn_801332B8();
    }
}

// 0x8013DAA8
PhWorldState* PhWorld::CreateState() {
    PhWorldState* state = new PhWorldState;
    SaveState(state);
    return state;
}

// 0x8013DB0C
void PhWorld::SaveState(PhWorldState* state) {
    state->m_time = m_time;
    state->m_count = m_objects.m_count;
    state->m_states = new PhBasicObjState*[state->m_count];
    for (int i = 0; i < state->m_count; i++) {
        state->m_states[i] = (m_objects[i])->CreateState();
    }
}

// 0x8013DBB4
void PhWorld::GetBounds(int unused, rmt::Vector* a, rmt::Vector* b) {
    b->x = b->y = b->z = 0.0f;
    a->x = a->y = a->z = 0.0f;
}
#pragma auto_inline reset
