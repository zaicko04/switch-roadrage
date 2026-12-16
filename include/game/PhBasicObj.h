#ifndef GAME_PHBASICOBJ_H
#define GAME_PHBASICOBJ_H

// PhBasicObj: the base of every pure3d physics object (a named entity with a position, a
// collision volume tree and a shared parameter block), size 0x58, vtable 0x8024C9B8.
// Its TU (with PhObj, see game/PhObj.h): game/PhBasicObj.cpp, .text 0x80132E98-0x80133F54.
// Physics library: built with GC/1.2.5n.
// Include radmath with RMT_VECTOR_ASSIGN defined (every Vector copy in the physics library is
// float-wise).
//
// m_class (0x38) is the class id: 2 PhBasicObj, 4 PhObj, 8 PhMovObj, 0x10 PhParticle, 0x150 a
// class whose collision volume is shared by its clones. m_type (0x3A, GetType/SetType) is the
// simulation type: 0xC = dynamic (PhParticle's default), bit 1 = ignores impulses, bit 2 =
// affected by gravity.

#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"

class PhCollEl;
class PhSymMat;
class PhWorld;
class iPhBasicObjParam;

// TODO(header): pddiColour (pddi) and the physics debug draw helpers. The helpers live in the
// game/AccessCounter.cpp TU (line 0x8013E848, arrow 0x8013EA0C, box 0x8013EA64, cross 0x8013EC40).
#ifndef PDDI_PDDICOLOUR_TODO
#define PDDI_PDDICOLOUR_TODO
struct pddiColour {
    pddiColour(unsigned int c) : m_colour(c) {}
    pddiColour(int r, int g, int b, int a) { m_colour = (a << 24) | (r << 16) | (g << 8) | b; }
    unsigned int m_colour;
};
#endif
void fn_8013E848(const rmt::Vector& a, const rmt::Vector& b, const pddiColour& colourA,
                 const pddiColour& colourB);                                                 // line
void fn_8013EA0C(const rmt::Vector& pos, const rmt::Vector& u, const rmt::Vector& v,
                 const pddiColour& colour); // arrow (v is unused)
void fn_8013EA64(const rmt::Vector& centre, const rmt::Vector& extent, const pddiColour& colour); // box
void fn_8013EC40(const rmt::Vector& pos, float size, const pddiColour& colour);              // cross
// end TODO(header)

// TODO(header): pure3d tRefCounted / tEntity (tEntity ctor 0x80146E40, dtor 0x80146E88)
#ifndef PURE3D_TREFCOUNTED_TODO
#define PURE3D_TREFCOUNTED_TODO
class tRefCounted {
public:
    tRefCounted();
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
extern "C" void fn_8015A4C0(tRefCounted* obj); // tRefCounted::Release
#endif
#if !defined(PURE3D_TENTITY_PE_TODO) && !defined(PURE3D_TCHUNKHANDLER_SGEO_TODO)
#define PURE3D_TENTITY_PE_TODO
class tEntity : public tRefCounted {
public:
    tEntity();
    virtual ~tEntity();
    unsigned long long m_uid; // 0x8
};
#endif
// end TODO(header)

// A saved object state (see CreateState / SaveState / RestoreState), size 0xC,
// vtable 0x8024C774. All members inline (dtor emitted weak at 0x80132DCC).
class PhBasicObjState {
public:
    PhBasicObjState(short cls) : m_class(cls) {}
    virtual ~PhBasicObjState() {}

    short m_class; // 0x4 (the owner's m_class)
    int m_unk8;    // 0x8
};

// size 0x58
class PhBasicObj : public tEntity {
public:
    PhBasicObj();                                                          // 0x80132E98
#ifdef PORT
    // Port: the copy assignment is defined out of line in game/PhComposite.cpp (0x8012CB0C);
    // declaring it stops GCC from also emitting an implicit inline one in every user.
    PhBasicObj& operator=(const PhBasicObj& o);
#endif
    virtual ~PhBasicObj();                                                 // 0x08
    virtual PhBasicObj* Clone();                                           // 0x0C
    virtual void GetPosition(rmt::Vector* out) { *out = m_position; }      // 0x10 (weak 0x80082D18)
    virtual rmt::Vector* GetCentre() { return &m_position; }               // 0x14 (weak 0x80122800)
    virtual rmt::Vector* GetPositionPtr() { return &m_position; }          // 0x18 (weak 0x8008238C)
    virtual rmt::Matrix* GetTransform();                                   // 0x1C
    virtual void Scale(float scale) {}                                     // 0x20 (weak 0x80133F1C)
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot) {} // 0x24 (weak 0x80133F20)
    virtual void GetScaledTransform(rmt::Matrix* out) { out->Identity(); } // 0x28 (weak 0x80133F24)
    virtual void SetType(short type) { m_type = type; }                    // 0x2C (weak 0x80057944)
    virtual short GetType() { return m_type; }                             // 0x30 (weak 0x80082384)
    virtual float GetInvMass() { return 0.0f; }                            // 0x34 (weak 0x80122808)
    virtual float GetMass() { return 0.0f; }                               // 0x38 (weak 0x80132E84)
    // the collision response hooks (defaults in game/PhOneDOFData.cpp, the PhCollSolver TU)
    virtual void fn_8012C004(rmt::Vector* point, PhSymMat* invInertia, PhBasicObj* other); // 0x3C
    virtual bool fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other);                           // 0x40
    virtual void fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity);   // 0x44 (velocity at point)
    virtual void fn_8012C0C4(rmt::Vector* point, rmt::Vector* normal, PhBasicObj* other); // 0x48
    virtual void fn_8012C104(unsigned char flag);                          // 0x4C (apply impulses)
    virtual float fn_80132E8C() { return 0.0f; }                           // 0x50 (PhParticle: m v^2)
    virtual bool CanCollide(PhBasicObj* other) { return true; }            // 0x54 (weak 0x801226FC)
    virtual void SetParam(iPhBasicObjParam* param);                        // 0x58
    virtual PhBasicObj* GetParent() { return 0; }                          // 0x5C (weak 0x80090D0C)
    virtual int GetGroup() { return 0; }                                   // 0x60 (weak 0x801295D4)
    virtual void Stop() {}                                                 // 0x64 (weak 0x80132E94)
    virtual void DebugDraw(int mode);                                      // 0x68
    virtual void SetCollEl(PhCollEl* el);                                  // 0x6C
    virtual PhBasicObjState* CreateState();                                // 0x70
    virtual void RestoreState(PhBasicObjState* state) {}                   // 0x74 (weak 0x80133F48)
    virtual bool fn_801325D0() {                                           // 0x78 (weak 0x801325D0)
        if (GetParent()) {
            return GetParent()->fn_801325D0();
        }
        return m_marked;
    }
    virtual void Update(float dt) {}                                       // 0x7C (weak 0x80082D14)
    virtual void SaveState(PhBasicObjState* state) {}                      // 0x80 (weak 0x80133F4C)

    void fn_80133238(); // bring the collision volume up to date
    void fn_801332B8();
    void fn_80133310(PhBasicObj* clone); // the rest of Clone: collision volume and name

    short GetClass() { return m_class; }
    PhCollEl* GetCollEl() { return m_collEl; }
    iPhBasicObjParam* GetParam() { return m_param; }
    PhWorld* GetWorld() { return m_world; }

    int m_unk10;                // 0x10
    char m_name[0x18];          // 0x14
    rmt::Vector m_position;     // 0x2C
    short m_class;              // 0x38
    short m_type;               // 0x3A
    PhCollEl* m_collEl;         // 0x3C
    bool m_unk40;               // 0x40 (m_collEl is up to date)
    PhWorld* m_world;           // 0x44 (the world it was added to)
    iPhBasicObjParam* m_param;  // 0x48
    bool m_marked;              // 0x4C
    bool m_unk4D;               // 0x4D
    int m_id;                   // 0x50 (unique, kept by Clone)
    bool m_unk54;               // 0x54
#ifdef PORT
    // 0x55-0x58 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail55[3];
#endif
};

#endif
