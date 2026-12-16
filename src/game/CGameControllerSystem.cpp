#include "game/CGameControllerSystem.h"
#include "game/CGameSettings.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* s, const char* format, ...);
extern "C" int strcmp(const char* a, const char* b);

// Other units (not named yet)
extern "C" void fn_80010BF0(void* mgr, EventListener* listener, int event, int unk);
extern "C" void fn_80010F80(void* mgr, int event, void* data);
extern "C" int fn_800142AC(void* self);
extern "C" void fn_8001431C(void* self, int a, int b);
extern "C" void fn_8004BD20();
extern "C" void fn_80009124(CUserController* self);
extern "C" void fn_8000741C(CUserController* self, int x);
extern "C" void fn_80009024(CUserController* self, void* mapper);
extern "C" void fn_80009184(CUserController* self, void* mapper);
extern "C" void fn_80007684(CUserController* self, bool connected);
extern "C" void fn_80007538(CUserController* self);
extern "C" void fn_80007514(CUserController* self);
extern "C" void fn_800C766C(void* self, int x);
extern "C" bool fn_8009A5CC(void* self);

// TODO(header): CMappable-derived controller watchers (RTTI names; ctors at
// 0x8004B7F8, 0x80006990, 0x8004ED28, 0x800C6BFC, 0x800C8E14). Only the size is needed here.
// (game/CGameControllerWatcher.h cannot be included: its CMappable.h has a different
// CUserController stand-in.)
class CGuiUserInputHandler {
public:
    CGuiUserInputHandler();
    unsigned char m_pad0[0x38]; // 0x0
};
class CGameControllerWatcher {
public:
    CGameControllerWatcher();
    unsigned char m_pad0[0x38]; // 0x0
};
class FMVControllerWatcher {
public:
    FMVControllerWatcher();
    unsigned char m_pad0[0x38]; // 0x0
};
class MCControllerWatcher {
public:
    MCControllerWatcher();
    unsigned char m_pad0[0x38]; // 0x0
};
class LanguageSelectControllerWatcher {
public:
    LanguageSelectControllerWatcher();
    unsigned char m_pad0[0x68]; // 0x0
};
// end TODO(header)

// TODO(header): global game-state object at lbl_80269D14 (class unknown)
struct GlobalState {
    unsigned char m_pad0[0x58]; // 0x0
    int m_unk58;                // 0x58
};

extern unsigned char lbl_80269D84[];
extern GlobalState lbl_80269D14;
extern unsigned char lbl_8026A434[];
extern unsigned char lbl_8027ACC0[];

unsigned int lbl_802A03C0 = 8;
unsigned int lbl_802A03C4 = 1;
extern unsigned int lbl_802A8C40;


// 0x800058E0
CGameControllerSystem::CGameControllerSystem()
    : m_unk10(1), m_controllerSystem(0), m_unk28(0), m_unk2c(0), m_unk30(0), m_idleTime(0), m_idleTimeout(60), m_idle(false),
      m_numConnected(0) {}

// 0x800059C8
CGameControllerSystem::~CGameControllerSystem() {
    radControllerSystemTerminate();
}

// 0x80005AA0
void CGameControllerSystem::fn_80005AA0() {
    fn_80010BF0(lbl_80269D84, this, 2, 0);
    fn_80010BF0(lbl_80269D84, this, 0x3c, 0);
    radControllerSystemInitialize(this, 0);
    m_controllerSystem = radControllerSystemGet();
    unsigned int n = lbl_802A8C40;
    m_controllers.reserve(n);
    unsigned int n2 = lbl_802A8C40;
    m_controllers.reserve(n2);
    unsigned int i;
    CUserController* controller;
    for (i = 0; i < lbl_802A8C40; i++) {
        CUserController* c = new CUserController(i);
        controller = c;
        controller->vf0x24();
        m_controllers.push_back(controller);
    }
    m_controllerSystem->RegisterConnectionChangeCallback(this);

    void* m0 = new CGuiUserInputHandler;
    void* m1 = new CGameControllerWatcher;
    void* m2 = new FMVControllerWatcher;
    void* m3 = new MCControllerWatcher;
    void* m4 = new LanguageSelectControllerWatcher;
    for (i = 0; i < m_controllers.size(); i++) {
        fn_80005FA8(i, m4);
        fn_80005FA8(i, m3);
        fn_80005FA8(i, m2);
        fn_80005FA8(i, m0);
        fn_80005FA8(i, m1);
    }
    fn_8000610C();
}

// Inline helper (the frame layout shows an inlined function with a local here).
inline float MsToSec(unsigned int ms) {
    float s = (float)ms / 1000.0f;
    return s;
}

// 0x80005CFC
void CGameControllerSystem::OnUpdate(FlowServer*, int, unsigned int elapsedMs, unsigned int, unsigned int state, int) {
    bool anyInput = false;
    m_unk10 = fn_800142AC(&lbl_80269D14);
    float dt = MsToSec(elapsedMs);
    for (std::vector<CUserController*>::iterator it = m_controllers.begin(); it != m_controllers.end(); ++it) {
        if ((*it)->vf0x38()) {
            anyInput = true;
        }
        (*it)->vf0x3c(dt);
    }
    m_unk10 = state;
    if (!(state & 2)) {
        m_idleTime += elapsedMs;
        if (anyInput) {
            m_idleTime = 0;
            if (m_idle) {
                fn_80010F80(lbl_80269D84, 0x3c, 0);
            }
        }
        if (m_idleTime > m_idleTimeout * 1000 && !m_idle) {
            fn_80010F80(lbl_80269D84, 0x3b, 0);
            m_idle = true;
        }
    }
}

// 0x80005E4C
void CGameControllerSystem::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x80005E50
void CGameControllerSystem::fn_80005E50(unsigned int index) {
    if (index < m_controllers.size()) {
        CUserController* controller = m_controllers[index];
        fn_80009124(controller);
    }
}

// 0x80005E88
void CGameControllerSystem::OnLeave(FlowServer*, int, unsigned int, unsigned int, int) {}

// Inline helper (one inline level; with the real 3-argument HandleEvent a local here would add
// an 8-byte frame slot too many).
inline bool TestFlag(void* data, int index, unsigned int flag) {
    return (((unsigned int*)data)[index] & flag) != 0;
}

// 0x80005E8C
void CGameControllerSystem::HandleEvent(int id, void* data, unsigned int) {
    switch (id) {
    case 2: {
        fn_8004BD20();
        for (unsigned int i = 0; i < m_controllers.size(); i++) {
            fn_80005F68(i, ((int*)data)[1]);
        }
        if (TestFlag(data, 0, 0x10) && TestFlag(data, 1, 0x20)) {
            for (std::vector<CUserController*>::iterator it = m_controllers.begin(); it != m_controllers.end();
                 ++it) {
                (*it)->vf0x40();
            }
        }
        break;
    }
    case 0x3c:
        m_idle = false;
        break;
    }
}

// 0x80005F68
void CGameControllerSystem::fn_80005F68(unsigned int index, int x) {
    if (index < m_controllers.size()) {
        fn_8000741C(m_controllers[index], x);
    }
}

// 0x80005FA8
void CGameControllerSystem::fn_80005FA8(unsigned int index, void* mapper) {
    if (index < m_controllers.size() && mapper != 0) {
        fn_80009024(m_controllers[index], mapper);
    }
}

// 0x80005FF0
void CGameControllerSystem::fn_80005FF0(unsigned int index, void* mapper) {
    if (index < m_controllers.size() && mapper != 0) {
        fn_80009184(m_controllers[index], mapper);
    }
}

// 0x80006038
int CGameControllerSystem::fn_80006038() {
    return m_numConnected;
}

// 0x80006040
void CGameControllerSystem::OnControllerConnectionStatusChange(IRadController* pController) {
    for (std::vector<CUserController*>::iterator it = m_controllers.begin(); it != m_controllers.end(); ++it) {
        CUserController* controller = *it;
        if (controller != 0 && controller->GetController() == pController) {
            fn_80007684(controller, pController->IsConnected());
        }
    }
    fn_8000610C();
}

// 0x8000610C
// NONMATCHING: .data string order (the target pools the push_back strings before "Channel%d",
// so the string-base addends differ and sprintf argument scheduling follows), and frame 0x250 vs
// 0x278 (the original has ~5 more inlined-local stack slots)
void CGameControllerSystem::fn_8000610C() {
    m_numConnected = 0;
    ref<IRadController> controller;
    char name[256];
    char location[256];
    unsigned int i;

    for (i = 0; i < m_controllers.size(); i++) {
        CUserController* user = m_controllers[i];
        user->vf0x28();
        sprintf(name, "Channel%d", i);
    }
    for (i = 0; i < lbl_802A8C40; i++) {
        sprintf(location, "Channel%d", i);
        controller = m_controllerSystem->GetControllerByLocation(location);
        CUserController* user = m_controllers[i];
        if (controller == 0 || !controller->IsConnected()) {
            fn_80007538(user);
        } else {
            if (controller->IsConnected() && strcmp(controller->GetClassification(), "Joystick") == 0) {
                user->vf0x20(controller);
                fn_80005E50(i);
                fn_80005F68(i, fn_800142AC(&lbl_80269D14));
                fn_80007514(user);
            } else {
                fn_80007538(user);
            }
            controller = 0;
        }
    }
    for (i = 0; i < m_controllers.size(); i++) {
        if (m_controllers[i]->m_unk34) {
            m_numConnected++;
        }
    }
    if ((fn_800142AC(&lbl_80269D14) & 1) && m_numConnected == 0) {
        fn_800C766C(lbl_8027ACC0, 0);
    }
}

// 0x800063F0
void CGameControllerSystem::fn_800063F0(int x) {
    if ((m_unk10 & 0x13a0) && fn_8009A5CC(lbl_8026A434)) {
        m_unk10 = 0x40;
        lbl_80269D14.m_unk58 = x;
        fn_8001431C(&lbl_80269D14, 0x40, 1);
    }
}

// 0x80006464
void CGameControllerSystem::fn_80006464(int index, int x) {
    fn_800064FC(lbl_80269DA4.fn_80017948(index), x);
}

// 0x800064B8
int CGameControllerSystem::fn_800064B8(int index) {
    return fn_80006548(lbl_80269DA4.fn_80017948(index));
}

// 0x800064FC
void CGameControllerSystem::fn_800064FC(unsigned int index, int x) {
    if (index < m_controllers.size()) {
        m_controllers[index]->vf0x4c(x);
    }
}

// 0x80006548
int CGameControllerSystem::fn_80006548(unsigned int index) {
    if (index < m_controllers.size()) {
        return m_controllers[index]->vf0x50();
    }
    return 0;
}

// 0x80006598
// (__sinit_CGameControllerSystem_cpp: dynamic initialisation of lbl_802A8C40)
unsigned int lbl_802A8C40 = lbl_802A03C0 * lbl_802A03C4;

// Compiler-generated / weak functions emitted in this unit:
// @rename 0x800059C4 __ct__Q23std14allocator<PCv>FRCQ23std14allocator<PCv>
// @rename 0x800065AC @4@HandleEvent__21CGameControllerSystemFiPvUi
// @rename 0x800065B4 @4@__dt__21CGameControllerSystemFv
// @rename 0x800065BC @12@OnControllerConnectionStatusChange__21CGameControllerSystemFP14IRadController
// @rename 0x800065C4 push_back__Q23std40__vector_imp<PCv,Q23std14allocator<PCv>>FRCPCv
// @rename 0x80006778 reserve__Q23std40__vector_imp<PCv,Q23std14allocator<PCv>>FUl
// @rename 0x800068E4 __dt__4TaskFv
// @rename 0x80006930 GetName__4TaskFv
// @rename 0x80006938 GetController__15CUserControllerFv
// @rename 0x80006978 OnUpdate2__21CGameControllerSystemFP10FlowServeriUiUiUiUii
// @rename 0x8000697C OnInput__21CGameControllerSystemFP10FlowServeriUiUii
// @rename 0x80006984 GetName__21CGameControllerSystemFv
// @data 0x80202FC0 __vt__38IRadControllerConnectionChangeCallback
