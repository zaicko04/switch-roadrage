#ifndef GAME_ANIMATINGOBJECT_H
#define GAME_ANIMATINGOBJECT_H

// The AnimatingObject TU (src/game/AnimatingObject.cpp): .text 0x800BE7D0-0x800BF0DC (its __sinit
// is 0x800BF0A0). Normalize, the animated world textures (AnimatingTex) and the animated world
// objects (AnimatingObject).

#include "pure3d/tEntity.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

float Normalize(rmt::Vector* v);

// TODO(header): pure3d animation / drawables
class tFrameController : public tEntity {
public:
    virtual void Advance(float dt, bool update); // 0xC
};
class tAnimationFrameController : public tFrameController {};
struct tPoseJoint {
    unsigned char m_pad0[0x40];
    rmt::Matrix m_worldMatrix; // 0x40
    unsigned char m_pad80[0x10];
};
struct tPose {
    unsigned char m_pad0[0x10];
    tPoseJoint* m_joints; // 0x10
};
class tCompositeDrawable : public tEntity {
public:
    class DrawableElement {
    public:
        virtual tEntity* GetDrawable(); // 0x8
        unsigned char m_pad4[0xC];
        int m_poseIndex; // 0x10
    };
    virtual void Display(); // 0xC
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
    virtual tPose* GetPose(); // 0x34

    unsigned char m_pad10[0x3C];
    int m_numElements;            // 0x4C
    DrawableElement** m_elements; // 0x50
};
// end TODO(header)

// An animated texture of the world. vtable 0x80217248, size 0x20
class AnimatingTex : public tEntity {
public:
    AnimatingTex();
    virtual ~AnimatingTex();
    void SetFrameController(tAnimationFrameController* controller);

    tAnimationFrameController* m_controller; // 0x10
    int m_unk14;                             // 0x14
    int m_unk18;                             // 0x18
    unsigned char m_pad1C[0x4];
};

class tWorldObject;

// An animated world object: a composite drawable whose elements are bound to world objects
// (moved with the pose joints). vtable 0x80217218, size 0x38
class AnimatingObject : public tEntity {
public:
    // A drawable element bound to a world object. size 0x14
    struct Binding {
        Binding();
        tWorldObject* m_object;                       // 0x0
        tCompositeDrawable::DrawableElement* m_element; // 0x4
        unsigned char m_pad8[0xC];
    };

    AnimatingObject();
    virtual ~AnimatingObject();
    void SetFrameController(tAnimationFrameController* controller);
    void SetDrawable(tCompositeDrawable* drawable);
    void Init();
    void Display();
    void Update(int elapsed);

    tAnimationFrameController* m_controller; // 0x10
    tCompositeDrawable* m_drawable;          // 0x14
    bool m_initialised;                      // 0x18
    Binding* m_bindings;                     // 0x1C
    int m_numBindings;                       // 0x20
    unsigned int m_frame;                    // 0x24 render frame of the last update
    int m_unk28;                             // 0x28
    int m_unk2C;                             // 0x2C
    bool m_broken;                           // 0x30 an object was knocked off: stop animating
    bool m_hidden;                           // 0x31 bound to world objects (not drawn itself)
};

#endif
