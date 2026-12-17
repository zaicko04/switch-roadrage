// The GCNManager TU: .text 0x800C6E3C-0x800C78CC, .data 0x80217E30-0x80217F20 (switch table,
// stopwatch names, "GCNManager", IRadDriveErrorCallback RTTI, vtable), .sdata 0x802A3C00
// (drive name), .sdata2 0x802AB098-0x802AB0A4, .sbss 0x802A93C0 (s_unkHandle), .bss 0x8027D2D0.
// UNIT-NOTE: the provisional units GCNManager.cpp (this file, 0x800C6E3C-0x800C7888),
// GCNManager_2.cpp (0x800C7888, the __sinit) and the first function of GCNManager_3.cpp
// (0x800C78C4, the IRadDriveErrorCallback MI thunk) are this one TU, 0x800C6E3C-0x800C78CC.
// The rest of GCNManager_3.cpp (0x800C78CC-0x800C8264) and pure3d/tSafeEntityCaster_tTexture_
// (0x800C8264-0x800C8298) are a separate TU (the error-screen drawing code, see
// src/game/GCNManager_3.cpp).
#include "game/GCNManager.h"
#ifdef PORT
#include "port/platform.h"
#endif
#include "game/GameLoopInfo.h"
#include "game/FMVPlayer.h"
#include "radmath/radmath.hpp"
#include "game/TextBible.h"

#include "sdk/dvd.h" // fn_800D86A8 (DVDGetDriveStatus)
#include "sdk/pad.h" // PADStatus, fn_800DB620 (PADReset), fn_800DBA34 (PADRead), fn_800DBDE0 (PADControlMotor)
#include "sdk/vi.h"  // fn_800D972C & co.
#undef OS_BUS_CLOCK
#define OS_BUS_CLOCK __OSBusClock // the SDK's own form (see sdk/os.h)

// TODO(header): CSoundWrapper (game/CSoundWrapper.h pulls in game/LevelSound.h, which clashes with
// the unguarded LevelSound stand-in in game/CGameSettings.h; only the member used here)
class CSoundWrapper {
public:
    void Pause(bool pause);
    unsigned char m_pad[0x7C]; // size 0x7C
};
extern "C" CSoundWrapper lbl_8026A0A0;
// end TODO(header)

// The full-screen message drawer (the next TU): mode 0 = licence screen, 1 = message text.
extern "C" void fn_800C78CC(int mode, const char* text, int steps, float unused);
#ifdef PORT
extern "C" int g_portErrorScreenHold; // GCNErrorScreen.cpp
#endif

int fn_80018A7C();

extern "C" GameLoop lbl_80269D14;
extern "C" GCNManager lbl_8027ACC0;

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
// @data 0x802A93C0 s_unkHandle
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// @data 0x80205E48 __vt__22IRadDriveErrorCallback

// 0x800C6E3C
GCNManager::GCNManager() {
    m_driveOpen = false;
    m_discError = false;
    m_resetPressed = false;
    m_discStatus = 0;
    m_unk64 = false;
    m_unk65 = false;
    fn_800C6ECC();
    InstallResetCallback();
    InitStopwatch();
}

// 0x800C6ECC
void GCNManager::fn_800C6ECC() {
}

// 0x800C6ED0
static void ResetCallback() {
    lbl_8027ACC0.IsResetPressed();
    fn_800D0414(ResetCallback);
}

// 0x800C6F04
void GCNManager::InstallResetCallback() {
    fn_800D0414(ResetCallback);
}

// 0x800C6F2C
GCNManager::~GCNManager() {
}

// 0x800C6F90
void GCNManager::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData) {
    Update();
}

// 0x800C6FB0
void GCNManager::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {
    m_unk65 = false;
}

// 0x800C6FBC
void GCNManager::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    if (oldState & 1) {
#ifdef PORT
        // The port skips the GameCube licence screen (Vita games have none) and boots straight
        // to the publisher logos.
        if (IsResetPressed()) {
            CheckReset();
        }
        return;
#endif
        fn_800C78CC(0, 0, 3, 1.5f);
        for (int i = 0; i < 45; i++) {
            if (IsResetPressed()) {
                CheckReset();
            }
            fn_800C78CC(0, 0, 0, 1.5f);
        }
    }
}

// 0x800C7044
bool GCNManager::OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    if (newState & 0x8000) {
        OpenDrive();
    }
    return true;
}

// 0x800C7070
void GCNManager::OpenDrive() {
    if (!m_driveOpen) {
        fn_801DA98C(&m_drive, "DVD:", 1, 0);
        m_drive->RegisterErrorHandler(this, 0);
        m_driveOpen = true;
    }
}

// 0x800C70E8
void GCNManager::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
}

// 0x800C70EC
void GCNManager::HandleDiscError() {
    switch (m_discStatus) {
    case -1:
    case 4:
    case 5:
    case 6:
    case 11:
        PauseGame(false);
        break;
    default:
        return;
    }
    switch (m_discStatus) {
    case 5:
        fn_800C78CC(1, lbl_8027ADAC.GetString(0x83), 3, 1.5f);
        break;
    case 4:
    case 6:
        fn_800C78CC(1, lbl_8027ADAC.GetString(0x84), 3, 1.5f);
        break;
    case 11:
        fn_800C78CC(1, lbl_8027ADAC.GetString(0x85), 3, 1.5f);
        break;
    case -1:
        fn_800C78CC(1, lbl_8027ADAC.GetString(0x86), 3, 1.5f);
        break;
    default:
        return;
    }
    fn_80018A7C();
    while (m_discError) {
        UpdateDiscStatus();
        if (IsResetPressed()) {
            CheckReset();
        }
    }
    m_unk65 = true;
    fn_80018A7C();
    ResumeGame();
}

// 0x800C726C
void GCNManager::PauseGame(bool resetting) {
    fn_800DBDE0(0, 2);
    fn_800DBDE0(1, 2);
    fn_800DBDE0(2, 2);
    fn_800DBDE0(3, 2);
    if (!resetting) {
        if (lbl_80269D14.GetState() & 0x4002) {
            lbl_8026ADCC.fn_8004EBF8();
            lbl_8026ADCC.Pause(true);
        }
        lbl_8026A0A0.Pause(true);
    }
}

// 0x800C730C
void GCNManager::ResumeGame() {
    if (lbl_80269D14.GetState() & 0x4002) {
        lbl_8026ADCC.fn_8004EC7C();
        lbl_8026ADCC.Pause(false);
    }
    lbl_8026A0A0.Pause(false);
}

// 0x800C7370
void GCNManager::UpdateDiscStatus() {
    int status = fn_800D86A8();
    switch (status) {
    case -1:
    case 4:
    case 5:
    case 6:
    case 11:
        m_discStatus = status;
        break;
    default:
        m_discStatus = 0;
        break;
    }
    m_discError = m_discStatus != 0;
}

// 0x800C73EC
bool GCNManager::IsResetPressed() {
    if (fn_800D0488() != 0) {
        m_resetPressed = true;
    }
    return m_resetPressed;
}

// 0x800C742C
void GCNManager::CheckReset() {
    if (m_resetPressed && fn_800D0488() == 0) {
        PauseGame(true);
        fn_800D972C();
        fn_800DA990(1);
        fn_800DA808();
        fn_800DA808();
        fn_800D9BA4();
        OSResetSystem(1, 1, 0);
    }
}

// 0x800C74B8
bool GCNManager::OnDriveError(int error, const char* driveName, const char* fileName, void* userData) {
    if (!m_discError) {
        UpdateDiscStatus();
        if (m_discError) {
            HandleDiscError();
        }
    }
    return true;
}

// 0x800C7558
void GCNManager::InitStopwatch() {
    fn_800D10A4(&m_stopwatch, "SleepTimer");
}

// 0x800C7584
void GCNManager::Sleep(int ms) {
    fn_800D117C(&m_stopwatch);
    fn_800D10D0(&m_stopwatch);
    do {
        if (IsResetPressed()) {
            CheckReset();
        }
    } while ((int)OSTicksToMilliseconds(fn_800D110C(&m_stopwatch)) < ms);
}

// 0x800C766C
// NONMATCHING: GC backend, regalloc/scheduling only (target keeps this in r28, flags/tries in r29-r31) and an
// 8-byte larger frame (pad array at 0x10); the instruction sequence is otherwise identical
void GCNManager::WaitForController() {
    bool found = false;
    bool shown = false;
    int tries = 0;
    do {
        tries++;
        fn_800DB620(0xF0000000);
        Sleep(16);
        PADStatus status[4];
        fn_800DBA34(status);
        PADStatus* pad = status;
        for (int i = 0; i < 4; i++, pad++) {
            if (pad->err == 0) {
                found = true;
            }
        }
        if (tries > 2 && !found && !shown) {
#ifdef PORT
            // R22: this boot check runs before the front end's fonts and text are loaded; its
            // message crashed the port (tP3DFileHandler::Load, R20 crash.log, Joy-Cons being
            // re-paired). The port waits without the message and logs it.
            port_log("[R22] no controller connected: waiting (connect one, or HOME > Controllers)");
#else
            fn_800C78CC(1, lbl_8027ADAC.GetString(0x87), 3, 1.5f);
#endif
            shown = true;
        }
    } while (!found);
}

// 0x800C77BC
void GCNManager::Update() {
    if (m_discError) {
        HandleDiscError();
    }
    if (IsResetPressed() && lbl_802778AC.m_state == CMemoryCard::STATE_IDLE) {
        CheckReset();
    }
}

// 0x800C7874
bool GCNManager::fn_800C7874() {
    return m_unk65;
}

// 0x800C787C
void GCNManager::fn_800C787C() {
    m_unk65 = false;
}

// 0x800C7888
// (__sinit_GCNManager_cpp: unit GCNManager_2.cpp)

// @rename 0x800FB458 __div2i
// @rename 0x800C78C4 @4@OnDriveError__10GCNManagerFiPCcPCcPv

// (merged from game/GCNManager_2.cpp)
// @rename 0x800C7888 __sinit_GCNManager_cpp
