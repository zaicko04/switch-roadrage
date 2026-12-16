#ifndef GAME_SUPERCAM_H
#define GAME_SUPERCAM_H

// The player camera. Two TUs: game/SuperCam.cpp (.text 0x8009FCFC-0x800A2E60, .data
// 0x80214D00-0x80214E08) and the helper TU in game/unk_800A35F8.cpp (.text
// 0x800A2E60-0x800A3618). HandleEvent (0x800A4498) and its jump table live in a later TU.

#include "game/EventListener.h"
#include "game/CameraSpline.h"

class Vehicle;
class PhObj;
class tPointCamera;
class PhSphere;
class CameraChain;
class EventLocator;

// One camera definition (loaded by SuperCamDefLoader, chunk 0x1013). size 0x30
struct SuperCamDef {
    SuperCamDef()
        : m_unk0(0.0f, 2.5f, 0.0f), m_unkC(0.0f, 4.0f, -12.0f), m_unk18(0.015f), m_unk1C(0.9f),
          m_unk20(1.0f), m_unk24(1.0f), m_unk28(100.0f), m_unk2C(4000.0f) {}

    rmt::Vector m_unk0; // 0x0 target offset
    rmt::Vector m_unkC; // 0xC position offset
    float m_unk18;      // 0x18
    float m_unk1C;      // 0x1C
    float m_unk20;      // 0x20
    float m_unk24;      // 0x24
    float m_unk28;      // 0x28
    float m_unk2C;      // 0x2C
};

extern "C" int lbl_802A329C[2];            // definition-set ids, -1 = free (.sdata)
extern "C" SuperCamDef lbl_8027C638[2][4]; // definition sets [player][mode]

// Header-level static of SuperCam.h (every TU including it has its own copy).
static rmt::Vector s_superCamOffset(4.3f, 1.4f, -9.08f);

// vtable __vt__8SuperCam (0x80214DF8), size 0x130
class SuperCam : public EventListener {
public:
    SuperCam();
    virtual ~SuperCam();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    void Init(Vehicle* vehicle, int car, int player, rmt::Vector offset); // 0x800A00EC
    void fn_800A03BC();
    void Update(float ms); // 0x800A0458
    void fn_800A0618(float ms);
    void fn_800A072C(PhObj* obj, bool snap, float ms);
    void fn_800A0A58(float ms);
    void fn_800A1B28();
    void fn_800A1C70();
    void fn_800A1D40();
    bool fn_800A1E6C(float ms);
    void fn_800A2010(float ms);
    void fn_800A2190(float ms);
    void fn_800A24C4(); // next mode
    void fn_800A2674(); // previous mode
    bool fn_800A280C(int type); // pick a camera chain for event 0x1A/0x1B

    // helper TU (game/unk_800A35F8.cpp)
    void fn_800A2E60();
    bool fn_800A2E64(CameraChain* chain, bool flag);
    void fn_800A2F88(int numPlayers);
    void fn_800A2F8C();
    void GetDirection(rmt::Vector* out); // 0x800A2F90
    tPointCamera* GetCamera();                  // 0x800A302C
    void fn_800A3034();
    static void Spring(float* pos, float* vel, float target, float k); // 0x800A3304
    bool fn_800A3374();
    void SetPositionTarget(rmt::Vector pos, rmt::Vector target,
                           rmt::Vector* up); // 0x800A33A4
    rmt::Vector GetUp(rmt::Vector pos, rmt::Vector target); // 0x800A349C
    void fn_800A35F4();

    // later TUs (game/unk_800A3618.cpp, game/SuperCam_2.cpp)
    void fn_800A394C();
    void RegisterEvents();   // 0x800A427C
    void UnregisterEvents(); // 0x800A446C
    void fn_800A4A24();

    tPointCamera* m_camera;   // 0x8
    rmt::Vector m_velocity;   // 0xC camera velocity
    rmt::Vector m_position;   // 0x18
    rmt::Vector m_target;     // 0x24
    rmt::Vector m_unk30;      // 0x30
    rmt::Vector m_posVel;     // 0x3C position spring velocity
    rmt::Vector m_targetVel;  // 0x48 target spring velocity
    rmt::Vector m_desiredPos; // 0x54
    rmt::Vector m_desiredTarget; // 0x60
    rmt::Vector m_push;       // 0x6C ground push
    rmt::Vector m_push2;      // 0x78 collision push
    bool m_collided;          // 0x84
    PhSphere* m_sphere;       // 0x88
    bool m_unk8C;             // 0x8C
    float m_timer;            // 0x90
    float m_unk94;            // 0x94
    float m_unk98;            // 0x98
    int m_mode;               // 0x9C 0..6
    bool m_unkA0;             // 0xA0
    bool m_unkA1;             // 0xA1
    CameraChain* m_chain;     // 0xA4
    EventLocator* m_locator;  // 0xA8
    bool m_unkAC;             // 0xAC
    bool m_unkAD;             // 0xAD
    Vehicle* m_vehicle;       // 0xB0
    int m_car;                // 0xB4
    int m_player;             // 0xB8
    unsigned int m_buttons;   // 0xBC
    SuperCamDef* m_def;       // 0xC0
    int m_unkC4;              // 0xC4
    int m_unkC8;              // 0xC8
    float m_unkCC;            // 0xCC
    bool m_unkD0;             // 0xD0
    bool m_unkD1;             // 0xD1
    rmt::Vector m_carPos;     // 0xD4
    bool m_unkE0;             // 0xE0
    bool m_unkE1;             // 0xE1
    bool m_unkE2;             // 0xE2
    bool m_unkE3;             // 0xE3
    float m_unkE4;            // 0xE4
    float m_unkE8;            // 0xE8
    float m_unkEC;            // 0xEC
    rmt::Vector m_unkF0;      // 0xF0
    float m_heading;          // 0xFC
    rmt::Vector m_dir;        // 0x100 smoothed direction
    rmt::Vector m_dirVel;     // 0x10C
    float m_unk118;           // 0x118
    float m_unk11C;           // 0x11C
    float m_unk120;           // 0x120
    bool m_unk124;            // 0x124
    float m_fov;              // 0x128
    float m_fovVelocity;      // 0x12C
};

#endif
