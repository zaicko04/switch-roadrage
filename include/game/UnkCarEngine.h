#ifndef GAME_UNKCARENGINE_H
#define GAME_UNKCARENGINE_H

// The UnkCarEngine TU: .text 0x800757E0-0x80076E80, .data 0x8020FE58-0x8020FFE0 (the default
// gear / speed / rpm tables and the "car_*" console variable names), .sdata 0x802A24E0-0x802A2518,
// .sdata2 0x802AA3F0-0x802AA478. No RTTI, so the real class name is unknown.
// A car's simulated engine and gearbox: rpm, gears, automatic shifting, the per-vehicle
// "<vehicle>.cfg" tuning loaded through the console, and the engine's sound render task and
// controller mapping.

class CCarEngineSoundRender;
class CCarEngineController;
struct UnkCarPlayer;
class UnkCarEngine;

extern "C" char* fn_800757E0(const char* str); // copies a string into a new[] buffer
extern "C" void fn_80075830(char* str);        // delete[]s such a copy

// Parses the console-registered tables into the engine (allocated by UnkCarEngine, size 4).
class UnkCarEngineConfig {
public:
    UnkCarEngineConfig(UnkCarEngine* engine) { m_engine = engine; }

    bool SetGearCount(int count);              // 0x80075F58
    bool SetGearRatios(const char* str);       // 0x80076018
    bool SetKPHToRPMRatios(const char* str);   // 0x8007606C
    bool SetRPMTable(const char* str);         // 0x80076124

    UnkCarEngine* m_engine; // 0x0
};

// size 0x120
class UnkCarEngine {
public:
    UnkCarEngine(UnkCarPlayer* player);
    ~UnkCarEngine();
    void Reset(bool full);                     // 0x80075D68
    void RegisterConfig(void* console);        // 0x80075E50
    void Start();                              // 0x80076298
    void SetGear(int gear);                    // 0x800762F4
    void AutoShift();                          // 0x800763A4
    float fn_80076648(int rpm);
    float GetGearRatio() { float r = m_gearRatios[m_gear]; return r; }
    float GetTorque() { float r = fn_80076648(m_rpm); return r; }
    void UpdateRPM(float dt);                  // 0x80076778
    void fn_800768B0(float dt);
    void fn_80076A88(bool on);
    void Update(float dt);                     // 0x80076AC0
    void fn_80076C9C();
    void fn_80076CB0();
    void fn_80076CC0();
    void fn_80076CD0();
    void fn_80076CE8();
    void fn_80076D24(float dt);
    UnkCarPlayer* GetPlayer();                 // 0x80076E3C

    bool IsShifting() { return m_shiftTimer > 0.0f && m_targetGear != m_gear; }
    bool IsAutomatic() { return m_unkFC ? true : false; }
    void SetGearRatio(int i, float v) {
        if (i < m_gearCount && m_gearRatios != 0) {
            m_gearRatios[i] = v;
        }
    }
    void SetKPHToRPMRatio(int i, float v) {
        if (i < m_gearCount && m_kphToRpm != 0) {
            m_kphToRpm[i] = v;
        }
    }
    void ClearUnkF5() {
        m_unkF5 = 0;
        m_unkF8 = 0.0f;
    }

    int m_unk0;                          // 0x0
    UnkCarEngineConfig* m_config;        // 0x4
    CCarEngineSoundRender* m_soundRender; // 0x8
    int m_flowId;                        // 0xC
    CCarEngineController* m_controller;  // 0x10 (players 0/1 only)
    bool m_unk14;                        // 0x14
    UnkCarPlayer* m_player;              // 0x18
    float m_unk1C;                       // 0x1C
    float m_unk20;                       // 0x20
    float m_unk24;                       // 0x24
    float m_unk28;                       // 0x28
    float m_unk2C;                       // 0x2C
    float m_unk30;                       // 0x30
    int m_unk34;                         // 0x34
    int m_unk38;                         // 0x38
    float m_unk3C;                       // 0x3C
    float m_unk40;                       // 0x40
    float m_unk44;                       // 0x44
    float m_unk48;                       // 0x48
    float m_unk4C;                       // 0x4C
    int m_unk50;                         // 0x50
    float m_unk54;                       // 0x54
    float m_unk58;                       // 0x58
    float m_unk5C;                       // 0x5C
    float m_unk60;                       // 0x60
    int m_upShiftPoint;                  // 0x64 car_UpShiftPoint
    int m_downShiftPoint;                // 0x68 car_DownShiftPoint
    int m_rpmRedLine;                    // 0x6C car_RPMRedLine
    int m_idleRpm;                       // 0x70 car_IdleRPM
    float m_unk74;                       // 0x74
    float m_rpmSpinDown;                 // 0x78 car_RPMSpinDownPerSec
    float m_rpmSpinDownAirNoGas;         // 0x7C car_RPMSpinDownPerSecAirNoGas
    float m_rpmSpinDownAirGas;           // 0x80 car_RPMSpinDownPerSecAirGas
    float m_shiftTime;                   // 0x84 car_ShiftTimeInSeconds
    float m_unk88;                       // 0x88
    float m_unk8C;                       // 0x8C
    float m_unk90;                       // 0x90
    float m_unk94;                       // 0x94
    float m_unk98;                       // 0x98
    float m_unk9C;                       // 0x9C
    float m_unkA0;                       // 0xA0
    float m_unkA4;                       // 0xA4
    float m_unkA8;                       // 0xA8
    float m_unkAC;                       // 0xAC
    int m_gearCount;                     // 0xB0
    int m_gear;                          // 0xB4
    int m_targetGear;                    // 0xB8
    float m_shiftTimer;                  // 0xBC
    bool m_started;                      // 0xC0
    float m_unkC4;                       // 0xC4
    float m_unkC8;                       // 0xC8
    float m_unkCC;                       // 0xCC
    int m_rpm;                           // 0xD0
    float m_unkD4;                       // 0xD4
    float m_unkD8;                       // 0xD8
    int m_unkDC;                         // 0xDC
    float m_unkE0;                       // 0xE0
    float m_unkE4;                       // 0xE4
    int m_unkE8;                         // 0xE8
    float m_unkEC;                       // 0xEC
    float m_unkF0;                       // 0xF0
    bool m_unkF4;                        // 0xF4
    unsigned char m_unkF5;               // 0xF5
    float m_unkF8;                       // 0xF8
    int m_unkFC;                         // 0xFC
    float m_unk100;                      // 0x100
    float m_unk104;                      // 0x104
    float* m_gearRatios;                 // 0x108
    float* m_kphToRpm;                   // 0x10C
    float* m_rpmTable;                   // 0x110 (kph, rpm) pairs
    int m_rpmTableCount;                 // 0x114
    float m_unk118;                      // 0x118
    bool m_unk11C;                       // 0x11C
};

#endif
