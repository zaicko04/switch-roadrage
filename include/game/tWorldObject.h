#ifndef GAME_TWORLDOBJECT_H
#define GAME_TWORLDOBJECT_H

// The tWorldObject TU (src/game/tWorldObject.cpp): .text 0x8008AB38-0x8008C1AC (__sinit
// 0x8008C038, weak tail 0x8008C0E0-0x8008C1AC), .data 0x802121E0-0x8021250C.
// NOTE: game/tMoveableObject.h still carries its own stand-in for this class; it should include
// this header instead.

#include "pure3d/tEntity.h"

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): pure3d drawable (only the slot tWorldObject::Display calls)
class tWorldDrawable : public tEntity {
public:
    virtual void Display(); // 0xC
};
// end TODO(header)

class PhObj;
class CellObject;
class tWorldObjectCollisionSound;
class tWorldObjectParticleSystemInstance;
struct tCollision;

// Data passed with the world object collision events (11 = hit by a player, see OnCollision).
struct tWorldObjectEvent {
    tWorldObjectEvent() : m_unk0(0), m_object(0), m_impulse(0.0f) {}
    void* m_unk0;            // 0x0
    class tWorldObject* m_object; // 0x4
    rmt::Vector m_position;  // 0x8
    float m_impulse;         // 0x14
};

// A placeable object of the world: a drawable, an optional physics object, a transform, a
// collision sound and a particle system. vtable 0x802123B8, size 0x78
class tWorldObject : public tEntity {
public:
    tWorldObject();
    virtual ~tWorldObject();
    virtual void Display() { m_drawable->Display(); }                      // 0xC
    virtual void Update(float dt);                                          // 0x10
    virtual void SetFullTransform(const rmt::Matrix* matrix);               // 0x14
    virtual const rmt::Vector* GetPosition();                               // 0x18
    virtual rmt::Matrix* GetTransform();                                    // 0x1C
    virtual void SetPosition(const rmt::Vector* pos);                       // 0x20
    virtual void SetTransform(const rmt::Matrix* matrix);                   // 0x24
    virtual void SetPhysics(PhObj* physics);                                // 0x28
    virtual void OnHit(void* unused, const rmt::Vector* pos, float impulse);         // 0x2C
    virtual void OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse); // 0x30
    virtual void OnScrape(void* unused, const rmt::Vector* pos, float impulse);      // 0x34
    virtual int vf38() { return 0; }                                        // 0x38
    virtual bool vf3C() { return false; }                                   // 0x3C
    virtual bool vf40() { return true; }                                    // 0x40
    virtual void vf44() {}                                                  // 0x44
    virtual void SetCellObject(CellObject* object) {}                       // 0x48
    virtual bool vf4C() { return false; }                                   // 0x4C
    virtual void vf50() {}                                                  // 0x50
    virtual unsigned long long GetTypeUID() { return 0; }                   // 0x54
    virtual void SetTypeUID(unsigned long long uid) {}                      // 0x58

    void SetProperties(const char* properties);
    static tWorldObjectCollisionSound* FindCollisionSound(const char* name);
    void SetCollisionSound(tWorldObjectCollisionSound* sound);
    void SetCollisionSound(const char* name);
    static tWorldObjectParticleSystemInstance* FindParticleSystem(const char* name);
    void SetParticleSystem(tWorldObjectParticleSystemInstance* particles);
    void SetParticleSystem(const char* name);
    void ReleaseCollisionSound();
    void SetDrawable(tWorldDrawable* drawable);
    rmt::Matrix* GetMatrix();
    void PlaySound(const rmt::Vector* pos, float impulse);
    void PlayCollisionSound(tCollision* collision, const rmt::Vector* pos, float impulse);
    void TriggerHitEvent(int id, void* data);
    void PlayHitEffect(const rmt::Vector* pos);
    void FillEvent(tWorldObjectEvent* event, void* unk, const rmt::Vector* pos, float impulse);
    unsigned int SetFlag(unsigned int flag, bool set);
    bool TestFlag(unsigned int flag);
    void SetActive(bool set);
    bool IsActive();
    void SetFlag28(bool set);
    void SetPlayerFlag(int player, bool set);
    bool TestPlayerFlag(int player);
    void SetPlayerHit(int player, bool set);
    bool TestPlayerHit(int player);
    bool IsTransit();

    tWorldObjectParticleSystemInstance* m_particles; // 0x10
    tWorldDrawable* m_drawable;                      // 0x14
    PhObj* m_physics;                                // 0x18
    rmt::Matrix m_transform;                         // 0x1C
    rmt::Vector m_position;                          // 0x5C
    int m_unk68;                                     // 0x68
    int m_unk6C;                                     // 0x6C
    tWorldObjectCollisionSound* m_collisionSound;    // 0x70
    unsigned int m_flags;                            // 0x74
};

#endif
