#ifndef GAME_TMOVEABLEOBJECT_H
#define GAME_TMOVEABLEOBJECT_H

#include "pure3d/tEntity.h"

// TODO(header): MSL math
extern "C" float sqrtf(float x);
// end TODO(header)

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): physics objects (PhObj vtable family; slots 2 and 29 are inline and emitted weak
// in the tMoveableObject TU: 0x80082D18, 0x80082D14)
class PhObj : public tEntity {
public:
    virtual PhObj* GetObject();                          // 0xC
    virtual void GetPosition(rmt::Vector* out) {         // 0x10
        out->x = m_position.x;
        out->y = m_position.y;
        out->z = m_position.z;
    }
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void SetTransform(rmt::Matrix* m);           // 0x24
    virtual void GetTransform(rmt::Matrix* out);         // 0x28
    virtual void SetMode(int mode);                      // 0x2C
    virtual short GetType();                             // 0x30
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
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void Update(float dt) {}                     // 0x7C
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void SetDynParam(void* param);               // 0x90 (PhParticle::SetDynParam)

    rmt::Vector GetVelocity() const { return m_velocity; }

    void* m_owner;            // 0x10
    unsigned char m_pad14[0x18];
    rmt::Vector m_position;   // 0x2C
    unsigned char m_pad38[0x4];
    void* m_unk3C;            // 0x3C
    unsigned char m_pad40[0x70];
    rmt::Vector m_velocity;   // 0xB0
};
extern "C" void fn_801332B8(PhObj* obj);
// end TODO(header)

// TODO(header): animation/pose controller held at tMoveableObject+0x78 (0x8008A6xx/0x8008A8xx)
struct tPoseController {
    unsigned char m_pad0[0x2C];
    unsigned char m_unk2C[0x4]; // 0x2C
};
extern "C" void fn_8008A624(tPoseController* controller);
extern "C" void fn_8008A64C(tPoseController* controller, float speed);
extern "C" float fn_8008A67C(tPoseController* controller);
extern "C" void fn_8008A8C0(void* pose);
extern "C" void fn_8008A8C8(void* pose, void* object);
// end TODO(header)

class CellObject;

// TODO(header): pure3d tWorldObject (tWorldObject.cpp, vtable 0x802123B8, size 0x78)
class tWorldObject : public tEntity {
public:
    tWorldObject();
    virtual ~tWorldObject();
    virtual void Display();                              // 0xC
    virtual void Update(float dt);                       // 0x10
    virtual void vf14();
    virtual rmt::Vector* GetPosition();                  // 0x18
    virtual rmt::Matrix* GetTransform();                 // 0x1C
#ifdef PORT
    // const, as defined (game/tWorldObject.h), so the names link to the definitions
    virtual void SetPosition(const rmt::Vector* pos);    // 0x20
    virtual void SetTransform(const rmt::Matrix* m);     // 0x24
#else
    virtual void SetPosition(rmt::Vector* pos);          // 0x20
    virtual void SetTransform(rmt::Matrix* m);           // 0x24
#endif
    virtual void vf28();
#ifdef PORT
    // Named and typed as in game/tWorldObject.h so that the overrides below (tMoveableObject) and
    // in game/Traffic.h land on these slots in GCC's vtables (they were new slots before).
    virtual void OnHit(void* unused, const rmt::Vector* pos, float impulse); // 0x2C
#else
    virtual void vf2C();
#endif
    virtual void OnCollision(struct tCollision* collision, const rmt::Vector* pos, float impulse); // 0x30
    virtual void vf34();
    virtual int vf38() { return 0; }                     // 0x38
#ifdef PORT
    virtual bool vf3C();                                 // 0x3C
    virtual bool vf40();                                 // 0x40
#else
    virtual void vf3C();
    virtual void vf40();
#endif
    virtual void vf44();
    virtual void SetCellObject(CellObject* object);      // 0x48
    virtual int vf4C();
    virtual void vf50();
#ifdef PORT
    virtual unsigned long long GetTypeUID();             // 0x54
    virtual void SetTypeUID(unsigned long long uid);     // 0x58
#else
    virtual void vf54();
    virtual void vf58();
#endif

    void* m_unk10;              // 0x10
    void* m_drawable;           // 0x14
    PhObj* m_physics;           // 0x18
    rmt::Matrix m_transform;    // 0x1C
    rmt::Vector m_position;     // 0x5C
    unsigned char m_pad68[0x10];
};
extern "C" int fn_8008BE5C(tWorldObject* object, unsigned int flag);            // TestFlag
extern "C" void fn_8008BE30(tWorldObject* object, unsigned int flag, bool set); // SetFlag
extern "C" void fn_8008ACA4(tWorldObject* object, const char* types); // SetCollisionTypes
// end TODO(header)

// A tWorldObject driven by a physics object and an animation controller. Registers itself in
// the world grid through a CellObject. vtable 0x802110F8, size 0x90
class tMoveableObject : public tWorldObject {
public:
    tMoveableObject();
    virtual ~tMoveableObject();
    virtual void Update(float dt);                       // 0x10
#ifdef PORT
    // The inline overrides the GameCube emits weak in the tAIMoveableObject TU (0x800823B8-
    // 0x800823D0, see src/game/tAIMoveableObject.cpp). GCC builds this vtable (and those of
    // Pedestrian, Passenger, BurnsAi and Traffic) from this header, so without them the slots
    // fell back to tWorldObject's: vf3C false, GetTypeUID 0 and SetTypeUID a no-op (destruction
    // missions never matched moveable objects; ChasePlayer reacted to hitting them).
    virtual bool vf3C() { return true; }                                 // 0x3C
#endif
    virtual void SetCellObject(CellObject* object);      // 0x48
    virtual int vf4C();
    virtual void vf50();
#ifdef PORT
    virtual unsigned long long GetTypeUID() { return m_typeUID; }        // 0x54
    virtual void SetTypeUID(unsigned long long uid) { m_typeUID = uid; } // 0x58
#endif
    virtual int vf5C() { return 0; }                     // 0x5C
    virtual bool CheckRest(PhObj* physics);              // 0x60

    void fn_8008289C();
    void SetInitialTransform(const rmt::Matrix* matrix);
    void SyncTransform();
    void fn_80082C78();
    void SetController(tPoseController* controller);
    tPoseController* fn_80082CD0();
    tPoseController* GetController();
    void* GetPose();
    void fn_80082CEC();

    static int s_count;

    tPoseController* m_controller; // 0x78
    rmt::Matrix* m_initialTransform; // 0x7C
    CellObject* m_cellObject;      // 0x80
    unsigned char m_pad84[0x4];
    // A u64 (the ctor stores 0x8C then 0x88, the u64 pattern); it makes the class 8-byte aligned,
    // which pads Passenger to 0x178, BurnsAi to 0x138 and tAIMoveableObject to 0x118.
    unsigned long long m_typeUID;   // 0x88 (GetTypeUID / SetTypeUID, slots 0x54 / 0x58)
};

#endif
