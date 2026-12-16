// The GameLoopInfo TU: .text 0x800132D8-0x8001757C, .data 0x80205980-0x80205B5D.
// UNIT-NOTE: the provisional unit GameLoopInfo_2.cpp (0x80014E70-0x8001757C) is this TU's tail:
// the weak MSL std::stack / std::deque / __cdeque instantiations used by GameLoop's state stack,
// the weak GameLoopInfo / IRenderable destructors and three std::swap<> instantiations. It
// #includes this file. GameLoop's global instance lbl_80269D14 and GameLoopInfo's lbl_8026ABB0
// are defined (and constructed) in the CGameSettings TU.
#include "game/GameLoopInfo.h"
#include "game/FlowServer.h"
#include "game/EventListener.h"
#include "game/CGameSettings.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* fn_80100E48(char* dst, const char* src); // strcat
extern "C" int fn_80100CD8(const char* a, const char* b);  // strcmp
extern "C" void OSInit();

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): unknown type whose constructor sets its first word to -1
#ifndef UNK_HANDLE4_TODO
#define UNK_HANDLE4_TODO
struct UnkHandle4 {
    UnkHandle4() : m_id(-1) {}
    int m_id;  // 0x0
};
#endif
// end TODO(header)

// TODO(header): CGameControllerSystem (only the member called here)
class CGameControllerSystem {
public:
    void fn_80005AA0();
    unsigned char m_pad[0x48];
};
// end TODO(header)

// TODO(header): objects with only their virtual slots known (named by vtable offset)
struct UnkVirtual {
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
};

struct tColour {
    tColour(int c) : m_c(c) {}
    int m_c;
};

class UnkTextRenderer {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void DrawText(const char* text, int x, int y, tColour colour); // 0x80
};

struct UnkRenderContext {
    unsigned char m_pad[0xec];
    UnkTextRenderer* m_text; // 0xec
};
extern "C" UnkRenderContext** fn_801402F0();

// Flow clients whose FlowClient base is not at offset 0.
struct UnkPad8 {
    unsigned char m_pad[8];
};
struct UnkPadC {
    unsigned char m_pad[0xc];
};
struct UnkFlowClient8 : UnkPad8, FlowClient {};
struct UnkFlowClientC : UnkPadC, FlowClient {};

struct Unk30 {
    unsigned char m_pad[0x30];
};
struct Unk38 {
    unsigned char m_pad[0x38];
};
struct Unk158 {
    unsigned char m_pad[0x158];
};
// end TODO(header)

// TODO(header): global singletons (defined in the CGameSettings TU) and their methods
extern "C" GameLoop lbl_80269D14;
extern "C" EventManager lbl_80269D84;
extern "C" char lbl_8026A0A0[];
extern "C" CGameControllerSystem lbl_8026A11C;
extern "C" char lbl_8026A170[];
extern "C" char lbl_8026A194[];
extern "C" UnkFlowClient8 lbl_8026A1E4;
extern "C" char lbl_8026A260[];
extern "C" UnkFlowClientC lbl_8026A2CC;
extern "C" char lbl_8026A304[];
extern "C" char lbl_8026A41C[];
extern "C" char lbl_8026A434[];
extern "C" char lbl_8026A4B8[];
extern "C" UnkFlowClient8 lbl_8026A538;
extern "C" char lbl_8026A564[];
extern "C" char lbl_8026A5A4[];
extern "C" char lbl_8026A6D8[];
extern "C" char lbl_8026A6E8[];
extern "C" char lbl_8026A700[];
extern "C" char lbl_8026A92C[];
extern "C" char lbl_8026A9CC[];
extern "C" Unk30 lbl_8026AA48[2];
extern "C" char lbl_8026AAB4[];
extern "C" char lbl_8026ABDC[];
extern "C" char lbl_8026ABF0[];
extern "C" char lbl_8026AD20[];
extern "C" char lbl_8026AD44[];
extern "C" UnkFlowClient8 lbl_8026AD9C;
extern "C" char lbl_8026ADCC[];
extern "C" char lbl_8026AE08[];
extern "C" Unk38 lbl_8026AE20[2];
extern "C" Unk158 lbl_8026AE9C[4];
extern "C" char lbl_8026B408[];
extern "C" char lbl_80276FD8[];
extern "C" char lbl_802778AC[];
extern "C" char lbl_8027ACC0[];
extern "C" char lbl_8027AD34[];
extern "C" char lbl_8027AD74[];
extern "C" char lbl_8027ADAC[];
extern "C" void* lbl_802A8CFC;
extern "C" bool lbl_802A8D04;
extern "C" bool lbl_802A8D05;
extern "C" bool lbl_802A8D06;
extern "C" bool lbl_802A8D07;
extern "C" bool lbl_802A8D08;
extern "C" bool lbl_802A8D09;
extern "C" bool lbl_802A8D0A;
extern "C" bool lbl_802A8D0B;
extern "C" void* lbl_802A9028;
extern "C" int lbl_802A9960;

extern "C" void fn_8005A09C(void*);
extern "C" void fn_801DA90C(int, int, int);
extern "C" void fn_801E3854();
extern "C" void fn_800C7070(void*);
extern "C" void fn_801DA9AC(UnkVirtual** out, const char* name, int, int, int);
extern "C" void fn_801DA98C(void** out, const char* name, int, int);
extern "C" void fn_8011FC90(void*);
extern "C" void fn_8006D238(void*);
extern "C" void fn_8004F034(void*);
extern "C" void fn_8004FADC(void*);
extern "C" void fn_80049FB4(void*);
extern "C" void fn_8004D9A4(void*);
extern "C" void fn_8004CE60(void*);
extern "C" void fn_80090DB0(void*);
extern "C" void fn_8007B5E0(void*);
extern "C" void fn_80097FD8(void*);
extern "C" void fn_8009AE68(void*);
extern "C" void fn_8009DC7C(void*);
extern "C" void fn_800975B4(void*);
extern "C" void fn_800937CC(void*);
extern "C" void fn_80087A54(void*);
extern "C" void fn_8000C6A0(void*);
extern "C" void fn_8000AA5C(void*);
extern "C" void fn_8005E198(void*);
extern "C" void fn_8005C7FC(void*);
extern "C" void fn_8007CDE8(void*);
extern "C" void fn_8009F578(void*);
extern "C" void fn_80050EB8(void*);
extern "C" void fn_80062E24(void*);
extern "C" void fn_8008E9C8(void*);
extern "C" void fn_800198C4(void*);
extern "C" void fn_800B61DC(void*);
extern "C" void fn_800C0934(void*);
extern "C" void fn_800C440C(void*);
extern "C" void fn_80019DD0(void*);
extern "C" void fn_800C91BC(void*);
extern "C" void fn_801D68D4();
extern "C" void fn_801F9DA4();
extern "C" void fn_800C77BC(void*);
extern "C" void fn_801DA94C();
extern "C" void fn_8001A308(void*);
extern "C" void fn_80064D30(void*);
extern "C" void fn_8004AF2C(void*);
extern "C" void fn_8004B030(void*);
extern "C" void fn_8005090C(void*, int);
extern "C" int fn_800197A4();
extern "C" void* fn_800C5E84(unsigned long);
extern "C" void fn_800C63E4(void*);
extern "C" void fn_800D68F8();
extern "C" void fn_800D972C();
extern "C" void fn_801E33B0();
extern "C" void fn_8006D460(void*);
extern "C" void fn_801E388C();
extern "C" void fn_801DA92C();
extern "C" void fn_801E3408();
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
static rmt::Vector s_unkVector0 = rmt::Vector(0.0f, 1.0f, 0.0f);
static UnkHandle4 s_unkHandle = UnkHandle4();
static rmt::Vector s_unkVector1 = rmt::Vector(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2 = rmt::Vector(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

extern "C" {
unsigned char lbl_802A8C94; // quit request
UnkVirtual* lbl_802A8C98;   // "always.rcf"
}

// 0x800132D8
GameLoop::GameLoop()
    : m_mode(1), m_savedMode(0), m_slowFrames(0), m_maxDelta(20), m_delta(0), m_state(1),
      m_prevState(1), m_frameTime(0), m_dvd(0), m_frameCount(0), m_lastTime(0) {}

// 0x80013370
GameLoop::~GameLoop() {}

// 0x800133E8
// NONMATCHING: register swap r29/r30 around operator new(0x150) and FlowServer ctor reloc names only
void GameLoop::Init() {
    m_simFlow = new FlowServer;
    m_frameFlow = new FlowServer;
    fn_8005A09C(lbl_8026A700);
    fn_801DA90C(150, 100, 0);
    fn_801E3854();
    fn_800C7070(lbl_8027ACC0);
    fn_801DA9AC(&lbl_802A8C98, "always.rcf", 0, 0, 0);
    lbl_802A8C98->vf24();
    fn_801DA98C(&m_dvd, "DVD:", 1, 0);
    ((UnkVirtual*)m_dvd)->vf3C();
    {
        void* p = operator new(0x150);
        if (p) {
            fn_8011FC90(p);
        }
        lbl_802A8CFC = p;
    }
    lbl_80269DA4.fn_80017634(false);
    fn_8006D238(lbl_8026A0A0);
    lbl_8026A11C.fn_80005AA0();
    fn_8004F034(lbl_8026A170);
    fn_8004FADC(lbl_8026A194);
    fn_80049FB4(&lbl_8026A1E4);
    fn_8004D9A4(lbl_8026A260);
    fn_8004CE60(&lbl_8026A2CC);
    fn_80090DB0(lbl_8026A304);
    fn_8007B5E0(lbl_8026A41C);
    fn_80097FD8(lbl_8026A434);
    fn_8009AE68(lbl_8026A4B8);
    fn_8009DC7C(&lbl_8026A538);
    fn_800975B4(lbl_8026ABDC);
    fn_800937CC(lbl_8026ABF0);
    fn_80087A54(lbl_8026AD20);
    fn_8000C6A0(lbl_8026A564);
    fn_8000AA5C(lbl_8026A5A4);
    fn_8005E198(lbl_8026A6E8);
    fn_8005C7FC(lbl_8026A92C);
    fn_8007CDE8(lbl_8026A9CC);
    for (int i = 0; i < 2; i++) {
        fn_8009F578(&lbl_8026AA48[i]);
    }
    fn_80050EB8(lbl_8026AAB4);
    fn_80062E24(lbl_8026AD44);
    fn_8008E9C8(&lbl_8026AD9C);
    fn_800198C4(lbl_8026AE08);
    for (int j = 0; j < 2; j++) {
        fn_800B61DC(&lbl_8026AE20[j]);
    }
    fn_800C0934(lbl_8026B408);
    fn_800C440C(lbl_80276FD8);
    fn_80019DD0(lbl_802778AC);
    fn_800C91BC(lbl_8027ADAC);
    RegisterSimFlow();
    RegisterFrameFlow();
    ResetState(0x8000, false);
}

// 0x800136D4
void GameLoop::RegisterSimFlow() {
    int id;
    m_simFlow->Add((FlowClient*)lbl_8026A5A4, 7, 0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A0A0, 7, 0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A564, 7, 0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A92C, 7, 0, 0, &id);
    m_simFlow->Add(&lbl_8026AD9C, 7, 0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A170, 7, 0x13F0, 0, &id);
    m_simFlow->Add(&lbl_8026A1E4, 7, 0xFFFFFFFD, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A194, 7, 0xFFFFFFFF, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8027AD74, 7, 0x10000, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A260, 7, 0x480C, 0, &id);
    m_simFlow->Add(&lbl_8026A2CC, 7, 0x480C, 0, &id);
    m_simFlow->Add((FlowClient*)&lbl_8026A11C, 7, 0xFFFFF7FF, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A304, 7, 0x7B0, 0, &id);
    for (int i = 0; i < 4; i++) {
        m_simFlow->Add((FlowClient*)&lbl_8026AE9C[i], 7, 0x13B0, i, &id);
    }
    m_simFlow->Add((FlowClient*)lbl_8026A6D8, 7, 0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A41C, 7, 0x20, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A9CC, 7, 0x3B0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A434, 7, 0x3A0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026A4B8, 7, 0x3B0, 0, &id);
    m_simFlow->Add(&lbl_8026A538, 7, 0x13F0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026ABDC, 7, 0x20, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026ABF0, 7, 0x230, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026AD20, 7, 0x20, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8026AD44, 7, 0x3B0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_80276FD8, 7, 0x13F0, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8027ACC0, 7, 0xFFFFFFFF, 0, &id);
    m_simFlow->Add((FlowClient*)lbl_8027AD34, 7, 0x8000, 0, &id);
}

// 0x80013AB0
void GameLoop::RegisterFrameFlow() {
    int id;
    m_frameFlow->Add((FlowClient*)lbl_8026A700, 7, 0xFFFE17FD, 0, &id);
    m_frameFlow->Add((FlowClient*)lbl_8026ADCC, 7, 0x4002, 0, &id);
}

// 0x80013B1C
void GameLoop::ParseArg(const char* arg) {
    if (fn_80100CD8(arg, "-M") == 0) {
        lbl_802A8D04 = true;
    } else if (fn_80100CD8(arg, "-S") == 0) {
        lbl_802A8D05 = true;
    } else if (fn_80100CD8(arg, "-SD") == 0) {
        lbl_802A8D06 = true;
    } else if (fn_80100CD8(arg, "-MV") == 0) {
        lbl_802A8D0A = true;
    } else if (fn_80100CD8(arg, "-QF") == 0) {
        lbl_802A8D07 = true;
    } else if (fn_80100CD8(arg, "-QV") == 0) {
        lbl_802A8D08 = true;
    } else if (fn_80100CD8(arg, "-FE") == 0) {
        lbl_802A8D0B = true;
    } else if (fn_80100CD8(arg, "-QD") == 0) {
        lbl_802A8D09 = true;
    }
}

// 0x80013C40
#pragma dont_inline on
void GameLoop::Run() {
    m_startTime = fn_80018A7C();
    m_simTime = 0;
    while (lbl_802A8C94 != 1) {
        Update();
        Frame();
        fn_800C77BC(lbl_8027ACC0);
    }
}
#pragma dont_inline reset

// 0x80013CB0
int GameLoop::Frame() {
    fn_801D68D4();
    if (GetState() & 0x4002) {
        fn_801F9DA4();
    } else {
        fn_800C77BC(lbl_8027ACC0);
        fn_801DA94C();
        fn_800C77BC(lbl_8027ACC0);
        fn_8001A308(lbl_802778AC);
        if (lbl_802A9028) {
            fn_80064D30(lbl_802A9028);
        }
    }
    return 0;
}

#ifdef PORT
#include "port/mark.h"
#endif
// 0x80013D30
// NONMATCHING: register allocation of the case-1 temp and the mode switch
int GameLoop::Update() {
    unsigned int now = fn_80018A7C();
    if (m_mode == 3) {
        unsigned int behind = now - m_startTime - m_simTime;
        if (behind > m_maxDelta) {
            m_startTime = m_startTime + (behind - m_maxDelta);
        }
    }
    unsigned int target = now - m_startTime;
    m_numSims = 0;
    int maxTime = -1;
    while (m_simTime < target) {
        Frame();
        switch (m_mode) {
        case 1: {
            unsigned int d = target - m_simTime;
            if (d > m_maxDelta) {
                m_delta = m_maxDelta;
            } else {
                m_delta = d + 1;
            }
            break;
        }
        case 3:
            m_delta = m_maxDelta;
            break;
        case 2:
            m_delta = target - m_simTime;
            break;
        }
        unsigned int start = fn_80018A7C();
        m_simTime += m_delta;
        unsigned int dt = m_delta;
        if (lbl_80269DA4.fn_80017A8C(0x200) && (GetState() & 0x1A0)) {
            dt >>= 1;
        }
#ifdef PORT
        g_portMark = 11;
        UpdateFlow(m_simFlow, dt, m_simTime >= target);
        g_portMark = 0;
#else
        UpdateFlow(m_simFlow, dt, m_simTime >= target);
#endif
        m_numSims++;
        m_frameCount++;
        int elapsed = fn_80018A7C() - start;
        if (elapsed > maxTime) {
            maxTime = elapsed;
        }
        if (m_savedMode == 0) {
            if (elapsed > 14 || (target > m_simTime && (int)(target - m_simTime) > 200)) {
                m_slowFrames++;
            } else {
                m_slowFrames = 0;
            }
        } else {
            if (elapsed <= 14) {
                m_slowFrames++;
            } else {
                m_slowFrames = 0;
            }
        }
        if (!lbl_802A8D09 && m_slowFrames >= 8) {
            if (m_savedMode == 0) {
                m_savedMode = m_mode;
                m_mode = 2;
            } else {
                m_mode = m_savedMode;
                m_savedMode = 0;
            }
            m_slowFrames = 0;
        }
        if (lbl_802A8D08) {
            m_mode = 2;
            m_slowFrames = 0;
        }
    }
    if (m_numSims > 0) {
        static unsigned int s_lastFrame = 0;
        m_frameDelta = fn_80018A7C() - s_lastFrame;
        s_lastFrame = fn_80018A7C();
        unsigned int dt = m_frameDelta;
        if (lbl_80269DA4.fn_80017A8C(0x200) && (GetState() & 0x1A0)) {
            dt >>= 1;
        }
        UpdateFlow(m_frameFlow, dt, 0);
        m_lastTime = 0;
    }
    if (m_numSims > 0) {
        m_frameTime = fn_80018A7C() - now;
    }
    return 0;
}

// 0x8001408C
void GameLoop::UpdateFlow(FlowServer* flow, unsigned int dt, int more) {
    static int s_input = 0;
    static FlowServer* s_inputFlow = 0;
    if (m_state == m_prevState) {
        flow->Update(GetState(), dt, more);
        return;
    }
    if (s_input == 0) {
        s_inputFlow = m_simFlow;
        s_input = FlowServer_MapButton(s_input);
    }
    if (s_inputFlow->HandleInput(s_input, m_prevState, m_state) == 1) {
        if (s_inputFlow == m_simFlow) {
            s_inputFlow = m_frameFlow;
        } else {
            if (s_input == 2) {
                if (!(m_prevState & 0x6008) && (m_state & 0x2008)) {
                    fn_8004AF2C(&lbl_8026A1E4);
                }
                if (!(m_prevState & 0x10) && (m_state & 0x10)) {
                    fn_8004B030(&lbl_8026A1E4);
                }
                FlowEvent e(m_prevState, m_state, 0, 0);
                lbl_80269D84.TriggerEvent(0, &e);
            }
            s_input = FlowServer_MapButton(s_input);
            if (s_input == 7) {
                FlowEvent e(m_prevState, m_state, 0, 0);
                s_inputFlow = 0;
                s_input = FlowServer_MapButton(s_input);
                m_prevState = m_state;
                lbl_80269D84.TriggerEvent(2, &e);
            } else {
                s_inputFlow = m_simFlow;
            }
        }
    }
    if (s_inputFlow) {
        flow->Update2(m_prevState, m_state, dt, more);
    }
}

// 0x800142AC
unsigned int GameLoop::GetState() {
    return m_state;
}

// 0x800142B4
void GameLoop::ResetState(unsigned int state, bool commit) {
    while (!m_stateStack.empty()) {
        m_stateStack.pop();
    }
    PushState(state, commit);
}

// 0x8001431C
void GameLoop::PushState(unsigned int state, bool commit) {
    m_stateStack.push(state);
    SetState(state, commit);
}

// 0x80014370
// NONMATCHING: inlined deque::back(): the target loads size before start and adds start + (size-1); only the r4/r5 choice differs
void GameLoop::PopState(bool commit) {
    m_stateStack.pop();
    SetState(m_stateStack.top(), commit);
}

// 0x80014400
unsigned int GameLoop::GetDelta() {
    unsigned int dt = m_frameDelta;
    if (lbl_80269DA4.fn_80017A8C(0x200) && (m_state & 0x1A0)) {
        dt >>= 1;
    }
    return dt;
}

// 0x80014460
void GameLoop::SetState(unsigned int state, bool commit) {
    if (state == 1 || m_state == m_prevState) {
        FlowEvent e(m_state, state, 0, 0, commit);
        lbl_80269D84.TriggerEvent(1, &e);
        m_state = state;
        if (commit) {
            m_prevState = state;
            lbl_80269D84.TriggerEvent(2, &e);
        }
    }
}

// 0x80014514
void GameLoop::fn_80014514(int base) {
    unsigned int now = fn_80018A7C();
    if (m_lastTime == 0) {
        m_lastTime = fn_80018A7C();
    }
    fn_8005090C(lbl_8026A194, base + (now - m_lastTime));
    fn_800C77BC(lbl_8027ACC0);
    m_lastTime = fn_80018A7C();
}

// 0x80014598
void GameLoopInfo::Display() {
    if (lbl_80269DA4.fn_80017A8C(0x4000000)) {
        int mode = lbl_80269D14.m_mode;
        unsigned int dt = lbl_80269D14.GetSimDelta();
        unsigned int frameTime = lbl_80269D14.m_frameTime;
        if (frameTime == 0) {
            frameTime = 1;
        }
        char buf[0x80];
        sprintf(buf, "Sim Time: %3d ms  %d Hz  FPS:d", dt, 1000 / dt, 1000 / frameTime);
        if (mode == 3) {
            fn_80100E48(buf, "  [degenerate, fixed]");
        }
        if (mode == 2) {
            fn_80100E48(buf, "  [degenerate, variable]");
        }
        Print(frameTime);
    }
    char unused[0x8]; // TODO: frame space of the original (inline slots, source unknown)
}

// 0x80014688
// NONMATCHING: Print: target frame 0x1B0 vs 0x118 (more stack temporaries for the tColour/handle locals)
void GameLoopInfo::Print(unsigned int frameTime) {
    char buf[0x80];
    sprintf(buf, "Particle count: %d", lbl_802A9960);
    (*fn_801402F0())->m_text->DrawText(buf, 400, 300, tColour(-1));
    strcpy(buf, "Game Loop Mode: ");
    switch (lbl_80269D14.m_mode) {
    case 1:
    case 3:
        fn_80100E48(buf, "Fixed");
        break;
    case 2:
        fn_80100E48(buf, "Variable");
        break;
    }
    (*fn_801402F0())->m_text->DrawText(buf, 400, 320, tColour(-1));
    sprintf(buf, "NumSims: %d  Delta: %d", lbl_80269D14.m_numSims, lbl_80269D14.GetSimDelta());
    (*fn_801402F0())->m_text->DrawText(buf, 400, 340, tColour(-1));
    strcpy(buf, "Mem Tracker: ");
    fn_80100E48(buf, "Off");
    (*fn_801402F0())->m_text->DrawText(buf, 400, 360, tColour(-1));

    static float s_fps = 0.0f;
    static float s_high = 0.0f;
    static float s_low = 999999.0f;
    static float s_avg = 0.0f;
    static int s_count = 0;
    s_count++;
    s_avg = s_avg * ((float)(s_count - 1) / (float)s_count) +
            (1000.0f / (float)frameTime) * (1.0f / (float)s_count);
    if (lbl_80269D14.m_state & 0x10) {
        s_high = 0.0f;
        s_low = 99999.0f;
    }
    if (s_count >= 10) {
        s_fps = s_avg;
        s_count = 0;
        if (s_fps > s_high) {
            s_high = s_fps;
        }
        if (s_fps < s_low) {
            s_low = s_fps;
        }
    }
    sprintf(buf, "FPS: %d H:%d L:%d", (int)s_fps, (int)s_high, (int)s_low);
    (*fn_801402F0())->m_text->DrawText(buf, 400, 380, tColour(-1));

    static int s_frames = 0;
    static int s_mem = 0;
    static int s_peak = 0;
    s_frames++;
    if (s_frames >= 25) {
        s_frames = 0;
        s_mem = fn_800197A4();
        if (lbl_80269D14.m_state & 0x10) {
            s_peak = 0;
        }
        if (s_mem > s_peak) {
            s_peak = s_mem;
        }
    }
    sprintf(buf, "Mem: %d", s_mem);
    (*fn_801402F0())->m_text->DrawText(buf, 400, 400, tColour(-1));
    sprintf(buf, "Peak: %d", s_peak);
    (*fn_801402F0())->m_text->DrawText(buf, 400, 420, tColour(-1));
}

static bool s_platformInit;

// 0x80014BE4
void* fn_80014BE4(unsigned long size) {
    if (!s_platformInit) {
        fn_80014C64();
    }
    return fn_800C5E84(size);
}

// 0x80014C24
void fn_80014C24(void* p) {
    if (!s_platformInit) {
        fn_80014C64();
    }
    fn_800C63E4(p);
}

// 0x80014C64
void fn_80014C64() {
    OSInit();
    fn_800D68F8();
    fn_800D972C();
    fn_801E33B0();
    s_platformInit = true;
}

// The original reaches ResetState through two inline levels from main (the target calls
// deque::empty and stack::push out of line there); the exact helpers are unknown.
inline void GameLoopExitState(GameLoop& loop) { loop.ResetState(1, false); }
inline void GameLoopShutdown(GameLoop& loop) {
    GameLoopExitState(loop);
    loop.m_simFlow->Broadcast(loop.m_prevState, loop.m_state);
    loop.m_frameFlow->Broadcast(loop.m_prevState, loop.m_state);
}

// 0x80014C98
int main(int argc, char** argv) {
    if (!s_platformInit) {
        fn_80014C64();
    }
    for (int i = 1; i < argc; i++) {
        lbl_80269D14.ParseArg(argv[i]);
    }
    lbl_802A8D08 = true;
    lbl_80269D14.Init();
    lbl_80269D14.Run();
    GameLoopShutdown(lbl_80269D14);
    fn_8006D460(lbl_8026A0A0);
    fn_801E388C();
    fn_801DA92C();
    fn_801E3408();
    return 0;
}

// @rename 0x80014E1C __sinit_GameLoopInfo_cpp

// (merged from game/GameLoopInfo_2.cpp): weak MSL instantiations (include/msl/deque, cdeque, stack)
// @rename 0x80014DE4 __ct__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorFRCQ33std36__cdeque<PCv,Q23std14allocator<PCv>>8iterator
// @rename 0x80014E00 __ct__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>14const_iteratorFRCQ33std36__cdeque<PCv,Q23std14allocator<PCv>>14const_iterator
// @rename 0x80014E70 __dt__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x80014ECC __vc__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FUl
// @rename 0x80014EF4 __mm__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorFv
// @rename 0x80014F34 __ct__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorFPQ23std36__cdeque<PCv,Q23std14allocator<PCv>>UlPPCv
// @rename 0x80014F44 __pp__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>14const_iteratorFv
// @rename 0x80014F80 pop_front__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x80014FB4 push_back__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FRCPCv
// @rename 0x80015218 reserve__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FUl
// @rename 0x800153E8 resize__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FUlPCv
// @rename 0x800155B0 __apl__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorFl
// @rename 0x8001568C __apl__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>14const_iteratorFl
// @rename 0x80015768 __ct__Q33std36__cdeque<PCv,Q23std14allocator<PCv>>14const_iteratorFPCQ23std36__cdeque<PCv,Q23std14allocator<PCv>>UlPCPCv
// @rename 0x80015778 swap__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FRQ23std36__cdeque<PCv,Q23std14allocator<PCv>>
// @rename 0x800157E4 do_assign<Q33std36__cdeque<PCv,Q23std14allocator<PCv>>8iterator>__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FQ33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorQ33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorQ23std20forward_iterator_tag
// @rename 0x80015A34 erase__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FQ33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorQ33std36__cdeque<PCv,Q23std14allocator<PCv>>8iterator
// @rename 0x80015D74 insert__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>FQ33std36__cdeque<PCv,Q23std14allocator<PCv>>8iteratorUlRCPCv
// @rename 0x80016710 max_size__Q23std36__cdeque<PCv,Q23std14allocator<PCv>>CFv
// @rename 0x8001672C empty__Q23std31deque<Ui,Q23std13allocator<Ui>>CFv
// @rename 0x80016740 tear_down__Q23std31deque<Ui,Q23std13allocator<Ui>>Fv
// @rename 0x80016900 pop_back__Q23std31deque<Ui,Q23std13allocator<Ui>>Fv
// @rename 0x80016A58 push_back__Q23std31deque<Ui,Q23std13allocator<Ui>>FRCUi
// @rename 0x80016C34 __ct__Q23std31deque<Ui,Q23std13allocator<Ui>>FRCQ23std31deque<Ui,Q23std13allocator<Ui>>
// @rename 0x80016E60 __ct__Q23std31deque<Ui,Q23std13allocator<Ui>>FRCQ23std13allocator<Ui>
// @rename 0x80016E88 grow_buf_back__Q23std31deque<Ui,Q23std13allocator<Ui>>FUlRQ23std36__cdeque<PCv,Q23std14allocator<PCv>>RUlUl
// @rename 0x80017088 make_iterator__Q23std31deque<Ui,Q23std13allocator<Ui>>CFUl
// @rename 0x800171A0 make_iterator__Q23std31deque<Ui,Q23std13allocator<Ui>>FUl
// @rename 0x800172B8 destroy__Q23std31deque<Ui,Q23std13allocator<Ui>>FQ33std31deque<Ui,Q23std13allocator<Ui>>8iteratorQ33std31deque<Ui,Q23std13allocator<Ui>>8iterator
// @rename 0x80017468 push__Q23std49stack<Ui,Q23std31deque<Ui,Q23std13allocator<Ui>>>FRCUi
// @rename 0x80017530 swap<PPCv>__3stdFRPPCvRPPCv
// @rename 0x80017544 swap<Ul>__3stdFRUlRUl
// @rename 0x80017558 swap<Q23std44__compressed_pair<Q23std14allocator<PCv>,Ul>>__3stdFRQ23std44__compressed_pair<Q23std14allocator<PCv>,Ul>RQ23std44__compressed_pair<Q23std14allocator<PCv>,Ul>
// @rename 0x80017488 __dt__12GameLoopInfoFv
// @rename 0x800174E4 __dt__11IRenderableFv
