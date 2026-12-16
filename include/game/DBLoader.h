#ifndef GAME_DBLOADER_H
#define GAME_DBLOADER_H

#include "game/VehicleDB.h"

#include "game/Task.h"

// TODO(header): CharacterDB (size 0x54)
class CharacterDB {
public:
    CharacterDB();
    virtual ~CharacterDB();

    unsigned char m_pad4[0x50]; // 0x4
};

// size 0x128
class DBLoader : public Task {
public:
    DBLoader();
    virtual ~DBLoader();
    void fn_8000AA5C();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y, unsigned int state, int userData) {}
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int newState, unsigned int oldState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int newState, unsigned int oldState, int userData);
    virtual const char* GetName() { return "DB Loader"; }

    void PrintDatabases();
    void LoadVehicleDB(int pos, const char* file);
    void ReloadVehicleDB(int pos);
    void FreeVehicles();
    const char* fn_8000B33C(int index);
    VehicleDB* GetVehiclePtr(int pos);
    void LoadCharacterDB(const char* file);
    void FreeCharacters();
    bool fn_8000B4BC();
    CharacterDB* GetCharacterDBPtr(int pos);
    void SetCurrentCharacterDBPosition(int pos);
    bool fn_8000B5C8(int id);
    int GetCurrentVehicleDBPosition() { return m_currentVehicle; }

    void* m_console;                 // 0x4
    char m_vehicleFiles[4][25];      // 0x8
    VehicleDB* m_vehicles[4];        // 0x6C
    int m_currentVehicle;            // 0x7C
    char m_characterFile[0x1C];      // 0x80
    CharacterDB* m_characters[34];   // 0x9C
    int m_currentCharacter;          // 0x124
};

// The global DBLoader instance (.bss).
extern "C" DBLoader lbl_8026A5A4;

// "vehicle_*" debug-console callbacks (registered by DBLoader::fn_8000AA5C, defined in the
// next TU, src/game/DBLoader_3.cpp). The console's argument signature is in the comment.
void fn_8000B724(int);                  // vehicle_begin "i"
void fn_8000B79C(int);                  // vehicle_end "i"
void fn_8000B7F8(int);                  // vehicle_id "i"
void fn_8000B858(const char*);          // vehicle_name "s"
void fn_8000B8B8(const char*);          // vehicle_sounds "s"
void fn_8000B918(const char*);          // vehicle_soundcfg "s"
void fn_8000B978(const char*);          // vehicle_mesh "s"
void fn_8000B9D8(int);                  // vehicle_driverid "i"
void fn_8000BA38(float, float, float);  // vehicle_triggerBoxP1 "fff"
void fn_8000BAB8(float, float, float);  // vehicle_triggerBoxP2 "fff"
void fn_8000BB38(float, float, float);  // vehicle_triggerBoxP3 "fff"
void fn_8000BBB8(float, float, float);  // vehicle_triggerBoxP4 "fff"
void fn_8000BC38(float);                // vehicle_mass "f"
void fn_8000BC94(float);                // vehicle_acceleration "f"
void fn_8000BCF0(float);                // vehicle_topSpeed "f"
void fn_8000BD4C(float);                // vehicle_brake "f"
void fn_8000BDA8(float);                // vehicle_EBrakeSpeedMaintain "f"
void fn_8000BE04(float);                // vehicle_EBrakeLateralAdjust "f"
void fn_8000BE60(float);                // vehicle_EBrakeRotateScale "f"
void fn_8000BEBC(float);                // vehicle_EBrakeThresholdTime "f"
void fn_8000BF18(float);                // vehicle_peelOutBurstFudge "f"
void fn_8000BF74(float);                // vehicle_afterDriftBoostTime "f"
void fn_8000BFD0(float);                // vehicle_afterDriftBoostScale "f"
void fn_8000C02C(float);                // vehicle_lurchTorqueScale "f"
void fn_8000C088(float);                // vehicle_turnForceScale "f"
void fn_8000C0E4(float);                // vehicle_lowSpeedTurnForceScale "f"
void fn_8000C140(float);                // vehicle_turnForceSpeedThreshold "f"
void fn_8000C19C(float);                // vehicle_cmOffsetX "f"
void fn_8000C1F8(float);                // vehicle_cmOffsetY "f"
void fn_8000C254(float);                // vehicle_cmOffsetZ "f"
void fn_8000C2B0(float);                // vehicle_locomotionFrictionCoeff "f"
void fn_8000C30C(float);                // vehicle_tireTransverseFrictionCoeff "f"
void fn_8000C368(float);                // vehicle_tireForceMaxCoeff "f"
void fn_8000C3C4(float);                // vehicle_kScale "f"
void fn_8000C420(float);                // vehicle_cScale "f"
void fn_8000C47C(float);                // vehicle_limitScale "f"
void fn_8000C4D8(float);                // vehicle_suspensionYAdjust "f"
void fn_8000C534(float);                // vehicle_wheelTrackScaleFront "f"

#endif
