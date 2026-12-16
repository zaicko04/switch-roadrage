#ifndef GAME_PHSTREEOBJ_H
#define GAME_PHSTREEOBJ_H

// PhSTreeObj: a physics skeleton, a rigid body made of an array of PhSubSTreeObj joints that
// drive a tPose. TU game/PhSTreeObj.cpp:
// .text 0x80139708-0x8013BE24, .data 0x8024D010-0x8024D3A8 (PhSTreeState / PhBasicObjList /
// PhSTreeObj / iPhSpeed / PhSpeed RTTI and vtables; PhSTreeObj vtable 0x8024D228),
// .sdata 0x802A5348-0x802A5354 (statics), .sdata2 0x802AB768-0x802AB798, .sbss 0x802A98C0.
// Physics library: GC/1.2.5n. Include radmath with RMT_VECTOR_ASSIGN defined.

#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhSymMat.h"
#include "game/PhUnits.h"
#include "game/PhRgdBody.h"
#include "game/PhRgdBodyState.h"
#include "game/PhLRgdBody.h"
#include "game/PhSubSTreeObj.h"
#include "game/AccessCounter.h"
#include "game/iPhEnv.h"
#include "game/VoidPList.h"
#include "game/PhCollEl.h"
#include "game/PhPairEl.h"

// TODO(header): tPose (pure3d skeleton pose; joints of 0x90 bytes)
#ifndef PURE3D_TPOSE_TODO
#define PURE3D_TPOSE_TODO
struct tPoseJoint {
    rmt::Matrix m_local;    // 0x00
    rmt::Matrix m_world;    // 0x40
    tPoseJoint* m_parent;   // 0x80
    unsigned char m_pad84[0xC];
};
struct tPose : public tRefCounted {
    unsigned char m_pad8[0x8];
    tPoseJoint* m_joints;   // 0x10
    bool m_dirty;           // 0x14
};
#endif
// end TODO(header)

// A list of PhBasicObj* (vtable in this TU; weak dtor 0x8013A25C)
class PhBasicObjList : public VoidPList {
public:
    PhBasicObjList() : VoidPList(2) {}
    virtual ~PhBasicObjList() {}
    PhBasicObj*& operator[](int i) { return (PhBasicObj*&)Get(i); }
    PhBasicObj* GetObj(int i) { return (PhBasicObj*)Get(i); }
    bool Contains(PhBasicObj* o) { return VoidPList::Contains(o); }
    void Remove(PhBasicObj* o) { VoidPList::Remove(o); }
    void Add(PhBasicObj* o) { VoidPList::Add(o); }
};

// size 0x8C, vtable in this TU
class PhSTreeState : public PhRgdBodyState {
public:
    PhSTreeState(short type);
    virtual ~PhSTreeState();

    int m_unk7C;                   // 0x7C
    float m_dt;                    // 0x80
    int m_count;                   // 0x84
    PhBasicObjState** m_states;    // 0x88
};

// size 0x1E0, vtable 0x8024D228. m_class 0x150.
class PhSTreeObj : public PhRgdBody {
public:
    PhSTreeObj(float mass, float scale, PhSubSTreeObj* nodes, int count);
    virtual ~PhSTreeObj();
    virtual PhBasicObj* Clone();
    virtual void Scale(float s);
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* m);
    virtual void SetType(short type);
    virtual bool fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other);
    virtual void fn_8012C104(unsigned char flag);
    virtual void SetParam(iPhBasicObjParam* param);
    virtual void DebugDraw(int mode);
    virtual void SetCollEl(PhCollEl* el);
    virtual PhBasicObjState* CreateState();
    virtual void RestoreState(PhBasicObjState* state);
    virtual void Update(float dt);
    virtual void SaveState(PhBasicObjState* state);
    virtual void Move(const rmt::Vector* delta, const rmt::Matrix* rot);
    virtual void Translate(const rmt::Vector* delta);
    virtual bool fn_801358DC(rmt::Vector* impulse, rmt::Vector* angular);

    void SetNodes(PhSubSTreeObj* nodes);
    void CopyTo(PhSTreeObj* to);
    void SetPairs(PhPairElList* pairs);
    void UpdateInertia();
    void Step(float dt);
    void ClearImpulse();
    void SetEnv(AccessCounter* env); // the iPhEnv
    void Damp();
    bool Grab(PhSubSTreeObj* node, PhBasicObj* other);
    void FindCommon(PhSubSTreeObj* a, PhSubSTreeObj* b);
    void Release(PhSubSTreeObj* node);
    void UpdatePose();

    // the accessors the joints use (game/PhSubSTreeObj.cpp)
    float GetScale() { return m_scale; }
    int GetCount() { return m_count; }
    PhSubSTreeObj* GetNode(int i) { return &m_nodes[i]; }
    iPhDynObjParam* GetDynParam() { return m_dynParam; }
    float GetDt() { return m_dt; }
    iPhEnv* GetEnv() { return m_env; }
    PhSubSTreeObj* GetGrabbed() {
        PhSubSTreeObj* node = m_grabbed;
        return node;
    }
    PhSubSTreeObj* GetCommon() { return m_common; }
    float GetGravityStep() { // the speed gravity adds in one step
        float step;
        if (m_env) {
            step = GetDt() * GetEnv()->GetGravity();
        } else {
            step = 0.0f;
        }
        return step;
    }

    static bool s_unk5348;  // 0x802A5348
    static float s_maxScale; // 0x802A534C
    static float s_dampScale; // 0x802A5350
    static float s_minSpeed; // 0x802A98C0

    iPhEnv* m_env;              // 0x188
    tPose* m_pose;              // 0x18C
    PhSubSTreeObj* m_nodes;     // 0x190
    int m_count;                // 0x194
    float m_dt;                 // 0x198
    bool m_updated;             // 0x19C
    float m_sleepTime;          // 0x1A0
    float m_sleepDelay;         // 0x1A4
    float m_time;               // 0x1A8
    float m_maxSpeedSqr;        // 0x1AC
    float m_damp1B0;            // 0x1B0
    float m_damp1B4;            // 0x1B4
    float m_damp1B8;            // 0x1B8
    PhSubSTreeObj* m_grabbed;   // 0x1BC
    PhSubSTreeObj* m_common;    // 0x1C0
    bool m_hasCommon;           // 0x1C4
    PhPairElList* m_pairs;      // 0x1C8
    rmt::Vector m_impulseAng;   // 0x1CC
    int m_first;                // 0x1D8
};

// 0x8013BAA0: m = mass * (|r|^2 I - r r^T)
void ParallelAxis(PhSymMat* m, const rmt::Vector* r, float mass);

#endif
