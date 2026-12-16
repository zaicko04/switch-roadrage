// The UnkCarEngine TU: .text 0x800757E0-0x80076E80, .data 0x8020FE58-0x8020FFE0,
// .sdata 0x802A24E0-0x802A2518, .sdata2 0x802AA3F0-0x802AA478.
#include "game/UnkCarEngine.h"
#include "game/FlowServer.h"
#include "game/GameLoopInfo.h"
#include "game/EventListener.h"
#include "game/VehicleDB.h"

extern "C" unsigned int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strtok(char* s, const char* delims);
extern "C" void* memset(void* dst, int c, unsigned int n);
extern "C" int sprintf(char* s, const char* format, ...);
extern "C" int fn_800FF970(const char* s, const char* format, ...); // sscanf

// TODO(header): CCarEngineSoundRender (include/game/CCarEngineSoundRender.h pulls in Task /
// GlobalSound stand-ins); only the constructor and the virtual destructor are used here.
class CCarEngineSoundRender : public FlowClient {
public:
    CCarEngineSoundRender(UnkCarEngine* car);
    virtual ~CCarEngineSoundRender();

    unsigned char m_pad4[0x34 - 0x4];
};
// end TODO(header)

// TODO(header): CCarEngineController (include/game/CCarEngineController.h pulls in CMappable's
// CUserController stand-in); only the constructor, the destructor and vtable slot 0x30 are used.
class CCarEngineController {
public:
    CCarEngineController(UnkCarEngine* engine);
    virtual ~CCarEngineController();
#ifndef PORT // CodeWarrior's embedded secondary vtable groups (not in GCC's layout)
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
#endif
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
#ifdef PORT
    // CCarEngineController.h declares fn_80006E84(int) as a new virtual (it does not override
    // CMappable's parameterless one), so GCC places it after CMappable's fn_80006E84/88/8C slots
    virtual void port_slot_CMappable_fn_80006E84();
    virtual void port_slot_CMappable_fn_80006E88();
    virtual void port_slot_CMappable_fn_80006E8C();
#endif
    virtual void fn_80006E84(int mappingIndex); // 0x30: selects one of the two button layouts

    unsigned char m_pad4[0x40 - 0x4];
};
// end TODO(header)

// TODO(header): CGameControllerSystem (include/game/CGameControllerSystem.h has its own
// CUserController stand-in that clashes with CMappable.h's)
class CGameControllerSystem {
public:
    void fn_80005E50(unsigned int index);
    void fn_80005F68(unsigned int index, int x);
    void fn_80005FA8(unsigned int index, void* mapper);
    void fn_80005FF0(unsigned int index, void* mapper);

    unsigned char m_pad0[0x50];
};
extern "C" CGameControllerSystem lbl_8026A11C;
// end TODO(header)

// TODO(header): DBLoader (include/game/DBLoader.h carries a Task stand-in)
class DBLoader {
public:
    VehicleDB* GetVehiclePtr(int pos);
    unsigned char m_pad0[0x20];
};
extern "C" DBLoader lbl_8026A5A4;
// end TODO(header)

// TODO(header): TripManager (lbl_8026A434)
struct UnkTripManager {
    unsigned char m_pad0[0x18];
    int m_unk18; // 0x18
};
extern "C" UnkTripManager lbl_8026A434;
// end TODO(header)

// TODO(header): the car (player) object the engine belongs to (class at 0x800B....)
struct UnkCarWheelState {
    unsigned char m_pad0[0x4];
    bool m_unk4; // 0x4
};
struct UnkCarPlayer {
    unsigned char m_pad0[0x60];
    float m_unk60;                  // 0x60
    unsigned char m_pad64[0x114 - 0x64];
    int GetPlayerIndex() { return m_playerIndex; }
    int m_playerIndex;              // 0x114
    unsigned char m_pad118[0x198 - 0x118];
    UnkCarWheelState* m_unk198;     // 0x198
    UnkCarWheelState* m_unk19C;     // 0x19C
    unsigned char m_pad1A0[0x34D - 0x1A0];
    bool m_unk34D;                  // 0x34D
};
extern "C" bool fn_800B3C4C(UnkCarPlayer* player);
extern "C" void fn_800B262C(UnkCarPlayer* player, int unk);
extern "C" void fn_800B3130(UnkCarPlayer* player);
extern "C" void fn_800B319C(UnkCarPlayer* player);
// end TODO(header)

// TODO(header): console (script) parser, size 0x150 (game/GameLoopInfo.cpp creates the global one)
class UnkConsole {
public:
    virtual ~UnkConsole();
};
extern "C" void fn_8011FC90(void* self); // constructor
extern "C" void fn_80120028(void* console, const char* type, const char* name, void* var);
extern "C" void fn_80120760(void* console, const char* name, void* func, const char* args,
                            void* userData, int unk);
extern "C" void fn_801205E8(void* console, const char* file); // executes a file
// end TODO(header)

extern "C" GameLoop lbl_80269D14;
extern "C" EventManager lbl_80269D84;
extern "C" float lbl_802A3654;

// Payload of the gear events 14 (shift started) and 15 (shift finished).
struct GearEvent {
    UnkCarPlayer* m_player; // 0x0
    int m_unk4;             // 0x4
    int m_gear;             // 0x8
    int m_prevGear;         // 0xC
};

inline float Fabs(float f) {
    int i = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}

inline float Min(float a, float b) {
    return a < b ? a : b;
}

inline float Max(float a, float b) {
    return a > b ? a : b;
}

inline bool OnGround(UnkCarPlayer* p) {
    float v = p->m_unk60;
    return v > 0.0f;
}

inline float Sign(float v) {
    return v < 0.0f ? -1.0f : (v > 0.0f ? 1.0f : 0.0f);
}

static const float kTorqueScale = 0.0328f;
static const float kSpinDownAirNoGas = 1000.0f;
static const float kKPHScale = 3.6f;

// The default tables (overridden by the car's .cfg).
// @data 0x8020FE58 s_gearRatioString
// @data 0x8020FE74 s_gearRatios
// @data 0x8020FE8C s_kphRatioString
// @data 0x8020FEB0 s_kphRatios
// @data 0x8020FEC8 s_rpmTableString
char s_gearRatioString[] = "0.0 2.97 2.07 1.7 1.4 0.84";
float s_gearRatios[] = { 0.0f, 2.97f, 2.07f, 1.7f, 1.4f, 0.84f };
char s_kphRatioString[] = "0.0f 7.4 10.6 15.3 21.9 26.1 39.2";
float s_kphRatios[] = { 0.0f, 7.4f, 10.6f, 15.3f, 21.9f, 39.2f };
char s_rpmTableString[] = "0:0 65:1000 135:2000 210:3000 287:4000 350:4800 384:6000 310:7000 234:8000";

// @data 0x802A24E0 lbl_802A24E0
float lbl_802A24E0 = 0.1f;

// 0x800757E0
char* fn_800757E0(const char* str) {
    char* copy = new char[strlen(str) + 1];
    strcpy(copy, str);
    return copy;
}

// 0x80075830
void fn_80075830(char* str) {
    if (str != 0) {
        delete[] str;
    }
}

// 0x80075858
UnkCarEngine::UnkCarEngine(UnkCarPlayer* player) {
    m_config = 0;
    m_soundRender = 0;
    m_flowId = -1;
    m_controller = 0;
    m_unk14 = false;
    m_player = player;
    m_unk1C = 0.0f;
    m_unk20 = 0.0f;
    m_unk24 = 0.0f;
    m_unk28 = 30.0f;
    m_unk2C = 10.0f;
    m_unk30 = 0.0f;
    m_unk34 = 1;
    m_unk38 = 1;
    m_unk3C = 0.52f;
    m_unk40 = 0.75f;
    m_unk44 = 0.05f;
    m_unk48 = 0.0f;
    m_unk4C = 3750.0f;
    m_unk50 = 0;
    m_unk54 = 1.0f;
    m_unk58 = 1.0f;
    m_unk5C = 0.0f;
    m_unk60 = 0.0f;
    m_upShiftPoint = 6000;
    m_downShiftPoint = 3000;
    m_rpmRedLine = 6500;
    m_idleRpm = 500;
    m_unk74 = 3000.0f;
    m_rpmSpinDown = 2000.0f;
    m_rpmSpinDownAirNoGas = kSpinDownAirNoGas;
    m_rpmSpinDownAirGas = 4000.0f;
    m_shiftTime = 0.5f;
    m_unk88 = 265.43f;
    m_unk8C = 0.5f;
    m_unk90 = 5e-05f;
    m_unk94 = 0.001f;
    m_unk98 = 0.3f;
    m_unk9C = 8.0f;
    m_unkA8 = 32.5f;
    m_unkAC = 1420.92f;
    m_gearCount = 5;
    m_gear = 0;
    m_targetGear = 0;
    m_shiftTimer = 0.0f;
    m_started = false;
    m_unkC4 = 0.0f;
    m_unkC8 = 0.0f;
    m_unkCC = 0.0f;
    m_rpm = 0;
    m_unkD4 = 0.0f;
    m_unkD8 = 0.0f;
    m_unkDC = 1;
    m_unkE0 = 0.0f;
    m_unkE4 = 0.0f;
    m_unkE8 = 1;
    m_unkEC = 0.0f;
    m_unkF0 = 0.0f;
    m_unkF4 = false;
    m_unkF5 = 0;
    m_unkF8 = 0.0f;
    m_unkFC = 1;
    m_unk100 = 0.0f;
    m_unk104 = 0.0f;
    m_gearRatios = 0;
    m_kphToRpm = 0;
    m_rpmTable = 0;
    m_rpmTableCount = 0;
    m_unk118 = 4.1f;
    m_unk11C = true;
    m_config = new UnkCarEngineConfig(this);
    m_soundRender = new CCarEngineSoundRender(this);
    lbl_80269D14.m_frameFlow->Add(m_soundRender, 7, 0x13F0, m_player->GetPlayerIndex(), &m_flowId);
    if (m_player->GetPlayerIndex() < 2) {
        m_controller = new CCarEngineController(this);
        lbl_8026A11C.fn_80005FA8(lbl_80269DA4.fn_80017948(m_player->GetPlayerIndex()), m_controller);
        m_controller->fn_80006E84(
            lbl_80269DA4.m_unkF0[lbl_80269DA4.fn_80017948(m_player->GetPlayerIndex())]);
        lbl_8026A11C.fn_80005E50(lbl_80269DA4.fn_80017948(m_player->GetPlayerIndex()));
        int index = m_player->GetPlayerIndex();
        lbl_8026A11C.fn_80005F68(lbl_80269DA4.fn_80017948(index), lbl_80269D14.GetState());
    }
    m_config->SetGearCount(m_gearCount);
    m_config->SetGearRatios(s_gearRatioString);
    m_config->SetRPMTable(s_rpmTableString);
    char path[256];
    sprintf(path, "%s%s%s", "",
            lbl_8026A5A4.GetVehiclePtr(m_player->GetPlayerIndex())->GetSoundConfigFilename(), ".cfg");
    UnkConsole* console = (UnkConsole*)operator new(0x150);
    if (console != 0) {
        fn_8011FC90(console);
    }
    RegisterConfig(console);
    fn_801205E8(console, path);
    delete console;
    Reset(false);
}

// 0x80075C10
UnkCarEngine::~UnkCarEngine() {
    if (m_config != 0) {
        delete m_config;
        m_config = 0;
    }
    if (m_soundRender != 0) {
        lbl_80269D14.m_frameFlow->Remove(m_flowId);
        delete m_soundRender;
        m_soundRender = 0;
    }
    if (m_controller != 0) {
        lbl_8026A11C.fn_80005FF0(lbl_80269DA4.fn_80017948(m_player->GetPlayerIndex()), m_controller);
        delete m_controller;
        m_controller = 0;
    }
    if (m_gearRatios != 0) {
        delete[] m_gearRatios;
        m_gearRatios = 0;
    }
    if (m_rpmTable != 0) {
        delete[] m_rpmTable;
        m_rpmTable = 0;
    }
    if (m_kphToRpm != 0) {
        delete[] m_kphToRpm;
        m_kphToRpm = 0;
    }
}

// 0x80075D68
void UnkCarEngine::Reset(bool full) {
    if (lbl_8026A434.m_unk18 != 4 && !(lbl_80269D14.GetState() & 0x1390) &&
        (lbl_80269D14.GetState() & 0x3B0) && fn_800B3C4C(GetPlayer())) {
        m_unkC4 = m_unkCC = 0.0f;
        if (full) {
            fn_800B262C(m_player, 0);
        }
        m_unk1C = 0.0f;
        m_unk20 = 0.0f;
        m_unk24 = 0.0f;
    }
}

// 0x80075E24
static void SetKPHToRPMRatiosCallback(const char* value, void* userData) {
    ((UnkCarEngineConfig*)userData)->SetKPHToRPMRatios(value);
}

// 0x80075E50
void UnkCarEngine::RegisterConfig(void* console) {
    if (console != 0) {
        fn_80120028(console, "int", "car_UpShiftPoint", &m_upShiftPoint);
        fn_80120028(console, "int", "car_DownShiftPoint", &m_downShiftPoint);
        fn_80120028(console, "int", "car_RPMRedLine", &m_rpmRedLine);
        fn_80120028(console, "int", "car_IdleRPM", &m_idleRpm);
        fn_80120028(console, "float", "car_ShiftTimeInSeconds", &m_shiftTime);
        fn_80120028(console, "float", "car_RPMSpinDownPerSec", &m_rpmSpinDown);
        fn_80120028(console, "float", "car_RPMSpinDownPerSecAirNoGas", &m_rpmSpinDownAirNoGas);
        fn_80120028(console, "float", "car_RPMSpinDownPerSecAirGas", &m_rpmSpinDownAirGas);
        fn_80120760(console, "car_SetKPHToRPMRatios", (void*)SetKPHToRPMRatiosCallback, "s",
                    m_config, 0);
    }
}

// 0x80075F58
bool UnkCarEngineConfig::SetGearCount(int count) {
    if (m_engine->m_gearRatios == 0) {
        m_engine->m_gearCount = count + 1;
        m_engine->m_gearRatios = new float[m_engine->m_gearCount];
    }
    if (m_engine->m_kphToRpm == 0) {
        m_engine->m_kphToRpm = new float[m_engine->m_gearCount];
    }
    if (m_engine->m_gearRatios != 0) {
        memset(m_engine->m_gearRatios, 0, m_engine->m_gearCount * sizeof(float));
    }
    if (m_engine->m_kphToRpm != 0) {
        memset(m_engine->m_kphToRpm, 0, m_engine->m_gearCount * sizeof(float));
    }
    return true;
}

// 0x80076018
bool UnkCarEngineConfig::SetGearRatios(const char* str) {
    for (int i = 0; i < m_engine->m_gearCount; i++) {
        m_engine->SetGearRatio(i, s_gearRatios[i]);
    }
    return true;
}

// 0x8007606C
bool UnkCarEngineConfig::SetKPHToRPMRatios(const char* str) {
    const char* delims = " \t:,";
    float value = 0.0f;
    char* token = strtok((char*)str, delims);
    int i = 0;
    while (token != 0) {
        fn_800FF970(token, "%f", &value);
        m_engine->SetKPHToRPMRatio(i, value);
        i++;
        token = strtok(0, delims);
    }
    return true;
}

// 0x80076124
bool UnkCarEngineConfig::SetRPMTable(const char* str) {
    char buf[512];
    strcpy(buf, str);
    const char* delims = " \t:,";
    float kph = 0.0f;
    float rpm = 0.0f;
    char* token = strtok(buf, delims);
    while (token != 0) {
        token = strtok(0, delims);
        m_engine->m_rpmTableCount++;
    }
    if (m_engine->m_rpmTableCount == 0) {
        return false;
    }
    if (m_engine->m_rpmTable == 0) {
        m_engine->m_rpmTable = new float[m_engine->m_rpmTableCount];
        m_engine->m_rpmTableCount = m_engine->m_rpmTableCount / 2;
    }
    if (m_engine->m_rpmTable == 0) {
        return false;
    }
    int i = 0;
    strcpy(buf, str);
    token = strtok(buf, delims);
    while (token != 0) {
        fn_800FF970(token, "%f", &kph);
        token = strtok(0, delims);
        fn_800FF970(token, "%f", &rpm);
        token = strtok(0, delims);
        m_engine->m_rpmTable[i] = kph;
        m_engine->m_rpmTable[i + 1] = rpm;
        i += 2;
    }
    return true;
}

// 0x80076298
void UnkCarEngine::Start() {
    lbl_80269D84.TriggerEvent(13, GetPlayer());
    SetGear(1);
    m_rpm = 300;
    m_started = true;
}

// 0x800762F4
void UnkCarEngine::SetGear(int gear) {
    if (!IsShifting() && gear < m_gearCount && gear >= 0) {
        m_shiftTimer = m_shiftTime;
        m_targetGear = gear;
        m_gear = 0;
        GearEvent ev;
        ev.m_player = GetPlayer();
        ev.m_gear = m_gear;
        ev.m_prevGear = m_targetGear;
        lbl_80269D84.TriggerEvent(14, &ev);
    }
}

// 0x800763A4
// NONMATCHING: frame layout only (original frame 0x58 with the three inlined SetGear events at
// 0x38/0x28/0x18; this build packs them 0xC lower in a 0x48 frame); code otherwise identical.
void UnkCarEngine::AutoShift() {
    if (!IsShifting() && m_player->m_unk198->m_unk4 && m_player->m_unk19C->m_unk4 &&
        m_unkC4 > 0.0f && !m_player->m_unk34D) {
        if (!m_started) {
            return;
        }
        if (m_gear < m_gearCount - 1 && m_rpm > m_upShiftPoint) {
            SetGear(m_gear + 1);
        }
        if (m_gear > 1 && m_rpm < m_downShiftPoint) {
            SetGear(m_gear - 1);
        }
    }
    if (m_unkF4 && m_gear != 1 && m_unkC8 <= 0.0f && m_unkD4) {
        m_unkF4 = false;
        SetGear(1);
    }
}

// 0x80076648
// NONMATCHING: float register allocation (the original keeps the int->float bias in f3 and
// copies both table values for the min/max) and a 0x30 frame instead of 0x28.
float UnkCarEngine::fn_80076648(int rpm) {
    float result = 0.0f;
    for (int i = 0; i < m_rpmTableCount - 1; i++) {
        if ((float)rpm >= m_rpmTable[i * 2 + 1] && (float)rpm < m_rpmTable[(i + 1) * 2 + 1]) {
            float x1 = m_rpmTable[(i + 1) * 2];
            float t = ((float)rpm - m_rpmTable[i * 2 + 1]) /
                      (m_rpmTable[(i + 1) * 2 + 1] - m_rpmTable[i * 2 + 1]);
            float x0 = m_rpmTable[i * 2];
            float hi = Max(x0, x1);
            float lo = Min(x0, x1);
            return 5250.0f * (lo + t * (hi - lo)) / (float)rpm;
        }
    }
    return result;
}

// 0x80076778
void UnkCarEngine::UpdateRPM(float dt) {
    if (IsShifting()) {
        m_rpm -= (int)(dt * m_rpmSpinDown);
    } else if (!(OnGround(m_player) || OnGround(m_player))) {
        if (0.0f == m_unkD4) {
            m_rpm -= (int)(dt * m_rpmSpinDownAirNoGas);
        } else {
            m_rpm += (int)(dt * m_rpmSpinDownAirGas);
        }
    } else {
        m_rpm = (int)(kKPHScale * (m_kphToRpm[m_gear] * Fabs(m_unkC8)));
    }
    if (m_rpm < m_idleRpm) {
        m_rpm = m_idleRpm;
    } else if (m_rpm > m_rpmRedLine) {
        m_rpm = m_rpmRedLine;
    }
}

// 0x800768B0
void UnkCarEngine::fn_800768B0(float dt) {
    float a = 0.0f;
    float b = 0.0f;
    float c = 0.0f;
    float d = 0.0f;
    if (!(lbl_80269D14.GetState() & 0x180) && m_started) {
        if (m_unkD4) {
            if (m_unkDC != 0) {
                m_unkD8 += dt;
                a = 1.0f;
            } else {
                a = m_unkD4;
            }
            float torque = GetTorque();
            torque = torque * GetGearRatio();
            torque = m_unk118 * torque;
            a = (a * torque) / (kTorqueScale * m_unkA8);
        }
        if (m_unkEC) {
            if (!m_unkF4) {
                if (m_unkF0 >= 0.0f) {
                    bool inRange = false;
                    if (m_unkC4 >= -3.0f && m_unkC4 <= 3.0f) {
                        inRange = true;
                    }
                    if (inRange) {
                        float offset = -0.5f;
                        m_unkF0 = -lbl_802A24E0 + offset;
                    }
                } else if (m_unkF0 >= -0.5f) {
                    m_unkF4 = true;
                }
            } else {
                b = 5.5f * (m_unkEC * lbl_802A3654);
            }
            m_unkF0 += dt;
        }
        if (m_unkF5) {
            m_unkF8 += dt;
        }
        if (m_unkE0) {
            m_unkE4 += dt;
        }
    }
    m_unk48 = a - c - d - b;
}

// 0x80076A88
void UnkCarEngine::fn_80076A88(bool on) {
    if (on) {
        fn_800B3130(m_player);
    } else {
        fn_800B319C(m_player);
    }
}

// 0x80076AC0
void UnkCarEngine::Update(float dt) {
    if (!m_started) {
        Start();
    }
    if (m_unk11C) {
        fn_800768B0(dt);
        fn_80076D24(dt);
    } else {
        fn_80076C9C();
        fn_80076CB0();
        fn_80076CD0();
        ClearUnkF5();
    }
    UpdateRPM(dt);
    if (m_unkC4 > 0.0f) {
        m_unkCC += m_unkC4 * dt;
    }
    if (IsAutomatic()) {
        AutoShift();
    }
    if (m_shiftTimer > 0.0f) {
        m_shiftTimer -= dt;
    }
    if ((IsShifting() && m_unkC8 < 15.0f) || m_shiftTimer <= 0.0f) {
        m_shiftTimer = 0.0f;
        if (m_gear != m_targetGear) {
            GearEvent ev;
            ev.m_player = GetPlayer();
            ev.m_prevGear = m_gear;
            m_gear = m_targetGear;
            ev.m_gear = m_gear;
            m_targetGear = m_gear;
            lbl_80269D84.TriggerEvent(15, &ev);
        }
    }
}

// 0x80076C9C
void UnkCarEngine::fn_80076C9C() {
    m_unk100 = m_unk30 = m_unk104 = 0.0f;
}

// 0x80076CB0
void UnkCarEngine::fn_80076CB0() {
    m_unkD4 = m_unkD8 = 0.0f;
}

// 0x80076CC0
void UnkCarEngine::fn_80076CC0() {
    m_unkE0 = m_unkE4 = 0.0f;
}

// 0x80076CD0
void UnkCarEngine::fn_80076CD0() {
    m_unkEC = m_unkF0 = 0.0f;
    m_unkF4 = false;
}

// 0x80076CE8
void UnkCarEngine::fn_80076CE8() {
    m_unkF5 = 1;
    lbl_80269D84.TriggerEvent(17, GetPlayer());
}

// 0x80076D24
void UnkCarEngine::fn_80076D24(float dt) {
    m_unk30 += dt;
    if (m_unk100) {
        if (m_unk34 != 0) {
            m_unk100 = Sign(m_unk100);
            float scale = Min(1.0f, m_unk2C / (1.0f + m_unkC4));
            float v = (scale * (m_unk40 * m_unk30)) / (m_unk44 + m_unk30 * scale);
            m_unk104 = m_unk100 * Min(m_unk3C, Fabs(v));
        } else if (m_unk38 != 0) {
            m_unk104 = m_unk100 * m_unk3C;
        } else {
            m_unk104 = m_unk3C * (m_unk100 * Fabs(m_unk100));
        }
    } else {
        m_unk104 = 0.0f;
    }
}

// 0x80076E3C
UnkCarPlayer* UnkCarEngine::GetPlayer() {
    return m_player;
}

// TODO(header): rmt::Vector (radmath); same block as game/VehicleDB.h
#include "radmath/radmath.hpp"
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x80076E44
// @rename 0x80076E44 __sinit_unk_800757E0_cpp
