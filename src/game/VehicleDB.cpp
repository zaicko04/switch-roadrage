// The VehicleDB TU: .text 0x8000E4A8-0x80010B6C, .data 0x80204B00-0x802058F0.
// UNIT-NOTE: game/unk_80010B30.cpp (0x80010B30-0x80010B6C) is this TU's __sinit (the
// header-level statics below); it #includes this file. GetID() and GetName() were compiled
// here but dead-stripped by the linker: they have no code in the DOL, but their warning strings
// (0x80204B0C, 0x80204B8C) are still in this TU's .data, so they are kept in the source.
#include "game/VehicleDB.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* strcpy(char* dst, const char* src);

// TODO(header): bit array class implemented in QueueItem.cpp (0x80075560-0x800757A4)
extern "C" void* fn_80075560(void* self, int count);    // ctor
extern "C" void fn_80075694(void* self, short flags);   // dtor
extern "C" void fn_800756E8(void* self, int bit);       // set bit
extern "C" void fn_80075720(void* self, int bit);       // clear bit
extern "C" bool fn_80075760(void* self, int bit);       // test bit

struct UnkFlags {
#ifdef PORT
    UnkFlags(int count); // game/unk_800757A4.cpp
#else
    UnkFlags(int count) { fn_80075560(this, count); }
#endif
    int m_count;          // 0x0
    unsigned int* m_bits; // 0x4
};
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8000E4A8
VehicleDB::VehicleDB() {
    m_flags = new UnkFlags(36);
    sprintf(m_meshName, "DEADMEAT");
    Reset();
}

// 0x8000E524
VehicleDB::~VehicleDB() {
    fn_80075694(m_flags, 1);
}

// 0x8000E588
bool VehicleDB::IsComplete() {
    if (m_state == 2) {
        return true;
    }
    return false;
}

// 0x8000E5A4
void VehicleDB::Reset() {
    for (int i = 0; i < 36; i++) {
        fn_80075720(m_flags, i);
    }
    m_state = 0;
}

inline void VehicleDB::MarkSet(int bit) {
    fn_800756E8(m_flags, bit);
    bool complete = true;
    for (int i = 0; i < 36; i++) {
        if (!fn_80075760(m_flags, i)) {
            complete = false;
            break;
        }
    }
    if (complete) {
        m_state = 2;
    } else {
        m_state = 1;
    }
}

// Dead-stripped by the linker (no address); its string is still in .data.
int VehicleDB::GetID() {
    if (!fn_80075760(m_flags, 0)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetID() Warning: ID has not been set.\n");
    }
    return m_id;
}

// 0x8000E5F8
bool VehicleDB::SetID(int value) {
    if (fn_80075760(m_flags, 0)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetID() Warning: ID has been overwritten. Previous value (%d)\n", m_id);
    }
    m_id = value;
    MarkSet(0);
    return true;
}

// Dead-stripped by the linker (no address); its string is still in .data.
const char* VehicleDB::GetName() {
    if (!fn_80075760(m_flags, 1)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetName() Warning: Name has not been set.\n");
    }
    return m_name;
}

// 0x8000E6C0
bool VehicleDB::SetName(const char* value) {
    if (fn_80075760(m_flags, 1)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetName() Warning: Name has been overwritten. Previous value (%s)\n", m_name);
    }
    strcpy(m_name, value);
    MarkSet(1);
    return true;
}

// 0x8000E790
const char* VehicleDB::GetSoundsFilename() {
    if (!fn_80075760(m_flags, 2)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetSoundsFilename() Warning: Sound Filename has not been set.\n");
    }
    return m_soundsFilename;
}

// 0x8000E7E4
bool VehicleDB::SetSoundsFilename(const char* value) {
    if (fn_80075760(m_flags, 2)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetSoundsFilename() Warning: Sound Filename has been overwritten. Previous value (%s)\n", m_soundsFilename);
    }
    strcpy(m_soundsFilename, value);
    MarkSet(2);
    return true;
}

// 0x8000E8B4
const char* VehicleDB::GetSoundConfigFilename() {
    if (!fn_80075760(m_flags, 3)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetSoundConfigFilename() Warning: Sound Filename has not been set.\n");
    }
    return m_soundConfigFilename;
}

// 0x8000E908
bool VehicleDB::SetSoundConfigFilename(const char* value) {
    if (fn_80075760(m_flags, 3)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetSoundConfigFilename() Warning: Sound Config Filename has been overwritten. Previous value (%s)\n", m_soundsFilename); // the original prints the sounds filename
    }
    strcpy(m_soundConfigFilename, value);
    MarkSet(3);
    return true;
}

// 0x8000E9D8
const char* VehicleDB::GetMeshName() {
    if (!fn_80075760(m_flags, 4)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetMeshName() Warning: Mesh Name has not been set.\n");
    }
    return m_meshName;
}

// 0x8000EA2C
bool VehicleDB::SetMeshName(const char* value) {
    if (fn_80075760(m_flags, 4)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetMeshName() Warning: Mesh Name has been overwritten. Previous value (%s)\n", m_meshName);
    }
    strcpy(m_meshName, value);
    MarkSet(4);
    return true;
}

// 0x8000EAFC
int VehicleDB::GetDriverID() {
    if (!fn_80075760(m_flags, 5)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetDriverID() Warning: DriverID has not been set.\n");
    }
    return m_driverID;
}

// 0x8000EB50
bool VehicleDB::SetDriverID(int value) {
    if (fn_80075760(m_flags, 5)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetDriverID() Warning: DriverID has been overwritten. Previous value (%d)\n", m_driverID);
    }
    m_driverID = value;
    MarkSet(5);
    return true;
}

// 0x8000EC18
const rmt::Vector& VehicleDB::GetTriggerBoxTopX() {
    if (!fn_80075760(m_flags, 6)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTriggerBoxTopX() Warning: TriggerBoxP1 has not been set.\n");
    }
    return m_triggerBoxP1;
}

// 0x8000EC6C
bool VehicleDB::SetTriggerBoxTopX(const rmt::Vector& value) {
    if (fn_80075760(m_flags, 6)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetTriggerBoxTopX() Warning: TriggerBoxP1 has been overwritten. Previous value\n");
    }
    m_triggerBoxP1.x = value.x;
    m_triggerBoxP1.y = value.y;
    m_triggerBoxP1.z = value.z;
    MarkSet(6);
    return true;
}

// 0x8000ED44
const rmt::Vector& VehicleDB::GetTriggerBoxP2() {
    if (!fn_80075760(m_flags, 7)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTriggerBoxP2() Warning: Value has not been set.\n");
    }
    return m_triggerBoxP2;
}

// 0x8000ED98
bool VehicleDB::SetTriggerBoxP2(const rmt::Vector& value) {
    if (fn_80075760(m_flags, 7)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetTriggerBoxP2() Warning: Value has been overwritten. Previous value\n");
    }
    m_triggerBoxP2.x = value.x;
    m_triggerBoxP2.y = value.y;
    m_triggerBoxP2.z = value.z;
    MarkSet(7);
    return true;
}

// 0x8000EE70
const rmt::Vector& VehicleDB::GetTriggerBoxP3() {
    if (!fn_80075760(m_flags, 8)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTriggerBoxP3() Warning: Value has not been set.\n");
    }
    return m_triggerBoxP3;
}

// 0x8000EEC4
bool VehicleDB::SetTriggerBoxP3(const rmt::Vector& value) {
    if (fn_80075760(m_flags, 8)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetTriggerBoxP3() Warning: Value has been overwritten. Previous value\n");
    }
    m_triggerBoxP3.x = value.x;
    m_triggerBoxP3.y = value.y;
    m_triggerBoxP3.z = value.z;
    MarkSet(8);
    return true;
}

// 0x8000EF9C
const rmt::Vector& VehicleDB::GetTriggerBoxBottomZ() {
    if (!fn_80075760(m_flags, 9)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTriggerBoxBottomZ() Warning: Value has not been set.\n");
    }
    return m_triggerBoxP4;
}

// 0x8000EFF0
bool VehicleDB::SetTriggerBoxBottomZ(const rmt::Vector& value) {
    if (fn_80075760(m_flags, 9)) {
        char buf[128];
        sprintf(buf, "VehicleDB::SetTriggerBoxBottomZ() Warning: Value has been overwritten. Previous value\n");
    }
    m_triggerBoxP4.x = value.x;
    m_triggerBoxP4.y = value.y;
    m_triggerBoxP4.z = value.z;
    MarkSet(9);
    return true;
}

// 0x8000F0C8
float VehicleDB::GetMass() {
    if (!fn_80075760(m_flags, 10)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetMass() Warning: Mass has not been set.\n");
    }
    return m_mass;
}

// 0x8000F11C
bool VehicleDB::SetMass(float value) {
    if (fn_80075760(m_flags, 10)) {
        char buf[128];
    }
    m_mass = value;
    MarkSet(10);
    return true;
}

// 0x8000F1CC
float VehicleDB::GetAcceleration() {
    if (!fn_80075760(m_flags, 11)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetAcceleration() Warning: Acceleration has not been set.\n");
    }
    return m_acceleration;
}

// 0x8000F220
bool VehicleDB::SetAcceleration(float value) {
    if (fn_80075760(m_flags, 11)) {
        char buf[128];
    }
    m_acceleration = value;
    MarkSet(11);
    return true;
}

// 0x8000F2D0
float VehicleDB::GetTopSpeed() {
    if (!fn_80075760(m_flags, 12)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTopSpeed() Warning: Top speed has not been set.\n");
    }
    return m_topSpeed;
}

// 0x8000F324
bool VehicleDB::SetTopSpeed(float value) {
    if (fn_80075760(m_flags, 12)) {
        char buf[128];
    }
    m_topSpeed = value;
    MarkSet(12);
    return true;
}

// 0x8000F3D4
float VehicleDB::GetBrake() {
    if (!fn_80075760(m_flags, 13)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetBrake() Warning: Brake has not been set.\n");
    }
    return m_brake;
}

// 0x8000F428
bool VehicleDB::SetBrake(float value) {
    if (fn_80075760(m_flags, 13)) {
        char buf[128];
    }
    m_brake = value;
    MarkSet(13);
    return true;
}

// 0x8000F4D8
float VehicleDB::GetEBrakeSpeedMaintain() {
    if (!fn_80075760(m_flags, 14)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetEBrakeSpeedMaintain() Warning: EBrakeSpeedMaintain has not been set.\n");
    }
    return m_eBrakeSpeedMaintain;
}

// 0x8000F52C
bool VehicleDB::SetEBrakeSpeedMaintain(float value) {
    if (fn_80075760(m_flags, 14)) {
        char buf[128];
    }
    m_eBrakeSpeedMaintain = value;
    MarkSet(14);
    return true;
}

// 0x8000F5DC
float VehicleDB::GetEBrakeLateralAdjust() {
    if (!fn_80075760(m_flags, 15)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetEBrakeLateralAdjust() Warning: EBrakeLateralAdjust has not been set.\n");
    }
    return m_eBrakeLateralAdjust;
}

// 0x8000F630
bool VehicleDB::SetEBrakeLateralAdjust(float value) {
    if (fn_80075760(m_flags, 15)) {
        char buf[128];
    }
    m_eBrakeLateralAdjust = value;
    MarkSet(15);
    return true;
}

// 0x8000F6E0
float VehicleDB::GetEBrakeRotateScale() {
    if (!fn_80075760(m_flags, 16)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetEBrakeRotateScale() Warning: EBrakeRotateScale has not been set.\n");
    }
    return m_eBrakeRotateScale;
}

// 0x8000F734
bool VehicleDB::SetEBrakeRotateScale(float value) {
    if (fn_80075760(m_flags, 16)) {
        char buf[128];
    }
    m_eBrakeRotateScale = value;
    MarkSet(16);
    return true;
}

// 0x8000F7E4
float VehicleDB::GetEBrakeThresholdTime() {
    if (!fn_80075760(m_flags, 17)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetEBrakeThresholdTime() Warning: EBrakeThresholdTime has not been set.\n");
    }
    return m_eBrakeThresholdTime;
}

// 0x8000F838
bool VehicleDB::SetEBrakeThresholdTime(float value) {
    if (fn_80075760(m_flags, 17)) {
        char buf[128];
    }
    m_eBrakeThresholdTime = value;
    MarkSet(17);
    return true;
}

// 0x8000F8E8
float VehicleDB::GetpeelOutBurstFudge() {
    if (!fn_80075760(m_flags, 18)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetpeelOutBurstFudge() Warning: peelOutBurstFudge has not been set.\n");
    }
    return m_peelOutBurstFudge;
}

// 0x8000F93C
bool VehicleDB::SetpeelOutBurstFudge(float value) {
    if (fn_80075760(m_flags, 18)) {
        char buf[128];
    }
    m_peelOutBurstFudge = value;
    MarkSet(18);
    return true;
}

// 0x8000F9EC
float VehicleDB::GetafterDriftBoostTime() {
    if (!fn_80075760(m_flags, 19)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetafterDriftBoostTime() Warning: afterDriftBoostTime has not been set.\n");
    }
    return m_afterDriftBoostTime;
}

// 0x8000FA40
bool VehicleDB::SetafterDriftBoostTime(float value) {
    if (fn_80075760(m_flags, 19)) {
        char buf[128];
    }
    m_afterDriftBoostTime = value;
    MarkSet(19);
    return true;
}

// 0x8000FAF0
float VehicleDB::GetafterDriftBoostScale() {
    if (!fn_80075760(m_flags, 20)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetafterDriftBoostScale() Warning: afterDriftBoostScale has not been set.\n");
    }
    return m_afterDriftBoostScale;
}

// 0x8000FB44
bool VehicleDB::SetafterDriftBoostScale(float value) {
    if (fn_80075760(m_flags, 20)) {
        char buf[128];
    }
    m_afterDriftBoostScale = value;
    MarkSet(20);
    return true;
}

// 0x8000FBF4
float VehicleDB::GetlurchTorqueScale() {
    if (!fn_80075760(m_flags, 21)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetlurchTorqueScale() Warning: lurchTorqueScale has not been set.\n");
    }
    return m_lurchTorqueScale;
}

// 0x8000FC48
bool VehicleDB::SetlurchTorqueScale(float value) {
    if (fn_80075760(m_flags, 21)) {
        char buf[128];
    }
    m_lurchTorqueScale = value;
    MarkSet(21);
    return true;
}

// 0x8000FCF8
float VehicleDB::GetTurnForceScale() {
    if (!fn_80075760(m_flags, 22)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTurnForceScale() Warning: TurnForceScale has not been set.\n");
    }
    return m_turnForceScale;
}

// 0x8000FD4C
bool VehicleDB::SetTurnForceScale(float value) {
    if (fn_80075760(m_flags, 22)) {
        char buf[128];
    }
    m_turnForceScale = value;
    MarkSet(22);
    return true;
}

// 0x8000FDFC
float VehicleDB::GetLowSpeedTurnForceScale() {
    if (!fn_80075760(m_flags, 23)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetLowSpeedTurnForceScale() Warning: lowSpeedTurnForceScale has not been set.\n");
    }
    return m_lowSpeedTurnForceScale;
}

// 0x8000FE50
bool VehicleDB::SetLowSpeedTurnForceScale(float value) {
    if (fn_80075760(m_flags, 23)) {
        char buf[128];
    }
    m_lowSpeedTurnForceScale = value;
    MarkSet(23);
    return true;
}

// 0x8000FF00
float VehicleDB::GetturnForceSpeedThreshold() {
    if (!fn_80075760(m_flags, 24)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetturnForceSpeedThreshold() Warning: turnForceSpeedThreshold has not been set.\n");
    }
    return m_turnForceSpeedThreshold;
}

// 0x8000FF54
bool VehicleDB::SetturnForceSpeedThreshold(float value) {
    if (fn_80075760(m_flags, 24)) {
        char buf[128];
    }
    m_turnForceSpeedThreshold = value;
    MarkSet(24);
    return true;
}

// 0x80010004
float VehicleDB::GetCMOffsetX() {
    if (!fn_80075760(m_flags, 25)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetCMOffsetX Warning: cmOffsetX has not been set.\n");
    }
    return m_cmOffsetX;
}

// 0x80010058
bool VehicleDB::SetCMOffsetX(float value) {
    if (fn_80075760(m_flags, 25)) {
        char buf[128];
    }
    m_cmOffsetX = value;
    MarkSet(25);
    return true;
}

// 0x80010108
float VehicleDB::GetCMOffsetY() {
    if (!fn_80075760(m_flags, 26)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetCMOffsetY Warning: cmOffsetY has not been set.\n");
    }
    return m_cmOffsetY;
}

// 0x8001015C
bool VehicleDB::SetCMOffsetY(float value) {
    if (fn_80075760(m_flags, 26)) {
        char buf[128];
    }
    m_cmOffsetY = value;
    MarkSet(26);
    return true;
}

// 0x8001020C
float VehicleDB::GetCMOffsetZ() {
    if (!fn_80075760(m_flags, 27)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetCMOffsetZ Warning: cmOffsetZ has not been set.\n");
    }
    return m_cmOffsetZ;
}

// 0x80010260
bool VehicleDB::SetCMOffsetZ(float value) {
    if (fn_80075760(m_flags, 27)) {
        char buf[128];
    }
    m_cmOffsetZ = value;
    MarkSet(27);
    return true;
}

// 0x80010310
float VehicleDB::GetLocomotionFrictionCoeff() {
    if (!fn_80075760(m_flags, 28)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetLocomotionFrictionCoeff Warning: locomotionFrictionCoeff has not been set.\n");
    }
    return m_locomotionFrictionCoeff;
}

// 0x80010364
bool VehicleDB::SetLocomotionFrictionCoeff(float value) {
    if (fn_80075760(m_flags, 28)) {
        char buf[128];
    }
    m_locomotionFrictionCoeff = value;
    MarkSet(28);
    return true;
}

// 0x80010414
float VehicleDB::GetTireTransverseFrictionCoeff() {
    if (!fn_80075760(m_flags, 29)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTireTransverseFrictionCoeff Warning: tireTransverseFrictionCoeff has not been set.\n");
    }
    return m_tireTransverseFrictionCoeff;
}

// 0x80010468
bool VehicleDB::SetTireTransverseFrictionCoeff(float value) {
    if (fn_80075760(m_flags, 29)) {
        char buf[128];
    }
    m_tireTransverseFrictionCoeff = value;
    MarkSet(29);
    return true;
}

// 0x80010518
float VehicleDB::GetTireForceMaxCoeff() {
    if (!fn_80075760(m_flags, 30)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetTireForceMaxCoeff Warning: tireForceMaxCoeff has not been set.\n");
    }
    return m_tireForceMaxCoeff;
}

// 0x8001056C
bool VehicleDB::SetTireForceMaxCoeff(float value) {
    if (fn_80075760(m_flags, 30)) {
        char buf[128];
    }
    m_tireForceMaxCoeff = value;
    MarkSet(30);
    return true;
}

// 0x8001061C
float VehicleDB::GetKScale() {
    if (!fn_80075760(m_flags, 31)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetKScale Warning: kScale has not been set.\n");
    }
    return m_kScale;
}

// 0x80010670
bool VehicleDB::SetKScale(float value) {
    if (fn_80075760(m_flags, 31)) {
        char buf[128];
    }
    m_kScale = value;
    MarkSet(31);
    return true;
}

// 0x80010720
float VehicleDB::GetCScale() {
    if (!fn_80075760(m_flags, 32)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetCScale Warning: cScale has not been set.\n");
    }
    return m_cScale;
}

// 0x80010774
bool VehicleDB::SetCScale(float value) {
    if (fn_80075760(m_flags, 32)) {
        char buf[128];
    }
    m_cScale = value;
    MarkSet(32);
    return true;
}

// 0x80010824
float VehicleDB::GetLimitScale() {
    if (!fn_80075760(m_flags, 33)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetLimitScale Warning: limitScale has not been set.\n");
    }
    return m_limitScale;
}

// 0x80010878
bool VehicleDB::SetLimitScale(float value) {
    if (fn_80075760(m_flags, 33)) {
        char buf[128];
    }
    m_limitScale = value;
    MarkSet(33);
    return true;
}

// 0x80010928
float VehicleDB::GetSuspensionYAdjust() {
    if (!fn_80075760(m_flags, 34)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetSuspensionYAdjust Warning: suspensionYAdjust has not been set.\n");
    }
    return m_suspensionYAdjust;
}

// 0x8001097C
bool VehicleDB::SetSuspensionYAdjust(float value) {
    if (fn_80075760(m_flags, 34)) {
        char buf[128];
    }
    m_suspensionYAdjust = value;
    MarkSet(34);
    return true;
}

// 0x80010A2C
float VehicleDB::GetwheelTrackScaleFront() {
    if (!fn_80075760(m_flags, 35)) {
        char buf[128];
        sprintf(buf, "VehicleDB::GetwheelTrackScaleFront Warning: wheelTrackScaleFront has not been set.\n");
    }
    return m_wheelTrackScaleFront;
}

// 0x80010A80
bool VehicleDB::SetwheelTrackScaleFront(float value) {
    if (fn_80075760(m_flags, 35)) {
        char buf[128];
    }
    m_wheelTrackScaleFront = value;
    MarkSet(35);
    return true;
}

// GetID()/GetName() have no code in the DOL, so in-order annotation pairing is off by two from
// SetID() on; map those functions explicitly.
// @rename 0x8000E5F8 SetID__9VehicleDBFi
// @rename 0x8000E6C0 SetName__9VehicleDBFPCc
// @rename 0x8000E790 GetSoundsFilename__9VehicleDBFv
// @rename 0x8000E7E4 SetSoundsFilename__9VehicleDBFPCc
// @rename 0x8000E8B4 GetSoundConfigFilename__9VehicleDBFv
// @rename 0x8000E908 SetSoundConfigFilename__9VehicleDBFPCc
// @rename 0x8000E9D8 GetMeshName__9VehicleDBFv
// @rename 0x8000EA2C SetMeshName__9VehicleDBFPCc
// @rename 0x8000EAFC GetDriverID__9VehicleDBFv
// @rename 0x8000EB50 SetDriverID__9VehicleDBFi
// @rename 0x8000EC18 GetTriggerBoxTopX__9VehicleDBFv
// @rename 0x8000EC6C SetTriggerBoxTopX__9VehicleDBFRCQ23rmt6Vector
// @rename 0x8000ED44 GetTriggerBoxP2__9VehicleDBFv
// @rename 0x8000ED98 SetTriggerBoxP2__9VehicleDBFRCQ23rmt6Vector
// @rename 0x8000EE70 GetTriggerBoxP3__9VehicleDBFv
// @rename 0x8000EEC4 SetTriggerBoxP3__9VehicleDBFRCQ23rmt6Vector
// @rename 0x8000EF9C GetTriggerBoxBottomZ__9VehicleDBFv
// @rename 0x8000EFF0 SetTriggerBoxBottomZ__9VehicleDBFRCQ23rmt6Vector
// @rename 0x8000F0C8 GetMass__9VehicleDBFv
// @rename 0x8000F11C SetMass__9VehicleDBFf
// @rename 0x8000F1CC GetAcceleration__9VehicleDBFv
// @rename 0x8000F220 SetAcceleration__9VehicleDBFf
// @rename 0x8000F2D0 GetTopSpeed__9VehicleDBFv
// @rename 0x8000F324 SetTopSpeed__9VehicleDBFf
// @rename 0x8000F3D4 GetBrake__9VehicleDBFv
// @rename 0x8000F428 SetBrake__9VehicleDBFf
// @rename 0x8000F4D8 GetEBrakeSpeedMaintain__9VehicleDBFv
// @rename 0x8000F52C SetEBrakeSpeedMaintain__9VehicleDBFf
// @rename 0x8000F5DC GetEBrakeLateralAdjust__9VehicleDBFv
// @rename 0x8000F630 SetEBrakeLateralAdjust__9VehicleDBFf
// @rename 0x8000F6E0 GetEBrakeRotateScale__9VehicleDBFv
// @rename 0x8000F734 SetEBrakeRotateScale__9VehicleDBFf
// @rename 0x8000F7E4 GetEBrakeThresholdTime__9VehicleDBFv
// @rename 0x8000F838 SetEBrakeThresholdTime__9VehicleDBFf
// @rename 0x8000F8E8 GetpeelOutBurstFudge__9VehicleDBFv
// @rename 0x8000F93C SetpeelOutBurstFudge__9VehicleDBFf
// @rename 0x8000F9EC GetafterDriftBoostTime__9VehicleDBFv
// @rename 0x8000FA40 SetafterDriftBoostTime__9VehicleDBFf
// @rename 0x8000FAF0 GetafterDriftBoostScale__9VehicleDBFv
// @rename 0x8000FB44 SetafterDriftBoostScale__9VehicleDBFf
// @rename 0x8000FBF4 GetlurchTorqueScale__9VehicleDBFv
// @rename 0x8000FC48 SetlurchTorqueScale__9VehicleDBFf
// @rename 0x8000FCF8 GetTurnForceScale__9VehicleDBFv
// @rename 0x8000FD4C SetTurnForceScale__9VehicleDBFf
// @rename 0x8000FDFC GetLowSpeedTurnForceScale__9VehicleDBFv
// @rename 0x8000FE50 SetLowSpeedTurnForceScale__9VehicleDBFf
// @rename 0x8000FF00 GetturnForceSpeedThreshold__9VehicleDBFv
// @rename 0x8000FF54 SetturnForceSpeedThreshold__9VehicleDBFf
// @rename 0x80010004 GetCMOffsetX__9VehicleDBFv
// @rename 0x80010058 SetCMOffsetX__9VehicleDBFf
// @rename 0x80010108 GetCMOffsetY__9VehicleDBFv
// @rename 0x8001015C SetCMOffsetY__9VehicleDBFf
// @rename 0x8001020C GetCMOffsetZ__9VehicleDBFv
// @rename 0x80010260 SetCMOffsetZ__9VehicleDBFf
// @rename 0x80010310 GetLocomotionFrictionCoeff__9VehicleDBFv
// @rename 0x80010364 SetLocomotionFrictionCoeff__9VehicleDBFf
// @rename 0x80010414 GetTireTransverseFrictionCoeff__9VehicleDBFv
// @rename 0x80010468 SetTireTransverseFrictionCoeff__9VehicleDBFf
// @rename 0x80010518 GetTireForceMaxCoeff__9VehicleDBFv
// @rename 0x8001056C SetTireForceMaxCoeff__9VehicleDBFf
// @rename 0x8001061C GetKScale__9VehicleDBFv
// @rename 0x80010670 SetKScale__9VehicleDBFf
// @rename 0x80010720 GetCScale__9VehicleDBFv
// @rename 0x80010774 SetCScale__9VehicleDBFf
// @rename 0x80010824 GetLimitScale__9VehicleDBFv
// @rename 0x80010878 SetLimitScale__9VehicleDBFf
// @rename 0x80010928 GetSuspensionYAdjust__9VehicleDBFv
// @rename 0x8001097C SetSuspensionYAdjust__9VehicleDBFf
// @rename 0x80010A2C GetwheelTrackScaleFront__9VehicleDBFv
// @rename 0x80010A80 SetwheelTrackScaleFront__9VehicleDBFf
// @rename 0x80010B30 __sinit_VehicleDB_cpp
