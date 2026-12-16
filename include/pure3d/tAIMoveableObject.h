#ifndef PURE3D_TAIMOVEABLEOBJECT_H
#define PURE3D_TAIMOVEABLEOBJECT_H

// The tAIMoveableObject TU: .text 0x8008027C-0x80082484 (__sinit 0x80081AB8, weak tail
// 0x80081B84-0x80082484), vtable 0x80210EF0. See src/pure3d/tAIMoveableObject.cpp.
// NOTE: game/tMoveableObject.h still declares its own tWorldObject / PhObj stand-ins, whose
// slots do not fit the overrides below; it should include game/tWorldObject.h instead (the
// source file substitutes a corrected tMoveableObject until then).
#include "game/tMoveableObject.h"
#include "msl/vector"

struct AIMessage;
class tPlayerCar;
class tEventRecipient;
class tDrawablePose;
class tPoseAnimationController;
class tAnimPlayer;
class tFrameController;

// A tMoveableObject driven by an AI state machine (states pushed on a stack, messages through
// CAIMessageRouter lbl_8026A6D8), a skeleton pose and an animation player, and a simple
// walk-to-target / turn-to-heading mover. HandleMessage (0x68) and slot 0x6C are pure.
// vtable 0x80210EF0, size 0x118
class tAIMoveableObject : public tMoveableObject {
public:
    tAIMoveableObject();
    virtual ~tAIMoveableObject();
    // 0xC: inline in the real header (calls AdvanceAnim, UpdatePose and the drawable); its weak
    // copy is emitted by game/cGridRenderable.cpp (0x8005DDFC), not here.
    virtual void Display();
    virtual void Update(float dt);                                  // 0x10
    virtual void SetFullTransform(const rmt::Matrix* matrix);       // 0x14
    virtual const rmt::Vector* GetPosition();                       // 0x18
    virtual rmt::Matrix* GetTransform();                            // 0x1C
    virtual void SetPosition(const rmt::Vector* pos);               // 0x20
    virtual void SetPhysics(PhObj* physics);                        // 0x28
    virtual int vf38() { return 1; }                                // 0x38
    virtual int vf5C() { return 0; }                                // 0x5C
    virtual void UpdateAI(float dt);                                // 0x64
    virtual bool HandleMessage(unsigned int state, AIMessage* message, int unk) = 0; // 0x68
    virtual void vf6C(unsigned int state) = 0;                      // 0x6C
    virtual void PlayAnim(unsigned long long uid);                  // 0x70
    virtual void PlayAnim(const char* name);                        // 0x74
    virtual void SetSpeed(float speed);                             // 0x78
    virtual float vf7C() { return 0.0f; }                           // 0x7C
    virtual void vf80() {}                                          // 0x80

    void Enter();
    void SetNextState(unsigned int state, bool now);
    void SendMessage(unsigned int type, tAIMoveableObject* target, int data,
                            unsigned int delay);
    void PushState(unsigned int state);
    bool PopState();
    void ClearStates();
    void SetState(unsigned int state);
    void MoveToTarget(float dt);
    void SetTarget(const rmt::Vector* target);
    void Turn(float dt);
    void SyncTransform();
    void OnRest();
    void AdvanceAnim();
    void SetDrawable(const char* name, tDrawablePose* drawable); // name unused
    void LoadModel(const char* name, const char* skeleton, const char* section, const char* anim);
    tPoseAnimationController* CreatePose(const char* skeleton);
    void UpdatePose();
    float Distance(tPlayerCar* car);
    void SetAnim(unsigned long long uid);
    void SetAnim(const char* name);
    void PopAnim();
    void SetEventRecipient(tEventRecipient* recipient);
    void SetController(tFrameController* controller);

    tFrameController* m_controller90;  // 0x90
    int m_unk94;                       // 0x94
    tRefCounted* m_unk98;              // 0x98 owned
    std::vector<unsigned int> m_states; // 0x9C
    unsigned int m_state;              // 0xA8
    unsigned int m_nextState;          // 0xAC
    float m_lastDt;                    // 0xB0
    bool m_stateChanged;               // 0xB4
    bool m_restSent;                   // 0xB5
    bool m_advancing;                  // 0xB6
    tPoseAnimationController* m_pose;  // 0xB8 (drives the drawable's tPose)
    float m_unkBC;                     // 0xBC
    float m_animTime;                  // 0xC0
    tAnimPlayer* m_player;             // 0xC4
    std::vector<unsigned long long> m_anims; // 0xC8
    tRefCounted* m_unkD4;              // 0xD4
    bool m_unkD8;                      // 0xD8
    bool m_unkD9;                      // 0xD9
    float m_targetHeading;             // 0xDC
    float m_heading;                   // 0xE0
    float m_turnSpeed;                 // 0xE4
    float m_maxTurnSpeed;              // 0xE8
    float m_turnDir;                   // 0xEC
    float m_turnAccel;                 // 0xF0
    float m_unkF4;                     // 0xF4
    float m_speed;                     // 0xF8
    float m_unkFC;                     // 0xFC
    rmt::Vector m_target;              // 0x100
    bool m_hasTarget;                  // 0x10C
    float m_distance;                  // 0x110
};

#endif
