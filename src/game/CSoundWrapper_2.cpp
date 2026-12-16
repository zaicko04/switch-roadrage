// UNIT-NOTE: the provisional unit game/CSoundWrapper_2.cpp (0x8006F364-0x8006F5D8) spans two TUs.
// Its first function, CSoundWrapper::GetName (0x8006F364), is the last weak function of the
// CSoundWrapper TU (src/game/CSoundWrapper.cpp; its string is in that TU's .data). The rest is a
// separate TU, 0x8006F370-0x8006F614 (with game/unk_8006F5D8.cpp, its __sinit, which #includes this
// file): a C-style sound API on the global CSoundWrapper (lbl_8026A0A0) used by the pure3d world
// objects and the car engine sound. .data 0x8020F158-0x8020F268 (the sound name table
// 0x8020F194 and its long names), .sdata 0x802A21C0-0x802A22A8, .sdata2 0x802AA388-0x802AA390,
// .sbss 0x802A9058, .bss 0x8027BC10 (header statics).
// The callers use the extern "C" fn_ names, so they are kept until the real names are known.
#include "game/CSoundWrapper.h"

// TODO(header): the global sound wrapper (constructed by the globals TU, see PedestrianManager.cpp)
extern "C" CSoundWrapper lbl_8026A0A0;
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

// The front-end / HUD sound names by id; ids past the end play the last one.
// @data 0x8020F194 s_soundNames
static const char* s_soundNames[] = {
    "Accept",   "Scroll",   "TOGGLE",   "TOGGLE",  "TOGGLE",   "error",   "error",
    "confirm",  "back",     "letter",   "erase",   "High",     "Top10",   "cash",
    "spin",     "unlock",   "truck",    "truck2",  "door",     "stats",   "cheat_s",
    "cheat_f",  "Count",    "Go",       "Car_land", "Special", "TripSlow", "TripMed",
    "TripFast", "TripSafe", "TripDest", "HUD",     "bonus2",   "fail1",   "fail2",
    "Special",  "Count",    "Go",       "Go",      "Go",       "Count",   "error",
    "Go",       "Go",       "arrow",    "timer",   "TripFast", "TripSafe", "TripDest",
    "TripSlow", "Special",  "DOH",      0,
};

enum { kNumSoundNames = 0x33 };

inline const char* GetSoundName(int id) {
    if (id < kNumSoundNames)
        return s_soundNames[id];
    return s_soundNames[kNumSoundNames];
}

// 0x8006F370
extern "C" void fn_8006F370(const char* name) {
    lbl_8026A0A0.PlayPlayer(name);
}

// 0x8006F39C
extern "C" void fn_8006F39C(const char* name) {
    lbl_8026A0A0.PlayObject(name);
}

// 0x8006F3C8
extern "C" void fn_8006F3C8(int id) {
    lbl_8026A0A0.PlayPlayer(GetSoundName(id));
}

// 0x8006F41C
extern "C" void fn_8006F41C(const char* name) {
    lbl_8026A0A0.StopPlayer(name);
}

// 0x8006F448
extern "C" void fn_8006F448(const char* name) {
    lbl_8026A0A0.StopObject(name);
}

// 0x8006F474
extern "C" void fn_8006F474(int id) {
    lbl_8026A0A0.StopPlayer(GetSoundName(id));
}

// 0x8006F4C8
extern "C" void fn_8006F4C8(const char* name, const radSoundVector& position) {
    lbl_8026A0A0.SetPlayerPosition(name, position);
}

// 0x8006F4F8
extern "C" void fn_8006F4F8(const char* name, const radSoundVector& position) {
    lbl_8026A0A0.SetObjectPosition(name, position);
}

// 0x8006F528
extern "C" void fn_8006F528(const char* name, const radSoundVector& velocity) {
    lbl_8026A0A0.SetPlayerVelocity(name, velocity);
}

// 0x8006F558
extern "C" void fn_8006F558(const char* name, const radSoundVector& velocity) {
    lbl_8026A0A0.SetObjectVelocity(name, velocity);
}

// 0x8006F588
extern "C" void fn_8006F588() {
    lbl_8026A0A0.ResumeMusic();
}

// 0x8006F5B0
extern "C" void fn_8006F5B0() {
    lbl_8026A0A0.PauseMusic();
}

// (merged from game/unk_8006F5D8.cpp)
// @rename 0x8006F5D8 __sinit_CSoundWrapper_2_cpp
