#ifndef GAME_VEHICLEDB_H
#define GAME_VEHICLEDB_H

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// Per-vehicle tuning record (filled in from the vehicle database script). Every field has a
// "has been set" bit in m_flags (36 bits); m_state is 2 once all of them are set.
// size 0x100
class VehicleDB {
public:
    VehicleDB();
    virtual ~VehicleDB();

    bool IsComplete();
    void Reset();

    int GetID();
    bool SetID(int value);
    const char* GetName();
    bool SetName(const char* value);
    const char* GetSoundsFilename();
    bool SetSoundsFilename(const char* value);
    const char* GetSoundConfigFilename();
    bool SetSoundConfigFilename(const char* value);
    const char* GetMeshName();
    bool SetMeshName(const char* value);
    int GetDriverID();
    bool SetDriverID(int value);
    const rmt::Vector& GetTriggerBoxTopX();
    bool SetTriggerBoxTopX(const rmt::Vector& value);
    const rmt::Vector& GetTriggerBoxP2();
    bool SetTriggerBoxP2(const rmt::Vector& value);
    const rmt::Vector& GetTriggerBoxP3();
    bool SetTriggerBoxP3(const rmt::Vector& value);
    const rmt::Vector& GetTriggerBoxBottomZ();
    bool SetTriggerBoxBottomZ(const rmt::Vector& value);
    float GetMass();
    bool SetMass(float value);
    float GetAcceleration();
    bool SetAcceleration(float value);
    float GetTopSpeed();
    bool SetTopSpeed(float value);
    float GetBrake();
    bool SetBrake(float value);
    float GetEBrakeSpeedMaintain();
    bool SetEBrakeSpeedMaintain(float value);
    float GetEBrakeLateralAdjust();
    bool SetEBrakeLateralAdjust(float value);
    float GetEBrakeRotateScale();
    bool SetEBrakeRotateScale(float value);
    float GetEBrakeThresholdTime();
    bool SetEBrakeThresholdTime(float value);
    float GetpeelOutBurstFudge();
    bool SetpeelOutBurstFudge(float value);
    float GetafterDriftBoostTime();
    bool SetafterDriftBoostTime(float value);
    float GetafterDriftBoostScale();
    bool SetafterDriftBoostScale(float value);
    float GetlurchTorqueScale();
    bool SetlurchTorqueScale(float value);
    float GetTurnForceScale();
    bool SetTurnForceScale(float value);
    float GetLowSpeedTurnForceScale();
    bool SetLowSpeedTurnForceScale(float value);
    float GetturnForceSpeedThreshold();
    bool SetturnForceSpeedThreshold(float value);
    float GetCMOffsetX();
    bool SetCMOffsetX(float value);
    float GetCMOffsetY();
    bool SetCMOffsetY(float value);
    float GetCMOffsetZ();
    bool SetCMOffsetZ(float value);
    float GetLocomotionFrictionCoeff();
    bool SetLocomotionFrictionCoeff(float value);
    float GetTireTransverseFrictionCoeff();
    bool SetTireTransverseFrictionCoeff(float value);
    float GetTireForceMaxCoeff();
    bool SetTireForceMaxCoeff(float value);
    float GetKScale();
    bool SetKScale(float value);
    float GetCScale();
    bool SetCScale(float value);
    float GetLimitScale();
    bool SetLimitScale(float value);
    float GetSuspensionYAdjust();
    bool SetSuspensionYAdjust(float value);
    float GetwheelTrackScaleFront();
    bool SetwheelTrackScaleFront(float value);

private:
    inline void MarkSet(int bit);

public:
    // 0x00 vptr
    int m_id;                           // 0x04
    char m_name[32];                    // 0x08
    char m_soundsFilename[10];          // 0x28
    char m_soundConfigFilename[10];     // 0x32
    char m_meshName[32];                // 0x3C
    int m_driverID;                     // 0x5C
    rmt::Vector m_triggerBoxP1;         // 0x60
    rmt::Vector m_triggerBoxP2;         // 0x6C
    rmt::Vector m_triggerBoxP3;         // 0x78
    rmt::Vector m_triggerBoxP4;         // 0x84
    float m_mass;                       // 0x90
    float m_acceleration;               // 0x94
    float m_topSpeed;                   // 0x98
    float m_brake;                      // 0x9C
    float m_eBrakeSpeedMaintain;        // 0xA0
    float m_eBrakeLateralAdjust;        // 0xA4
    float m_eBrakeRotateScale;          // 0xA8
    float m_eBrakeThresholdTime;        // 0xAC
    float m_peelOutBurstFudge;          // 0xB0
    float m_afterDriftBoostTime;        // 0xB4
    float m_afterDriftBoostScale;       // 0xB8
    float m_lurchTorqueScale;           // 0xBC
    float m_turnForceScale;             // 0xC0
    float m_lowSpeedTurnForceScale;     // 0xC4
    float m_turnForceSpeedThreshold;    // 0xC8
    float m_cmOffsetX;                  // 0xCC
    float m_cmOffsetY;                  // 0xD0
    float m_cmOffsetZ;                  // 0xD4
    float m_locomotionFrictionCoeff;    // 0xD8
    float m_tireTransverseFrictionCoeff; // 0xDC
    float m_tireForceMaxCoeff;          // 0xE0
    float m_kScale;                     // 0xE4
    float m_cScale;                     // 0xE8
    float m_limitScale;                 // 0xEC
    float m_suspensionYAdjust;          // 0xF0
    float m_wheelTrackScaleFront;       // 0xF4
    void* m_flags;                      // 0xF8 bit array (fn_80075560, QueueItem.cpp)
    int m_state;                        // 0xFC 0 = reset, 1 = partly set, 2 = complete
};

#endif
