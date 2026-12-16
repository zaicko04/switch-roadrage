// The DBLoader "vehicle_*" console-callback TU: .text 0x8000B724-0x8000C5CC (its __sinit is
// unk_8000C590.cpp), .data 0x80203FF8-0x80204650.
// UNIT-NOTE: this provisional unit starts with three weak functions of the DBLoader TU
// (0x8000B710 OnUpdate__8DBLoaderFP10FlowServeriUiUiUii, 0x8000B714 OnUpdate2__8DBLoaderFP10FlowServeriUiUiUiUii,
// 0x8000B718 GetName__8DBLoaderFv: DBLoader's in-class vtable inlines, emitted after
// DBLoader.cpp's __sinit); the real boundary is 0x8000B724. This file is only the callback TU, so
// those three show as missing here (they match 100% when DBLoader.cpp is compiled with them in
// range). unk_8000C590.cpp (the __sinit) includes this file.
#include "game/DBLoader.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* s, const char* format, ...);

// Header-level statics seen in many game TUs (each TU's __sinit initialises its own copy).
struct HeaderStaticInt {
    HeaderStaticInt() : m_value(-1) {}
    int m_value;
};
static rmt::Vector s_headerUp(0.0f, 1.0f, 0.0f);
static HeaderStaticInt s_headerInt;
static rmt::Vector s_headerVec1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_headerVec2(0.0f, 0.0f, 0.0f);

// 0x8000B724
void fn_8000B724(int) {
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    char buf[128];
    if (lbl_8026A5A4.GetVehiclePtr(pos)->IsComplete()) {
        sprintf(buf, "Overwriting existing Vehicle in position (%d).\n", pos);
    } else {
        sprintf(buf, "Writing new vehicle in position (%d).\n", pos);
    }
}

// 0x8000B79C
void fn_8000B79C(int) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    if (!lbl_8026A5A4.GetVehiclePtr(pos)->IsComplete()) {
        sprintf(buf, "Error closing vehicle database. Vehicle (%d) is incomplete.\n", pos);
    }
}

// 0x8000B7F8
void fn_8000B7F8(int value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetID(value)) {
        sprintf(buf, "ERROR: Could not update ID\n");
    }
}

// 0x8000B858
void fn_8000B858(const char* value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetName(value)) {
        sprintf(buf, "ERROR: Could not update Name\n");
    }
}

// 0x8000B8B8
void fn_8000B8B8(const char* value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetSoundsFilename(value)) {
        sprintf(buf, "ERROR: Could not update Sounds Filename\n");
    }
}

// 0x8000B918
void fn_8000B918(const char* value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetSoundConfigFilename(value)) {
        sprintf(buf, "ERROR: Could not update Sound Config Filename\n");
    }
}

// 0x8000B978
void fn_8000B978(const char* value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetMeshName(value)) {
        sprintf(buf, "ERROR: Could not update Mesh Name\n");
    }
}

// 0x8000B9D8
void fn_8000B9D8(int value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetDriverID(value)) {
        sprintf(buf, "ERROR: Could not update DriverID\n");
    }
}

// 0x8000BA38
void fn_8000BA38(float x, float y, float z) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    rmt::Vector v(x, y, z);
    if (!db->SetTriggerBoxTopX(v)) {
        sprintf(buf, "ERROR: Could not update TriggerBox TopX\n");
    }
}

// 0x8000BAB8
void fn_8000BAB8(float x, float y, float z) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    rmt::Vector v(x, y, z);
    if (!db->SetTriggerBoxP2(v)) {
        sprintf(buf, "ERROR: Could not update TriggerBox TopZ\n");
    }
}

// 0x8000BB38
void fn_8000BB38(float x, float y, float z) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    rmt::Vector v(x, y, z);
    if (!db->SetTriggerBoxP3(v)) {
        sprintf(buf, "ERROR: Could not update TriggerBox BottomX\n");
    }
}

// 0x8000BBB8
void fn_8000BBB8(float x, float y, float z) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    rmt::Vector v(x, y, z);
    if (!db->SetTriggerBoxBottomZ(v)) {
        sprintf(buf, "ERROR: Could not update TriggerBox BottomZ\n");
    }
}

// 0x8000BC38
void fn_8000BC38(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetMass(value)) {
        sprintf(buf, "ERROR: Could not update Mass\n");
    }
}

// 0x8000BC94
void fn_8000BC94(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetAcceleration(value)) {
        sprintf(buf, "ERROR: Could not update Acceleration\n");
    }
}

// 0x8000BCF0
void fn_8000BCF0(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetTopSpeed(value)) {
        sprintf(buf, "ERROR: Could not update Top Speed\n");
    }
}

// 0x8000BD4C
void fn_8000BD4C(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetBrake(value)) {
        sprintf(buf, "ERROR: Could not update Braking\n");
    }
}

// 0x8000BDA8
void fn_8000BDA8(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetEBrakeSpeedMaintain(value)) {
        sprintf(buf, "ERROR: Could not update EBrakeSpeedMaintain\n");
    }
}

// 0x8000BE04
void fn_8000BE04(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetEBrakeLateralAdjust(value)) {
        sprintf(buf, "ERROR: Could not update EBrakeLateralAdjust\n");
    }
}

// 0x8000BE60
void fn_8000BE60(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetEBrakeRotateScale(value)) {
        sprintf(buf, "ERROR: Could not update EBrakeRotateScale\n");
    }
}

// 0x8000BEBC
void fn_8000BEBC(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetEBrakeThresholdTime(value)) {
        sprintf(buf, "ERROR: Could not update EBrakeThresholdTime\n");
    }
}

// 0x8000BF18
void fn_8000BF18(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetpeelOutBurstFudge(value)) {
        sprintf(buf, "ERROR: Could not update EBrakeThresholdTime\n");
    }
}

// 0x8000BF74
void fn_8000BF74(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetafterDriftBoostTime(value)) {
        sprintf(buf, "ERROR: Could not update afterDriftBoostTime\n");
    }
}

// 0x8000BFD0
void fn_8000BFD0(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetafterDriftBoostScale(value)) {
        sprintf(buf, "ERROR: Could not update afterDriftBoostScale\n");
    }
}

// 0x8000C02C
void fn_8000C02C(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetlurchTorqueScale(value)) {
        sprintf(buf, "ERROR: Could not update lurchTorqueScale\n");
    }
}

// 0x8000C088
void fn_8000C088(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetTurnForceScale(value)) {
        sprintf(buf, "ERROR: Could not update Turn Force Scale\n");
    }
}

// 0x8000C0E4
void fn_8000C0E4(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetLowSpeedTurnForceScale(value)) {
        sprintf(buf, "ERROR: Could not update Low Speed Turn Force Scale\n");
    }
}

// 0x8000C140
void fn_8000C140(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetturnForceSpeedThreshold(value)) {
        sprintf(buf, "ERROR: Could not update Turn Force Speed Threshold\n");
    }
}

// 0x8000C19C
void fn_8000C19C(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetCMOffsetX(value)) {
        sprintf(buf, "ERROR: Could not update cmOffsetX\n");
    }
}

// 0x8000C1F8
void fn_8000C1F8(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetCMOffsetY(value)) {
        sprintf(buf, "ERROR: Could not update cmOffsetY\n");
    }
}

// 0x8000C254
void fn_8000C254(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetCMOffsetZ(value)) {
        sprintf(buf, "ERROR: Could not update cmOffsetZ\n");
    }
}

// 0x8000C2B0
void fn_8000C2B0(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetLocomotionFrictionCoeff(value)) {
        sprintf(buf, "ERROR: Could not update locomotionFrictionCoeff\n");
    }
}

// 0x8000C30C
void fn_8000C30C(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetTireTransverseFrictionCoeff(value)) {
        sprintf(buf, "ERROR: Could not update tireTransverseFrictionCoeff\n");
    }
}

// 0x8000C368
void fn_8000C368(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetTireForceMaxCoeff(value)) {
        sprintf(buf, "ERROR: Could not update tireForceMaxCoeff\n");
    }
}

// 0x8000C3C4
void fn_8000C3C4(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetKScale(value)) {
        sprintf(buf, "ERROR: Could not update kScale\n");
    }
}

// 0x8000C420
void fn_8000C420(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetCScale(value)) {
        sprintf(buf, "ERROR: Could not update cScale\n");
    }
}

// 0x8000C47C
void fn_8000C47C(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetLimitScale(value)) {
        sprintf(buf, "ERROR: Could not update limitScale\n");
    }
}

// 0x8000C4D8
void fn_8000C4D8(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetSuspensionYAdjust(value)) {
        sprintf(buf, "ERROR: Could not update suspensionYAdjust\n");
    }
}

// 0x8000C534
void fn_8000C534(float value) {
    char buf[128];
    int pos = lbl_8026A5A4.GetCurrentVehicleDBPosition();
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(pos);
    if (!db->SetwheelTrackScaleFront(value)) {
        sprintf(buf, "ERROR: Could not update wheelTrackScaleFront\n");
    }
}

// Weak functions of the DBLoader TU in this provisional range (verified 100% / 100% ignoring
// reloc names when compiled together with DBLoader.cpp):

// (merged from game/unk_8000C590.cpp)
// @rename 0x8000C590 __sinit_DBLoader_3_cpp
