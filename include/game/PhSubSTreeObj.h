#ifndef GAME_PHSUBSTREEOBJ_H
#define GAME_PHSUBSTREEOBJ_H

// One joint of the pure3d physics skeleton (a PhSTreeObj owns an array of these, 0x138 bytes
// each). TU game/PhSubSTreeObj.cpp: .text 0x80136414-0x80139624, .data 0x8024CE70-0x8024CFF4,
// .sdata 0x802A52C0-0x802A533F, .sbss 0x802A9898-0x802A98BF, .sdata2 0x802AB708-0x802AB75F.
// Built with GC/1.2.5n like the rest of the physics library.
// PhOneDOFData.h's PhDOFLink stand-in is this class (m_parent 0x60, m_center 0x98, m_matrix 0xBC).

// Include radmath with RMT_VECTOR_ASSIGN defined (see game/PhBasicObj.h).
#include "game/VoidPList.h"
#include "game/PhBasicObj.h"
#include "game/PhSymMat.h"
#include "game/PhCollEl.h"
#include "game/PhOneDOFData.h"

class PhSTreeObj;
class PhSubSTreeObj;

// The children of a joint (size 0x14)
class PhSubSTreeObjList : public VoidPList {
public:
    PhSubSTreeObjList() : VoidPList(2) {}
    virtual ~PhSubSTreeObjList();
    PhSubSTreeObj*& Get(int i) { return (PhSubSTreeObj*&)VoidPList::Get(i); }
};

// vtable 0x8024CF50, size 0x138
class PhSubSTreeObj : public PhBasicObj {
public:
    PhSubSTreeObj();
    virtual ~PhSubSTreeObj();
    // the weak copies of the three inline virtuals are emitted at the TU end, 0x801395BC-
    virtual rmt::Matrix* GetTransform() { return &m_matrix; }                   // 0x1C
    virtual void GetScaledTransform(rmt::Matrix* out);                          // 0x28
    virtual short GetType();                                                    // 0x30 (inline)
    virtual float GetInvMass();                                                 // 0x34
    virtual float GetMass();                                                    // 0x38
    virtual void fn_8012C004(rmt::Vector* point, PhSymMat* invInertia, PhBasicObj* other);
    virtual bool fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other);
    virtual void fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity);
    virtual void fn_8012C0C4(rmt::Vector* point, rmt::Vector* normal, PhBasicObj* other);
    virtual void fn_8012C104(unsigned char flag);
    virtual float fn_80132E8C();                                                // 0x50 energy
    virtual bool CanCollide(PhBasicObj* other);                                 // 0x54 (inline)
    virtual PhBasicObj* GetParent() { return (PhBasicObj*)m_tree; }             // 0x5C
    virtual int GetGroup() { return m_index; }                                  // 0x60
    virtual void DebugDraw(int mode);                                           // 0x68
    virtual PhBasicObjState* CreateState();                                     // 0x70
    virtual void RestoreState(PhBasicObjState* state);                          // 0x74
    virtual void SaveState(PhBasicObjState* state);                             // 0x80
    virtual PhSubSTreeObj* GetParentJoint() { return m_parent; } // 0x84 (weak 0x8013222C)

    PhSubSTreeObj* GetParentSub() { return m_parent; }

    void Reset();
    void SetDOF(PhDOFData* dof);
    void SetUnkAC(float v);
    void SetParent(PhSubSTreeObj* parent);
    void ComputeInvInertia();
    void UpdateDOF(float damping, float scale);
    void fn_8013691C();
    void fn_80136A74(rmt::Vector a, rmt::Vector b);
    void fn_80136CA4(rmt::Vector a, rmt::Vector b, bool flag);
    bool fn_8013703C(rmt::Vector* v, rmt::Vector* out);
    void fn_80137774(rmt::Vector* point, PhSymMat* mat);
    void fn_801379A4(rmt::Vector* point, rmt::Vector* normal);
    bool fn_80137C68(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* mat, PhBasicObj* other);
    bool fn_80138238(float dot);
    void fn_80138310();
    float GetJointMass();
    bool IsAncestorOf(PhSubSTreeObj* obj);
    void SetMatrix(rmt::Matrix* m, float scale, bool integrate);
    void fn_80138F5C(rmt::Matrix m); // m_center = m's rotation of m_localCenter (m by value)
    void fn_80138FA8(rmt::Vector* unused);
    void RemoveCollEl(PhCollEl* el);
    void AddCollEl(PhCollEl* el, bool setOwner);
    PhCollEl* CloneCollEl();

    static float s_unkC0; // 0x802A52C0
    static float s_unkC4; // 0x802A52C4
    static float s_unkC8; // 0x802A52C8
    static float s_unkCC; // 0x802A52CC
    static float s_unkD0; // 0x802A52D0
    static float s_unkD4; // 0x802A52D4
    static float s_unkD8; // 0x802A52D8
    static float s_unkDC; // 0x802A52DC
    static float s_unkE0; // 0x802A52E0
    static float s_unkE4; // 0x802A52E4
    static float s_unkE8; // 0x802A52E8
    static bool s_unkEC;  // 0x802A52EC
    static float s_unkF0; // 0x802A52F0

    int m_index;                    // 0x58
    int m_parentIndex;              // 0x5C
    PhSubSTreeObj* m_parent;        // 0x60
    PhSTreeObj* m_tree;             // 0x64
    PhSubSTreeObjList* m_children;  // 0x68
    bool m_hasColl;                 // 0x6C (it or a descendant has a collision volume)
    PhSymMat m_inertia;             // 0x70
    rmt::Vector m_localCenter;         // 0x8C
    rmt::Vector m_center;              // 0x98 (m_localCenter rotated by m_matrix)
    float m_mass;                   // 0xA4
    float m_centerDist;             // 0xA8
    float m_unkAC;                  // 0xAC
    float m_unkB0;                  // 0xB0
    float m_unkB4;                  // 0xB4
    PhDOFData* m_dof;               // 0xB8
    rmt::Matrix m_matrix;           // 0xBC
    rmt::Vector m_angVel;              // 0xFC
    rmt::Vector m_vel;                 // 0x108
    rmt::Vector m_accel;               // 0x114
    float m_unk120;                 // 0x120
    bool m_unk124;                  // 0x124
    float m_invInertia;             // 0x128
    float m_unk12C;                 // 0x12C
    bool m_unk130;                  // 0x130
    bool m_unk131;                  // 0x131
    // 0x134: padding (the class is 8-aligned through tEntity)
};

// vtable 0x8024CE9C, size 0x24 (the base's m_unk8 is not set by this ctor)
class PhSubSTreeState : public PhBasicObjState {
public:
    PhSubSTreeState(PhSubSTreeObj* obj) : PhBasicObjState(obj->m_class) {}
    virtual ~PhSubSTreeState();

    unsigned char m_padC[0x18];
};

#endif
