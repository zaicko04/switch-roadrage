#ifndef GAME_PLAYER_H
#define GAME_PLAYER_H

// The Player TU: .text 0x8009F4B0-0x8009FCFC (provisional unit game/Player.cpp plus the three
// weak DialogCallback overrides 0x8009FCF0-0x8009FCFC at the head of game/SuperCam.cpp),
// .data 0x80214C98-0x80214D00.
// One human player: owns its car, its camera and the per-player physics object manager. The
// global instances are lbl_8026AA48[2] (GetPlayer(i)); AiPlayer (game/AiPlayer.h,
// lbl_8026AE20[2], size 0x38) derives from it.

#include "radmath/radmath.hpp"

class PhObj;
class PhWorld;
class PhizObjectManager; // game/PhizObjectManager.h

// TODO(header): DialogCallback (vtable lbl_8021152C). Three callback slots and no virtual
// destructor: Player overrides all three with empty functions (0x8009FCF0..0x8009FCF8) and
// declares its destructor as a new slot 0x14; AiPlayer's slot 0x8 (0x800B63FC) is a real
// callback. game/IVoiceDialog.h declares slot 0x8 as a destructor; see header_todo.
#ifndef GAME_DIALOGCALLBACK_TODO_DECLARED
#define GAME_DIALOGCALLBACK_TODO_DECLARED
class DialogCallback {
public:
    virtual void vf08() = 0;          // 0x8
    virtual void vf0C(int event) = 0; // 0xC: the line started
    virtual void vf10(int event) = 0; // 0x10: the line finished
};
#endif
// end TODO(header)

class Vehicle;  // game/Vehicle.h (vtable __vt__7Vehicle, size 0x3CC; ctor 0x800B0D58)
class SuperCam; // game/SuperCam.h (size 0x130; ctor 0x8009FCFC)
class PhSphere; // game/PhSphere.h (size 0x44; ctor 0x80129900)

// vtable 0x80214CB4, size 0x30
class Player : public DialogCallback {
public:
    Player();
    virtual ~Player();                                             // 0x14
    virtual void vf18();                                           // 0x18
    virtual void Init(int player, PhWorld* world);                 // 0x1C
    virtual void Shutdown();                                       // 0x20
    virtual void Update(int unused, unsigned int flags, float dt); // 0x24
    // 0x28 / 0x2C: Player's versions pass flags (r4) / dt (f1) on to the car untouched.
    virtual void vf24(unsigned int flags);                         // 0x28
    virtual void vf28(unsigned int flags, float dt);               // 0x2C
    virtual void EnableCarCollisions();                            // 0x30
    virtual void DisableCarCollisions();                           // 0x34
    // Inline: emitted weak (kept at 0x8009FCF0..0x8009FCF8, after the Player TU's __sinit).
    virtual void vf08() {}
    virtual void vf0C(int event) {}
    virtual void vf10(int event) {}

    Vehicle* GetVehicle() { return m_vehicle; }
    int GetIndex() { return m_index; }
    PhizObjectManager* GetPhiz() { return m_phiz; }
    // Inline (defined in Player.cpp, where PhizObjectManager is complete).
    void SetCarCollision(PhObj* physics, bool enable);

    void UpdatePhysicsObjects();
    void fn_8009FB44();
    bool fn_8009FB68(const rmt::Vector* position);

    bool m_unk4;               // 0x4
    bool m_unk5;               // 0x5
    bool m_unk6;               // 0x6
    bool m_unk7;               // 0x7
    int m_index;               // 0x8
    Vehicle* m_vehicle;        // 0xC
    SuperCam* m_camera;        // 0x10
    PhizObjectManager* m_phiz; // 0x14
    PhWorld* m_world;          // 0x18
    float m_dt;                // 0x1C
    float m_unk20;             // 0x20
    float m_staticRadius;      // 0x24
    float m_moveableRadius;    // 0x28
    PhSphere* m_sphere;        // 0x2C
};

// The two human players.
extern "C" Player lbl_8026AA48[2];
inline Player* GetPlayer(int index) { return &lbl_8026AA48[index]; }

#endif
