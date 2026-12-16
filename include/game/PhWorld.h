#ifndef GAME_PHWORLD_H
#define GAME_PHWORLD_H

// PhWorld: the physics simulation (objects, collision pairs, skeletons, time stepping).
// TU game/PhWorld.cpp: .text 0x8013C65C-0x8013DBD4,
// .data 0x8024D3C0-0x8024D508 (iPhLength / PhLength / PhSTreeObjList / PhWorld RTTI and
// vtables; PhWorld vtable 0x8024D458), .sdata 0x802A5418 (0.4f static),
// .sdata2 0x802AB7A8-0x802AB7E0, .sbss 0x802A98C8-0x802A98D4. Physics library: GC/1.2.5n.

#include "radmath/vector.hpp"
#include "game/iPhEnv.h"
#include "game/PhUnits.h"
#include "game/PhCollSolver.h"
#include "game/iPhBasicObjParam.h"
#include "game/PhSTreeObj.h"
#include "game/PhWorldState.h"

class PhCollData;
class PhCollDetect;
class PhCollisionList;

// A list of PhSTreeObj* (vtable in this TU; weak dtor 0x8013C864)
class PhSTreeObjList : public VoidPList {
public:
    PhSTreeObjList() : VoidPList(2) {}
    virtual ~PhSTreeObjList() {}
    PhSTreeObj*& operator[](int i) { return (PhSTreeObj*&)Get(i); }
    bool Contains(PhSTreeObj* t) { return VoidPList::Contains(t); }
    void Remove(PhSTreeObj* t) { VoidPList::Remove(t); }
    void Add(PhSTreeObj* t) { VoidPList::Add(t); }
};

// vtable 0x8024D458, size 0x78
class PhWorld {
public:
    PhWorld();
    virtual ~PhWorld();
    virtual bool Add(PhBasicObj* obj, bool pairs);                  // 0x0C
    virtual void Update();                                          // 0x10
    virtual PhWorldState* CreateState();                            // 0x14
    virtual void RestoreState(PhWorldState* state);                 // 0x18
    virtual void GetBounds(int unused, rmt::Vector* a, rmt::Vector* b); // 0x1C
    virtual void Step();                                            // 0x20
    virtual void SaveState(PhWorldState* state);                    // 0x24

    static void SetSolver(PhCollSolver* solver);
    static PhCollDetect* GetDetect();
    static void ClearStatics();

    void Clear();
    void RemoveAll();
    void ReleasePairs();
    void Remove(PhBasicObj* obj);
    void UpdateActive();
    void EnablePair(PhBasicObj* a, PhBasicObj* b);
    void DisablePair(PhBasicObj* a, PhBasicObj* b);
    void DisablePair(PhCollEl* a, PhCollEl* b);
    void RemovePairs(PhBasicObj* obj);
    void RemovePairs(PhCollEl* el);
    void AddPairs(PhBasicObj* obj);
    void SetEnv(iPhEnv* env);
    iPhEnv* GetEnv();
    void Collide();
    void Solve();
    void ApplyGravity(PhParticle* obj);
    void SetDt(float dt);
    void UpdateMaxDt();
    void AddTree(PhSTreeObj* tree);
    void RemoveTree(PhSTreeObj* tree);

    void UpdateSteps() {
        if (m_fixedDt) {
            m_stepDt = m_dt < m_maxDt ? m_dt : m_maxDt;
            m_steps = 1;
        } else if (!s_carry) {
            int n = (int)(m_dt / m_maxDt) + 1;
            m_steps = n > 10 ? 10 : n;
            m_stepDt = m_dt / m_steps;
        } else {
            m_steps = (int)((m_dt + m_carry) / m_maxDt + 0.5f);
            m_carry = (m_dt + m_carry) - m_steps * m_maxDt;
            if (m_steps > 10) {
                m_steps = 10;
            }
            m_stepDt = m_maxDt;
        }
    }

    static PhCollDetect* s_detect; // 0x802A98C8
    static PhCollSolver* s_solver; // 0x802A98CC
    static bool s_carry;           // 0x802A98D0
    static float s_dtScale;        // 0x802A5418

    PhBasicObjList m_objects;   // 0x04
    PhPairElList m_pairs;       // 0x18
    PhSTreeObjList m_trees;     // 0x2C
    PhCollData* m_collData;     // 0x40
    iPhEnv* m_env;              // 0x44
    int m_unk48;                // 0x48
    bool m_unk4C;               // 0x4C (pair every object, not just the dynamic ones)
    bool m_active;              // 0x4D (some object is dynamic)
    float m_maxDt;              // 0x50
    float m_stepDt;             // 0x54
    float m_dt;                 // 0x58
    int m_steps;                // 0x5C
    float m_time;               // 0x60
    float m_carry;              // 0x64
    bool m_fixedDt;             // 0x68
    int m_unk6C;                // 0x6C
    int m_unk70;                // 0x70
    bool m_hasTrees;            // 0x74
};

#endif
