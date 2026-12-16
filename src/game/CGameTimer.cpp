// The CGameTimer TU: .text 0x8007B550-0x8007B690, .data 0x802106E8-0x80210748 (no __sinit).
#include "game/CGameTimer.h"
#include "game/EventListener.h"

extern "C" EventManager lbl_80269D84;

// 0x8007B550
CGameTimer::CGameTimer() {
    m_running = false;
    m_countDown = false;
    m_paused = true;
    m_time = 0;
}

// 0x8007B584
CGameTimer::~CGameTimer() {}

// 0x8007B5E0
void CGameTimer::fn_8007B5E0() {}

// 0x8007B5E4
void CGameTimer::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int y,
                          unsigned int mask, int userData) {
    if (m_running == true) {
        if (m_countDown) {
            if (elapsed > m_time) {
                m_time = 0;
            } else {
                m_time -= elapsed;
            }
            if (m_time == 0) {
                m_running = false;
                lbl_80269D84.TriggerEvent(0x39, 0);
            }
        } else if (!m_paused) {
            m_time += elapsed;
        }
    }
}

// 0x8007B67C
void CGameTimer::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}

// 0x8007B680
void CGameTimer::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}

// 0x8007B684
bool CGameTimer::OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    return true;
}

// 0x8007B68C
void CGameTimer::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}
