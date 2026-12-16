#ifndef GAME_GAMELOOPINFO_H
#define GAME_GAMELOOPINFO_H

#include "game/CGameSettings.h"

#include "msl/stack"

class FlowServer;

// TODO(header): IRenderable (vtable 0x80205A94; its weak dtor 0x800174E4 is emitted in this TU)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

// The main loop: fixed/variable time-step simulation, the two FlowServers (simulation and
// frame) and the input-state stack. The global instance is lbl_80269D14 (defined in the
// CGameSettings TU). Named after the "Game Loop Mode" debug output that GameLoopInfo prints.
// size 0x64
class GameLoop {
public:
    GameLoop();
    ~GameLoop();
    void Init();
    void RegisterSimFlow();
    void RegisterFrameFlow();
    void ParseArg(const char* arg);
    void Run();
    int Frame();
    int Update();
    void UpdateFlow(FlowServer* flow, unsigned int dt, int more);
    unsigned int GetState();
    void ResetState(unsigned int state, bool commit);
    void PushState(unsigned int state, bool commit);
    void PopState(bool commit);
    unsigned int GetDelta();
    unsigned int GetSimDelta();
    void SetState(unsigned int state, bool commit);
    void fn_80014514(int base);

    unsigned int m_startTime;   // 0x0
    unsigned int m_simTime;     // 0x4
    int m_mode;                 // 0x8 1 = fixed, 2 = variable, 3 = fixed with catch-up limit
    int m_savedMode;            // 0xc
    int m_slowFrames;           // 0x10
    unsigned int m_maxDelta;    // 0x14
    unsigned int m_delta;       // 0x18
    unsigned int m_frameDelta;  // 0x1c
    int m_numSims;              // 0x20
    FlowServer* m_simFlow;      // 0x24
    FlowServer* m_frameFlow;    // 0x28
    unsigned int m_state;       // 0x2c
    unsigned int m_prevState;   // 0x30
    std::stack<unsigned int> m_stateStack; // 0x34
    unsigned int m_frameTime;   // 0x50
    void* m_dvd;                // 0x54
    unsigned int m_unk58;       // 0x58
    int m_frameCount;           // 0x5c
    unsigned int m_lastTime;    // 0x60
};

// Debug overlay showing the game loop's timings (global instance lbl_8026ABB0).
// size 0x2C
class GameLoopInfo : public IRenderable {
public:
    virtual void Display();
    void Print(unsigned int frameTime);

    unsigned char m_pad[0x28]; // 0x4
};

inline unsigned int GameLoop::GetSimDelta() {
    unsigned int dt = m_delta;
    if (lbl_80269DA4.fn_80017A8C(0x200) && (m_state & 0x1A0)) {
        dt >>= 1;
    }
    return dt;
}

void* fn_80014BE4(unsigned long size);
void fn_80014C24(void* p);
void fn_80014C64();

#endif
