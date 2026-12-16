#ifndef GAME_VEHICLE_H
#define GAME_VEHICLE_H

// The Vehicle TU (src/game/Vehicle.cpp): .text 0x800B0D1C-0x800B4F3C (__sinit 0x800B4EC0, weak
// tail 0x800B4F14-0x800B4F3C), .data 0x802162C8-0x80216490. The car physics members (the
// handling forces) are in a separate TU just before it, .text 0x800AE3EC-0x800B0D1C
// (src/game/unk_800AE3EC.cpp; no strings, so its name is unknown).

#include "game/EventListener.h"

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

class PhObj;
class UnkCarEngine;
class VehicleWheel;
class VehicleSound;
class iPhDynObjParam;
class iPhBasicObjParam;

// The player car. Its physics body (m_physics) is a rigid body held up by four wheels
// (m_wheels, the Wheel TU at 0x800B4F3C) and four ground planes (m_groundPlanes).
// vtable __vt__7Vehicle 0x80216410, size 0x3CC
class Vehicle : public EventListener {
public:
    Vehicle(int player, const char* name, int driver);         // 0x800B0D58
    virtual ~Vehicle();                                         // 0x800B23D4
    virtual void HandleEvent(int id, void* data, unsigned int userData); // 0x800B1A0C
    virtual bool IsDriveable() { return true; }                 // 0x10 (0x800AA090, weak)
    virtual unsigned int GetUpdateMask() { return 0x220; }      // 0x14 (0x800B4F34, weak)

    // Vehicle TU
    void Init();                                   // 0x800B1BA8
    void LoadParams();                             // 0x800B1EC0
    void ApplyParams();                            // 0x800B205C
    void AddToWorld();                             // 0x800B22F0
    void SetMass(float mass);                      // 0x800B253C
    void UpdateTopSpeed();                         // 0x800B258C
    float GetRideHeight();                         // 0x800B2614
    void Reset(bool atStart);                      // 0x800B262C
    void ResetAt(const rmt::Vector& pos, float rotation); // 0x800B2950
    void GetPosition(rmt::Vector* out);            // 0x800B29B4
    void GetDoorPosition(rmt::Vector* out);        // 0x800B2A08
    void GetSeatPosition1(rmt::Vector* out);       // 0x800B2A80
    void GetSeatPosition2(rmt::Vector* out);       // 0x800B2AF8
    float GetWheelBase();                          // 0x800B2B70
    void UpdateGroundPlanes();                     // 0x800B2B80
    void UpdateChassisPlane();                     // 0x800B2D58
    void SetState(unsigned int state);             // 0x800B3014
    void HornOn();                                 // 0x800B3130
    void HornOff();                                // 0x800B319C
    void Update(unsigned int mask, float dt);      // 0x800B3204
    void ClampSpin();
    void FindBadGround();                          // 0x800B3AC4
    bool IsFarFromOpponent();                      // 0x800B3C4C
    void CheckFlipped();                           // 0x800B3D44
    void ApplyGravity();                           // 0x800B3E44
    void UpdateWheelContact();                     // 0x800B3E6C
    bool IsStopped(float throttle, float steer);   // 0x800B3FA4
#ifdef PORT
    // The callers pass their frame time in f1 too (Player/AiPlayer::vf28), and this passes it on to
    // VehicleAIRenderData::Update(unsigned int, float) untouched; x86 needs it as a real argument.
    void UpdateEffects(unsigned int state, float dt); // 0x800B4088
#else
    void UpdateEffects(unsigned int state);        // 0x800B4088
#endif
    void ResetSkid(unsigned int state);            // 0x800B45C8
    void UpdateSkid();                             // 0x800B4724
    void CollideWheels();                          // 0x800B4AB0
    void UpdateWheelTransforms();                  // 0x800B4C84
    void UpdateWheelOffsets();                     // 0x800B4DFC
    float GetSpeedKPH();                           // 0x800B4EA0
    float GetTopSpeed();                           // 0x800B4EB8

    // physics TU (0x800AE3EC-0x800B0D1C)
    void fn_800AE3EC(float a, float b);
    void fn_800AE3F0(float dt);
    void fn_800AE480(float a, float b, float c, float d, float e);
    void fn_800AE9C8();
    void fn_800AEB08(float dt);
    void fn_800AED98(float a, float b, float c);
    void fn_800AF4F0(float a, float b, float c, bool d);
    void fn_800AFD60(float a, float b, float c, float d);
    void fn_800B0668(float a, float b, float c);
    void fn_800B0A48();

    void ClearSkid() {
        m_unk31C[0] = m_unk31C[1] = m_unk31C[2] = m_unk31C[3] = 0.0f;
        m_unk31C[4] = m_unk31C[5] = m_unk31C[6] = m_unk31C[7] = 0.0f;
        m_unk3C.x = m_unk31C[8] = m_unk31C[9] = m_unk3C.y = 0.0f;
        m_unk3C.z = 0.0f;
        m_unk48.x = 0.0f;
        m_unk48.y = 0.0f;
        m_unk48.z = 0.0f;
    }
    PhObj* GetPhysics() { return m_physics; }
    VehicleWheel* GetWheel(int i) { return m_wheels[i]; }
    int GetPlayerIndex() { return m_player; }

    rmt::Vector m_wheelOffsets[4];   // 0x8
    float m_unk38;                   // 0x38
    rmt::Vector m_unk3C;             // 0x3C
    rmt::Vector m_unk48;             // 0x48
    rmt::Vector m_unk54;             // 0x54
    float m_wheelContact[4];         // 0x60
    rmt::Vector m_unk70;             // 0x70
    rmt::Vector m_unk7C;             // 0x7C
    bool m_unk88;                    // 0x88
    bool m_unk89;                    // 0x89
    bool m_unk8A;                    // 0x8A
    float m_unk8C;                   // 0x8C
    rmt::Vector m_wheelNormals[4];   // 0x90
    float m_unkC0[4];                // 0xC0
    float m_unkD0[4];                // 0xD0
    float m_unkE0;                   // 0xE0
    rmt::Vector m_unkE4[4];          // 0xE4
    int m_player;                    // 0x114
    char* m_name;                    // 0x118
    UnkCarEngine* m_engine;          // 0x11C
    VehicleSound* m_sound;           // 0x120
    int m_driver;                    // 0x124
    PhObj* m_physics;                // 0x128
    rmt::Matrix m_transform;         // 0x12C
    rmt::Vector m_right;             // 0x16C
    rmt::Vector m_up;                // 0x178
    rmt::Vector m_forward;           // 0x184
    iPhDynObjParam* m_dynParam;      // 0x190
    iPhBasicObjParam* m_basicParam;  // 0x194
    VehicleWheel* m_wheels[4];       // 0x198
    PhObj* m_groundPlanes[4];        // 0x1A8
    int m_surfaces[4];               // 0x1B8
    PhObj* m_unk1C8;                 // 0x1C8
    PhObj* m_unk1CC;                 // 0x1CC
    bool m_inWorld;                  // 0x1D0
    float m_unk1D4;                  // 0x1D4
    float m_unk1D8;                  // 0x1D8
    float m_mass;                    // 0x1DC
    float m_acceleration;            // 0x1E0
    float m_topSpeed;                // 0x1E4
    float m_brake;                   // 0x1E8
    float m_eBrakeSpeedMaintain;     // 0x1EC
    float m_eBrakeLateralAdjust;     // 0x1F0
    float m_turnForceScale;          // 0x1F4
    float m_lowSpeedTurnForceScale;  // 0x1F8
    float m_turnForceSpeedThreshold; // 0x1FC
    float m_cmOffsetX;               // 0x200
    float m_cmOffsetY;               // 0x204
    float m_cmOffsetZ;               // 0x208
    float m_locomotionFriction;      // 0x20C
    float m_tireTransverseFriction;  // 0x210
    float m_tireForceMax;            // 0x214
    float m_kScale;                  // 0x218
    float m_cScale;                  // 0x21C
    float m_limitScale;              // 0x220
    float m_suspensionYAdjust;       // 0x224
    float m_wheelTrackScaleFront;    // 0x228
    float m_unk22C;                  // 0x22C
    float m_unk230;                  // 0x230
    float m_unk234;                  // 0x234
    float m_unk238;                  // 0x238
    float m_unk23C;                  // 0x23C
    float m_unk240;                  // 0x240
    float m_unk244;                  // 0x244
    float m_wheelScaleZ[4];          // 0x248
    float m_wheelScaleX[4];          // 0x258
    float m_wheelScaleY[4];          // 0x268
    float m_unk278;                  // 0x278
    float m_unk27C;                  // 0x27C
    float m_unk280;                  // 0x280
    float m_unk284;                  // 0x284
    float m_unk288;                  // 0x288
    bool m_unk28C;                   // 0x28C
    float m_peelOutBurstFudge;       // 0x290
    float m_eBrakeThresholdTime;     // 0x294
    float m_eBrakeRotateScale;       // 0x298
    float m_unk29C;                  // 0x29C
    float m_unk2A0;                  // 0x2A0
    float m_afterDriftBoostTime;     // 0x2A4
    float m_afterDriftBoostScale;    // 0x2A8
    bool m_unk2AC;                   // 0x2AC
    float m_unk2B0;                  // 0x2B0
    float m_unk2B4;                  // 0x2B4
    float m_unk2B8;                  // 0x2B8
    float m_lurchTorqueScale;        // 0x2BC
    float m_unk2C0;                  // 0x2C0
    float m_turnForce;               // 0x2C4
    float m_lowSpeedTurnForce;       // 0x2C8
    rmt::Vector m_cm;                // 0x2CC
    bool m_unk2D8;                   // 0x2D8
    bool m_unk2D9;                   // 0x2D9
    bool m_unk2DA;                   // 0x2DA
    float m_unk2DC;                  // 0x2DC
    bool m_unk2E0;                   // 0x2E0
    rmt::Vector m_unk2E4;            // 0x2E4
    rmt::Vector m_unk2F0;            // 0x2F0
    float m_unk2FC[8];               // 0x2FC
    float m_unk31C[10];              // 0x31C
    float m_unk344;                  // 0x344
    float m_unk348;                  // 0x348
    bool m_unk34C;                   // 0x34C
    bool m_unk34D;                   // 0x34D
    bool m_unk34E;                   // 0x34E
    bool m_unk34F;                   // 0x34F
    bool m_unk350;                   // 0x350
    bool m_unk351;                   // 0x351
    bool m_unk352;                   // 0x352
    bool m_unk353;                   // 0x353
    bool m_unk354;                   // 0x354
    rmt::Vector m_unk358;            // 0x358
    float m_unk364;                  // 0x364
    float m_unk368;                  // 0x368
    float m_unk36C;                  // 0x36C
    float m_unk370;                  // 0x370
    float m_unk374;                  // 0x374
    float m_unk378;                  // 0x378
    rmt::Vector m_startPosition;     // 0x37C
    float m_startRotationX;          // 0x388
    float m_startRotation;           // 0x38C
    bool m_unk390;                   // 0x390
    float m_unk394;                  // 0x394
    bool m_unk398;                   // 0x398
    bool m_unk399;                   // 0x399
    float m_unk39C;                  // 0x39C
    float m_unk3A0;                  // 0x3A0
    float m_unk3A4;                  // 0x3A4
    bool m_unk3A8;                   // 0x3A8
    bool m_unk3A9;                   // 0x3A9
    bool m_unk3AA;                   // 0x3AA
    bool m_unk3AB;                   // 0x3AB
    float m_unk3AC;                  // 0x3AC
    float m_speed;                   // 0x3B0
    rmt::Vector m_velocity;          // 0x3B4
    rmt::Vector m_unk3C0;            // 0x3C0
};

#endif
