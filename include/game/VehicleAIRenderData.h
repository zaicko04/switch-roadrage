#ifndef GAME_VEHICLEAIRENDERDATA_H
#define GAME_VEHICLEAIRENDERDATA_H

// The VehicleAIRenderData TU (src/game/VehicleAIRenderData.cpp): .text 0x800AA5AC-0x800AE3B8
// (__sinit 0x800AE358, weak tail 0x800AE394 tCompositeDrawable::Display and 0x800AE3B4
// DriverDialogCallback::vf08), .data 0x80215E18-0x80216140, .sdata 0x802A3580-0x802A35F4,
// .sdata2 0x802AAB70-0x802AABF0, .bss 0x8027CAB8, .sbss 0x802A92D0-0x802A92E0.
// Draws a car: chassis, wheels (spun and steered), steering wheel, windshield, the driver (a
// posed composite drawable with sway / accelerate / brake / wave animations and two spring
// joints for the head and passenger), its shadow and exhaust particles. Each Vehicle owns one
// (Vehicle+0x120, allocated in the Vehicle TU).

#include "game/tMoveableObject.h" // rmt::Vector / rmt::Matrix, tRefCounted

class Vehicle;
class IVoiceDialog;
class CPrimGroupShadow;
class VehicleShadowGeometry;
class tDrawable;
class tCompositeDrawable;
class tPoseAnimation;
class tPoseAnimationController;
class tParticleSystemInstance;
class tFrameController;
class VehicleAIRenderData;

// TODO(header): DialogCallback (no code of its own; same block as game/Passenger.h)
#ifndef GAME_DIALOGCALLBACK_TODO_DECLARED
#define GAME_DIALOGCALLBACK_TODO_DECLARED
class DialogCallback {
public:
    virtual void vf08() = 0;
    virtual void vf0C(int event) = 0;
    virtual void vf10(int event) = 0;
};
#endif
// end TODO(header)

// Clears the owner's "dialog playing" flag when the driver's dialog line finishes.
// vtable 0x80215FA8, size 0x8
class DriverDialogCallback : public DialogCallback {
public:
    DriverDialogCallback(VehicleAIRenderData* owner) : m_owner(owner) {}
    virtual void vf08() {}          // 0x800AE3B4 (weak)
    virtual void vf0C(int event);   // 0x800AE2EC
    virtual void vf10(int event);   // 0x800AE2F0

    VehicleAIRenderData* m_owner; // 0x4
};

// A spring joint of the driver model (head / passenger), simulated in the car's frame.
// size 0x48
struct VehicleAISpring {
    float m_limitY;        // 0x0
    float m_limitX;        // 0x4
    float m_mass;          // 0x8
    float m_stiffness;     // 0xC (computed)
    float m_damping;       // 0x10 (computed)
    float m_scale;         // 0x14
    float m_dampingRatio;  // 0x18
    rmt::Vector m_rest;    // 0x1C (joint position in the rest pose)
    rmt::Vector m_world;   // 0x28 (m_local in world space)
    rmt::Vector m_local;   // 0x34
    float m_velocityY;     // 0x40
    float m_velocityX;     // 0x44
};

// vtable 0x80216124, size 0x510
class VehicleAIRenderData {
public:
    VehicleAIRenderData(Vehicle* vehicle, const char* name); // 0x800AA5AC
    void Reset();                                            // 0x800AA968
    virtual ~VehicleAIRenderData();                          // 0x800AAD1C
    virtual void Init();                                     // 0x800AAF2C
    bool IsVisible();                                        // 0x800AC1DC
    void DisplayParticles();                                 // 0x800AC2DC
    void DisplayWindshield();                                // 0x800AC41C
    int GetPlayerIndex();                                    // 0x800AC4EC
    void Display();                                          // 0x800AC4F8
    float GetRideHeight();                                   // 0x800AC9E4
    void DisplayShadow(CPrimGroupShadow* shadow);            // 0x800ACA08
    void ClearWheelLocks();                                  // 0x800ACBC0
    void Update(unsigned int flags, float dt);               // 0x800ACBD8
    void UpdateHeadSpring(float dt);                         // 0x800ADD78
    void UpdatePassengerSpring(float dt);                    // 0x800AE064
    void OnDialogStart(IVoiceDialog* dialog, int event);     // 0x800AE2E4
    void OnDialogStop(IVoiceDialog* dialog);                 // 0x800AE2E8

    rmt::Matrix m_bodyTransform;         // 0x4 (the chassis, drawn)
    bool m_hasWheels;                    // 0x44 (false for "frinkcar")
    int m_particleMode;                  // 0x48 (1: speed-scaled exhaust)
    bool m_swaying;                      // 0x4C
    Vehicle* m_vehicle;                  // 0x50
    char* m_name;                        // 0x54
    tDrawable* m_chassis;                // 0x58
    VehicleShadowGeometry* m_shadow;     // 0x5C
    tDrawable* m_wheels[4];              // 0x60
    tDrawable* m_steeringWheel;          // 0x70
    tDrawable* m_windshield;             // 0x74
    tDrawable* m_brakes;                 // 0x78
    int m_unk7C;                         // 0x7C
    tParticleSystemInstance* m_particles; // 0x80
    rmt::Matrix m_transform;             // 0x84 (the physics body)
    rmt::Matrix m_wheelSpin[4];          // 0xC4
    rmt::Matrix m_wheelSteerLeft;        // 0x1C4 (front wheels; not an array: the ctor only
    rmt::Matrix m_wheelSteerRight;       // 0x204  constructs m_wheelSpin with __construct_array)
    rmt::Matrix m_steeringWheelTransform; // 0x244
    rmt::Matrix m_windshieldTransform;   // 0x284
    float m_wheelSpeed[4];               // 0x2C4
    bool m_wheelLocked[4];               // 0x2D4
    float m_steer;                       // 0x2D8
    float m_maxSteer;                    // 0x2DC
    float m_blendTime;                   // 0x2E0
    bool m_unk2E4;                       // 0x2E4
    tFrameController* m_unk2E8;          // 0x2E8
    DriverDialogCallback* m_dialogCallback; // 0x2EC
    bool m_dialogActive;                 // 0x2F0
    rmt::Matrix m_driverTransform;       // 0x2F4
    rmt::Matrix m_unk334;                // 0x334
    rmt::Matrix m_unk374;                // 0x374
    tCompositeDrawable* m_driver;        // 0x3B4
    tPoseAnimationController* m_animController; // 0x3B8
    tPoseAnimation* m_swayLeft;          // 0x3BC
    tPoseAnimation* m_swayRight;         // 0x3C0
    tPoseAnimation* m_turnBack;          // 0x3C4
    tPoseAnimation* m_goodbye;           // 0x3C8
    tPoseAnimation* m_waveLeft;          // 0x3CC
    tPoseAnimation* m_waveRight;         // 0x3D0
    tPoseAnimation* m_accel;             // 0x3D4
    tPoseAnimation* m_decel;             // 0x3D8
    float m_speed;                       // 0x3DC (forward speed)
    bool m_unk3E0;                       // 0x3E0
    bool m_unk3E1;                       // 0x3E1
    float m_unk3E4;                      // 0x3E4
    float m_brakeThreshold;              // 0x3E8
    bool m_accelerating;                 // 0x3EC
    bool m_braking;                      // 0x3ED
    bool m_brakeDone;                    // 0x3EE
    bool m_accelDone;                    // 0x3EF
    int m_accelFrames;                   // 0x3F0
    int m_decelFrames;                   // 0x3F4
    float m_accelFrame;                  // 0x3F8
    float m_decelFrame;                  // 0x3FC
    float m_unk400;                      // 0x400
    bool m_waving;                       // 0x404
    bool m_sayingGoodbye;                // 0x405
    int m_swayLeftFrames;                // 0x408
    int m_swayRightFrames;               // 0x40C
    int m_turnBackFrames;                // 0x410
    float m_swayLeftFrame;               // 0x414
    float m_swayRightFrame;              // 0x418
    float m_turnBackFrame;               // 0x41C
    bool m_turningBack;                  // 0x420
    rmt::Vector m_headJoint;             // 0x424 ("%s_dl")
    rmt::Vector m_passengerJoint;        // 0x430 ("%s_pl")
    rmt::Vector m_rightJawJoint;         // 0x43C ("%s_jr")
    rmt::Vector m_leftJawJoint;          // 0x448 ("%s_jl")
    rmt::Vector m_leftHandJoint;         // 0x454 ("%s_lh")
    rmt::Vector m_rightHandJoint;        // 0x460 ("%s_rh")
    int m_neckJoint;                     // 0x46C
    float m_gravity;                     // 0x470
    bool m_unk474;                       // 0x474
    bool m_unk475;                       // 0x475
    VehicleAISpring m_headSpring;        // 0x478
    VehicleAISpring m_passengerSpring;   // 0x4C0
    bool m_unk508;                       // 0x508
    bool m_isPolice;                     // 0x509
    float m_wheelTimer;                  // 0x50C
};

#endif
