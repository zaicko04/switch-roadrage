// The DBLoader TU: .text 0x8000A880-0x8000B724, .data 0x80203618-0x80203FF8, .sdata from
// 0x802A0518.
// UNIT-NOTE: fn_8000A96C (a lone blr) is not a function: it is the ctor's dead trailing blr
// (ctor is really 0x8000A880-0x8000A970). The provisional units DBLoader.cpp (0x8000A880-0x8000B6D4), DBLoader_2.cpp
// (0x8000B6D4, the __sinit) and the first 0x14 bytes of DBLoader_3.cpp (0x8000B710-0x8000B724,
// the weak vtable inlines, emitted after the __sinit) are this one TU. DBLoader_2.cpp includes
// this file so the tool can check its range. The rest of DBLoader_3.cpp (0x8000B724-0x8000C590)
// plus unk_8000C590.cpp (its __sinit) is a separate TU: the "vehicle_*" console callbacks
// (.data 0x80203FF8-0x80204650).
// PrintDatabases and ReloadVehicleDB were dead-stripped by the linker (only their .data strings
// survive); they are reconstructed as @stripped functions so the .data layout matches.
#include "game/DBLoader.h"
#include "game/CGameSettings.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* s, const char* format, ...);
extern "C" char* strcpy(char* dst, const char* src);

// TODO(header): IRadCementLibrary (radcore)
class IRadCementLibrary {
public:
    virtual void AddRef() = 0;
    virtual void Release() = 0;
    virtual void vf0x10() = 0;
    virtual void vf0x14() = 0;
    virtual void vf0x18() = 0;
    virtual void vf0x1c() = 0;
    virtual void vf0x20() = 0;
    virtual void WaitForCompletion() = 0; // 0x24
};

// Header-level statics seen in many game TUs (each TU's __sinit initialises its own copy).
struct HeaderStaticInt {
    HeaderStaticInt() : m_value(-1) {}
    int m_value;
};
static rmt::Vector s_headerUp(0.0f, 1.0f, 0.0f);
static HeaderStaticInt s_headerInt;
static rmt::Vector s_headerVec1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_headerVec2(0.0f, 0.0f, 0.0f);

// Other units (not named yet)
extern "C" void fn_80120760(void* console, const char* name, void* func, const char* args, int, int);
extern "C" void fn_801205E8(void* console, const char* file);
extern "C" void fn_801DA9AC(IRadCementLibrary** lib, const char* file, int, int, int);
extern "C" bool fn_80009854(CharacterDB* db);
extern "C" void* lbl_802A8CFC;

// "char_*" console callbacks (previous TU, 0x8000A244-0x8000A844)
extern "C" void fn_8000A244();
extern "C" void fn_8000A268();
extern "C" void fn_8000A26C();
extern "C" void fn_8000A2C4();
extern "C" void fn_8000A314();
extern "C" void fn_8000A358();
extern "C" void fn_8000A3A0();
extern "C" void fn_8000A3E8();
extern "C" void fn_8000A430();
extern "C" void fn_8000A478();
extern "C" void fn_8000A4C0();
extern "C" void fn_8000A508();
extern "C" void fn_8000A574();
extern "C" void fn_8000A730();

// Debug dump of the loaded databases; dead-stripped by the linker (only its strings survive at
// the start of .data). The body is a reconstruction that only has to produce those strings.
// @stripped
void DBLoader::PrintDatabases() {
    char buf[128];
    for (int i = 0; i < 4; i++) {
        sprintf(buf, "Vehicle [%d]:\t", i);
    }
    for (int i = 0; i < 34; i++) {
        sprintf(buf, "Character [%d]:\t", i);
        sprintf(buf, "- has a relationship with...\n");
        sprintf(buf, "    no-one!\n");
    }
}

static const char* s_vehicleDBFiles[] = {
    "h_sedan.tdb",
    "bart.tdb",
    "marge.tdb",
    "lisa.tdb",
    "grampa.tdb",
    "willie.tdb",
    "krusty.tdb",
    "apu.tdb",
    "barney.tdb",
    "moe.tdb",
    "otto.tdb",
    "wiggum.tdb",
    "flanders.tdb",
    "mrplow.tdb",
    "lovejoy.tdb",
    "snake.tdb",
    "frink.tdb",
    "hween.tdb",
    "thanks.tdb",
    "xmas.tdb",
    "newyears.tdb",
    "tcbfh.tdb",
    "burns.tdb",
    "nuclear.tdb",
    "redbrick.tdb",
};

// 0x8000A880
DBLoader::DBLoader() {
    int i;
    for (i = 0; i < 4; i++) {
        m_vehicles[i] = 0;
    }
    m_currentVehicle = 0;
    for (i = 0; i < 34; i++) {
        m_characters[i] = 0;
    }
    m_currentCharacter = 0;
}

// 0x8000A970
DBLoader::~DBLoader() {
    int i;
    for (i = 0; i < 4; i++) {
        delete m_vehicles[i];
    }
    for (i = 0; i < 34; i++) {
        delete m_characters[i];
    }
}

// 0x8000AA5C
void DBLoader::fn_8000AA5C() {
    m_console = lbl_802A8CFC;
    fn_80120760(m_console, "vehicle_begin", (void*)fn_8000B724, "i", 0, 0);
    fn_80120760(m_console, "vehicle_id", (void*)fn_8000B7F8, "i", 0, 0);
    fn_80120760(m_console, "vehicle_name", (void*)fn_8000B858, "s", 0, 0);
    fn_80120760(m_console, "vehicle_sounds", (void*)fn_8000B8B8, "s", 0, 0);
    fn_80120760(m_console, "vehicle_soundcfg", (void*)fn_8000B918, "s", 0, 0);
    fn_80120760(m_console, "vehicle_mesh", (void*)fn_8000B978, "s", 0, 0);
    fn_80120760(m_console, "vehicle_driverid", (void*)fn_8000B9D8, "i", 0, 0);
    fn_80120760(m_console, "vehicle_triggerBoxP1", (void*)fn_8000BA38, "fff", 0, 0);
    fn_80120760(m_console, "vehicle_triggerBoxP2", (void*)fn_8000BAB8, "fff", 0, 0);
    fn_80120760(m_console, "vehicle_triggerBoxP3", (void*)fn_8000BB38, "fff", 0, 0);
    fn_80120760(m_console, "vehicle_triggerBoxP4", (void*)fn_8000BBB8, "fff", 0, 0);
    fn_80120760(m_console, "vehicle_mass", (void*)fn_8000BC38, "f", 0, 0);
    fn_80120760(m_console, "vehicle_acceleration", (void*)fn_8000BC94, "f", 0, 0);
    fn_80120760(m_console, "vehicle_topSpeed", (void*)fn_8000BCF0, "f", 0, 0);
    fn_80120760(m_console, "vehicle_brake", (void*)fn_8000BD4C, "f", 0, 0);
    fn_80120760(m_console, "vehicle_EBrakeSpeedMaintain", (void*)fn_8000BDA8, "f", 0, 0);
    fn_80120760(m_console, "vehicle_EBrakeLateralAdjust", (void*)fn_8000BE04, "f", 0, 0);
    fn_80120760(m_console, "vehicle_EBrakeRotateScale", (void*)fn_8000BE60, "f", 0, 0);
    fn_80120760(m_console, "vehicle_EBrakeThresholdTime", (void*)fn_8000BEBC, "f", 0, 0);
    fn_80120760(m_console, "vehicle_peelOutBurstFudge", (void*)fn_8000BF18, "f", 0, 0);
    fn_80120760(m_console, "vehicle_afterDriftBoostTime", (void*)fn_8000BF74, "f", 0, 0);
    fn_80120760(m_console, "vehicle_afterDriftBoostScale", (void*)fn_8000BFD0, "f", 0, 0);
    fn_80120760(m_console, "vehicle_lurchTorqueScale", (void*)fn_8000C02C, "f", 0, 0);
    fn_80120760(m_console, "vehicle_turnForceScale", (void*)fn_8000C088, "f", 0, 0);
    fn_80120760(m_console, "vehicle_lowSpeedTurnForceScale", (void*)fn_8000C0E4, "f", 0, 0);
    fn_80120760(m_console, "vehicle_turnForceSpeedThreshold", (void*)fn_8000C140, "f", 0, 0);
    fn_80120760(m_console, "vehicle_cmOffsetX", (void*)fn_8000C19C, "f", 0, 0);
    fn_80120760(m_console, "vehicle_cmOffsetY", (void*)fn_8000C1F8, "f", 0, 0);
    fn_80120760(m_console, "vehicle_cmOffsetZ", (void*)fn_8000C254, "f", 0, 0);
    fn_80120760(m_console, "vehicle_locomotionFrictionCoeff", (void*)fn_8000C2B0, "f", 0, 0);
    fn_80120760(m_console, "vehicle_tireTransverseFrictionCoeff", (void*)fn_8000C30C, "f", 0, 0);
    fn_80120760(m_console, "vehicle_tireForceMaxCoeff", (void*)fn_8000C368, "f", 0, 0);
    fn_80120760(m_console, "vehicle_kScale", (void*)fn_8000C3C4, "f", 0, 0);
    fn_80120760(m_console, "vehicle_cScale", (void*)fn_8000C420, "f", 0, 0);
    fn_80120760(m_console, "vehicle_limitScale", (void*)fn_8000C47C, "f", 0, 0);
    fn_80120760(m_console, "vehicle_suspensionYAdjust", (void*)fn_8000C4D8, "f", 0, 0);
    fn_80120760(m_console, "vehicle_wheelTrackScaleFront", (void*)fn_8000C534, "f", 0, 0);
    fn_80120760(m_console, "vehicle_end", (void*)fn_8000B79C, "i", 0, 0);
    fn_80120760(m_console, "char_begin", (void*)fn_8000A244, "i", 0, 0);
    fn_80120760(m_console, "char_id", (void*)fn_8000A26C, "i", 0, 0);
    fn_80120760(m_console, "char_name", (void*)fn_8000A314, "s", 0, 0);
    fn_80120760(m_console, "char_mesh_driver", (void*)fn_8000A358, "s", 0, 0);
    fn_80120760(m_console, "char_mesh_passenger_hilod", (void*)fn_8000A3A0, "s", 0, 0);
    fn_80120760(m_console, "char_mesh_passenger_lolod", (void*)fn_8000A3E8, "s", 0, 0);
    fn_80120760(m_console, "char_mesh_passenger_sprite", (void*)fn_8000A430, "s", 0, 0);
    fn_80120760(m_console, "char_animseq_driver", (void*)fn_8000A478, "s", 0, 0);
    fn_80120760(m_console, "char_animseq_passenger", (void*)fn_8000A4C0, "s", 0, 0);
    fn_80120760(m_console, "char_ridepref", (void*)fn_8000A508, "i", 0, 0);
    fn_80120760(m_console, "char_destinations", (void*)fn_8000A574, "is", 0, 0);
    fn_80120760(m_console, "char_relationships", (void*)fn_8000A730, "s", 0, 0);
    fn_80120760(m_console, "char_infirm", (void*)fn_8000A2C4, "i", 0, 0);
    fn_80120760(m_console, "char_end", (void*)fn_8000A268, "i", 0, 0);
    IRadCementLibrary* lib;
    fn_801DA9AC(&lib, "stechng.rcf", 0, 0, 0);
    lib->WaitForCompletion();
    LoadCharacterDB("chars.tdb");
    lib->Release();
}

// 0x8000B168
void DBLoader::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x8000B16C
bool DBLoader::OnInput(FlowServer*, int, unsigned int, unsigned int, int) {
    return true;
}

// 0x8000B174
void DBLoader::OnLeave(FlowServer*, int, unsigned int newState, unsigned int oldState, int) {
    if (oldState & 1) {
        FreeCharacters();
    }
    if ((newState & 0x13F0) && !(oldState & 0x13F0)) {
        FreeVehicles();
    }
}

// 0x8000B1DC
void DBLoader::LoadVehicleDB(int pos, const char* file) {
    char buf[128];
    if (pos >= 0 && pos < 4 && file != 0) {
        if (m_vehicles[pos] == 0) {
            m_vehicles[pos] = new VehicleDB;
            m_currentVehicle = pos;
            strcpy(m_vehicleFiles[pos], file);
            fn_801205E8(m_console, m_vehicleFiles[pos]);
            if (!m_vehicles[pos]->IsComplete()) {
                sprintf(buf, "DBLoader::LoadVehicleDB() ERROR!  File (%s) does not exist or contains incomplete vehicle information\n", m_vehicleFiles[pos]);
            }
        }
    } else {
        sprintf(buf, "DBLoader::LoadVehicleDB() ERROR! Specified player (%d) is invalid, or file (%s) does not exist. Load cancelled.\n", pos, file);
    }
}

// Dead-stripped by the linker (only its two messages survive in .data); reconstructed body.
// @stripped
void DBLoader::ReloadVehicleDB(int pos) {
    char buf[128];
    if (pos >= 0 && pos < 4) {
        if (m_vehicles[pos] != 0 && m_vehicles[pos]->IsComplete()) {
            fn_801205E8(m_console, m_vehicleFiles[pos]);
        } else {
            sprintf(buf, "DBLoader::ReloadVehicleDB() ERROR! Vehicle (%d) is incomplete or last load was unsuccessful. Reload not possible.\n", pos);
        }
    } else {
        sprintf(buf, "DBLoader::ReloadVehicleDB() ERROR! Specified vehicle position (%d) is invalid. Load cancelled.\n", pos);
    }
}

// 0x8000B2C4
void DBLoader::FreeVehicles() {
    for (int i = 0; i < 4; i++) {
        if (m_vehicles[i]) {
            delete m_vehicles[i];
        }
        m_vehicles[i] = 0;
    }
}

// 0x8000B33C
const char* DBLoader::fn_8000B33C(int index) {
    return s_vehicleDBFiles[index];
}

// 0x8000B354
VehicleDB* DBLoader::GetVehiclePtr(int pos) {
    char buf[128];
    if (pos >= 0 && pos < 4) {
        return m_vehicles[pos];
    }
    sprintf(buf, "DBLoader::GetVehiclePtr() was passed invalid vehicle position of (%d)\n", pos);
    return 0;
}

// 0x8000B3A8
void DBLoader::LoadCharacterDB(const char* file) {
    char buf[128];
    for (int i = 0; i < 34; i++) {
        m_characters[i] = new CharacterDB;
    }
    strcpy(m_characterFile, file);
    fn_801205E8(m_console, m_characterFile);
    if (!fn_8000B4BC()) {
        sprintf(buf, "DBLoader::LoadCharacterDB() ERROR!  File (%s) does not exist or contains incomplete character information\n", m_characterFile);
    }
}

// 0x8000B448
void DBLoader::FreeCharacters() {
    for (int i = 0; i < 34; i++) {
        delete m_characters[i];
        m_characters[i] = 0;
    }
}

// 0x8000B4BC
bool DBLoader::fn_8000B4BC() {
    bool result = true;
    for (int i = 0; i < 34; i++) {
        if (!fn_80009854(m_characters[i])) {
            result = false;
            break;
        }
    }
    return result;
}

// 0x8000B52C
CharacterDB* DBLoader::GetCharacterDBPtr(int pos) {
    char buf[128];
    if (pos >= 0 && pos < 34) {
        return m_characters[pos];
    }
    sprintf(buf, "DBLoader::GetCharacterDBPtr() was passed invalid character position of (%d)\n", pos);
    return 0;
}

// 0x8000B580
void DBLoader::SetCurrentCharacterDBPosition(int pos) {
    char buf[128];
    if (pos >= 0 && pos < 34) {
        m_currentCharacter = pos;
    } else {
        sprintf(buf, "DBLoader::SetCurrentCharacterDBPosition() was passed invalid character position of (%d)\n", pos);
    }
}

// 0x8000B5C8
bool DBLoader::fn_8000B5C8(int id) {
    int ids[2];
    int i;
    for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        VehicleDB* db = GetVehiclePtr(i);
        ids[i] = db->GetDriverID();
    }
    for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        if (id == 0) {
            if (ids[i] == 0 || ids[i] == 30 || ids[i] == 31) {
                return true;
            }
        } else if (id == ids[i]) {
            return true;
        }
    }
    return false;
}

// (0x8000B6D4: the __sinit, checked via DBLoader_2.cpp)
// Weak vtable inlines emitted after the __sinit (in DBLoader_3.cpp's provisional range):
// 0x8000B710 OnUpdate__8DBLoaderFP10FlowServeriUiUiUii, 0x8000B714 OnUpdate2__8DBLoaderFP10FlowServeriUiUiUiUii,
// 0x8000B718 GetName__8DBLoaderFv

// (merged from game/DBLoader_2.cpp)
// @rename 0x8000B6D4 __sinit_DBLoader_cpp
// @rename 0x8000B710 OnUpdate__8DBLoaderFP10FlowServeriUiUiUii
// @rename 0x8000B714 OnUpdate2__8DBLoaderFP10FlowServeriUiUiUiUii
// @rename 0x8000B718 GetName__8DBLoaderFv
