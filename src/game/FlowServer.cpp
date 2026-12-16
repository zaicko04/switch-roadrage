// The FlowServer TU: .text 0x800127B0-0x800132D8, .data 0x80205948-0x80205980.
#include "game/FlowServer.h"
#include "game/EventListener.h"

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

// TODO(header): global EventManager (bss 0x80269D84, defined in the GameLoopInfo TU)
extern EventManager lbl_80269D84;
// end TODO(header)

// TODO(header): unknown per-frame helpers
extern "C" void** fn_801402F0();
#ifdef PORT
// tPlatform::Yield (0x80140468) is a member: the original passes Get()'s result (r3) on as this.
extern "C" void fn_80140468(void** platform);
#define fn_80140468() fn_80140468(fn_801402F0())
#else
extern "C" void fn_80140468();
#endif
extern "C" void fn_801DA94C();
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle4 s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

int FlowServer::s_nextId;

// 0x800127B0
FlowServer::FlowServer() {
    for (int i = 0; i < 16; i++) {
        m_tails[i] = 0;
        m_heads[i] = 0;
    }
    m_extraHead = 0;
    m_extraTail = 0;
    m_curPriority = -1;
    m_cur = 0;
}

// 0x80012858
FlowServer::~FlowServer() {
    for (int i = 0; i <= 15; i++) {
        DeleteList(m_heads[i]);
    }
    DeleteList(m_extraHead);
}

// 0x800128F4
bool FlowServer::Add(FlowClient* client, int priority, unsigned int mask, int userData, int* outId) {
    *outId = -1;
    if (priority < 0 || priority > 15) {
        return false;
    }
    Node* n = new Node;
    n->id = s_nextId++;
#ifdef PORT
    n->registered = client;
    client = (FlowClient*)port_task_base(client);
#endif
    n->client = client;
    n->mask = mask;
    n->userData = userData;
    n->next = 0;
    *outId = n->id;
    if (mask == 0) {
        if (m_extraHead == 0) {
            m_extraTail = n;
            m_extraHead = n;
        } else {
            m_extraTail->next = n;
            m_extraTail = n;
        }
    } else {
        if (m_heads[priority] == 0) {
            m_tails[priority] = n;
            m_heads[priority] = n;
        } else {
            m_tails[priority]->next = n;
            m_tails[priority] = n;
        }
    }
    return true;
}

// 0x800129E8
bool FlowServer::Remove(unsigned int id) {
    Node* n;
    Node* prev;
    for (int i = 0; i < 16; i++) {
        prev = 0;
        for (n = m_heads[i]; n; prev = n, n = n->next) {
            if (n->id == id) {
                if (prev) {
                    prev->next = n->next;
                }
                if (n == m_heads[i]) {
                    m_heads[i] = n->next;
                }
                if (n == m_tails[i]) {
                    m_tails[i] = prev;
                }
                delete n;
                return true;
            }
        }
    }
    Node* n2 = m_extraHead;
    Node* prev2 = 0;
    for (; n2; prev2 = n2, n2 = n2->next) {
        if (n2->id == id) {
            if (prev2) {
                prev2->next = n2->next;
            }
            if (n2 == m_extraHead) {
                m_extraHead = n2->next;
            }
            if (n2 == m_extraTail) {
                m_extraTail = prev2;
            }
            delete n2;
            return true;
        }
    }
    return false;
}

// 0x80012B08
FlowClient* FlowServer::Find(unsigned int id) {
    Node* n;
    for (int i = 0; i < 16; i++) {
        for (n = m_heads[i]; n; n = n->next) {
            if (n->id == id) {
#ifdef PORT
                return n->registered;
#endif
                return n->client;
            }
        }
    }
    for (n = m_extraHead; n; n = n->next) {
        if (n->id == id) {
#ifdef PORT
            return n->registered;
#endif
            return n->client;
        }
    }
    return 0;
}

// 0x80012CC8
#ifdef PORT
#include "port/platform.h"
#include "port/mark.h"
extern "C" const char* port_flow_client_name(FlowClient* c); // cDrawObject.cpp
// TEMP perf probe (PORT_PHASES=1): time per flow client class (inclusive), dumped by cRenderEngine.
extern "C" int port_phases_on(void);
static struct { const void* vt; FlowServer* srv; const char* name; unsigned long long us; unsigned calls; } s_fc[128];
extern "C" void port_phases_dump_flow(double frames) {
    for (int i = 0; i < 128 && s_fc[i].vt; i++) {
        if (s_fc[i].us / frames >= 30.0) {
            port_log("[phases]   flow %p %s: %.2f (%.1f calls)", (void*)s_fc[i].srv, s_fc[i].name, s_fc[i].us / frames / 1000.0, s_fc[i].calls / frames);
        }
        s_fc[i].us = 0;
        s_fc[i].calls = 0;
    }
}
static void PortFlowNote(FlowServer* srv, FlowClient* c, unsigned long long t0) {
    const void* vt = *(const void* const*)c;
    int i = 0;
    while (i < 127 && s_fc[i].vt && (s_fc[i].vt != vt || s_fc[i].srv != srv)) {
        i++;
    }
    if (!s_fc[i].vt) {
        s_fc[i].vt = vt;
        s_fc[i].srv = srv;
        s_fc[i].name = port_flow_client_name(c);
    }
    s_fc[i].us += port_time_us() - t0;
    s_fc[i].calls++;
}
#endif
void FlowServer::Update(unsigned int mask, int x, int y) {
#ifdef PORT
    if (port_phases_on()) {
        for (int i = 15; i >= 0; i--) {
            for (Node* n = m_heads[i]; n; n = n->next) {
                if (n->mask & mask) {
                    unsigned long long t0 = port_time_us();
                    FlowClient* c = n->client;
                    c->OnUpdate(this, n->id, x, y, mask, n->userData);
                    PortFlowNote(this, c, t0);
                }
            }
        }
        return;
    }
    // PORT_MARKS: the clients of the two top-level flows (sim 11, frame 0) get ids 32..55.
    unsigned char outer = g_portMark;
    if (outer == 11 || outer == 0) {
        static const void* s_mk[24];
        for (int i = 15; i >= 0; i--) {
            for (Node* n = m_heads[i]; n; n = n->next) {
                if (n->mask & mask) {
                    FlowClient* c = n->client;
                    const void* vt = *(const void* const*)c;
                    int mi = 0;
                    while (mi < 23 && s_mk[mi] && s_mk[mi] != vt) {
                        mi++;
                    }
                    if (!s_mk[mi]) {
                        s_mk[mi] = vt;
                        port_log("[markname] %d %s%s", 32 + mi, outer ? "sim " : "frame ", port_flow_client_name(c));
                    }
                    g_portMark = (unsigned char)(32 + mi);
                    c->OnUpdate(this, n->id, x, y, mask, n->userData);
                    g_portMark = outer;
                }
            }
        }
        return;
    }
#endif
    for (int i = 15; i >= 0; i--) {
        for (Node* n = m_heads[i]; n; n = n->next) {
            if (n->mask & mask) {
                n->client->OnUpdate(this, n->id, x, y, mask, n->userData);
            }
        }
    }
}

// 0x80012D5C
void FlowServer::Update2(unsigned int a, unsigned int b, int x, int y) {
    for (int i = 15; i >= 0; i--) {
        for (Node* n = m_heads[i]; n; n = n->next) {
            if (n->mask & (a | b)) {
                n->client->OnUpdate2(this, n->id, x, y, a, b, n->userData);
                fn_801402F0();
                fn_80140468();
                fn_801DA94C();
            }
        }
    }
}

// 0x80012E08
int FlowServer::HandleInput(int ev, int x, int y) {
    if (m_curPriority < 0) {
        switch (ev) {
        case 2:
        case 3:
        case 4:
            m_cur = m_extraHead;
            m_curPriority = 16;
            break;
        case 1:
        case 5:
        case 6:
            m_cur = m_heads[15];
            m_curPriority = 15;
            break;
        }
        if (m_cur) {
            FlowEvent e(x, y, ev, m_cur);
            lbl_80269D84.TriggerEvent(3, &e);
        }
    }
    int result = 1;
    Node* cur = m_cur;
    if (cur) {
        switch (ev) {
        case 1:
        case 2:
            if (!(x & 1)) {
                cur->client->OnInput1(this, cur->id, x, y, cur->userData);
                fn_801402F0();
                fn_80140468();
                fn_801DA94C();
            }
            break;
        case 3:
        case 5:
            if (!(y & 1)) {
                cur->client->OnInput3(this, cur->id, x, y, cur->userData);
                fn_801402F0();
                fn_80140468();
                fn_801DA94C();
            }
            break;
        case 4:
        case 6:
            if (!(y & 1)) {
                result = cur->client->OnInput4(this, cur->id, x, y, cur->userData);
                fn_801402F0();
                fn_80140468();
                fn_801DA94C();
            }
            break;
        }
    }
    if (result == 1) {
        if (m_cur == 0) {
            if ((unsigned int)(ev - 2) <= 2) {
                m_curPriority = -1;
                result = 1;
            } else {
                m_curPriority--;
                if (m_curPriority < 0) {
                    result = 1;
                } else {
                    m_cur = m_heads[m_curPriority];
                    if (m_cur) {
                        FlowEvent e(x, y, ev, m_cur);
                        lbl_80269D84.TriggerEvent(3, &e);
                    }
                    result = 0;
                }
            }
        } else {
            FlowEvent e(x, y, ev, m_cur);
            lbl_80269D84.TriggerEvent(4, &e);
            m_cur = m_cur->next;
            if (m_cur) {
                FlowEvent e2(x, y, ev, m_cur);
                lbl_80269D84.TriggerEvent(3, &e2);
            }
            result = 0;
        }
    }
    return result;
}

// 0x800130DC
void FlowServer::Broadcast(unsigned int x, int y) {
    Node* n;
    for (n = m_extraHead; n; n = n->next) {
        n->client->OnInput1(this, n->id, x, y, n->userData);
    }
    for (int i = 15; i >= 0; i--) {
        for (n = m_heads[i]; n; n = n->next) {
            if (!(x & 1)) {
                n->client->OnInput1(this, n->id, x, y, n->userData);
            }
        }
    }
}

// 0x800131A4
void FlowServer::DeleteList(Node* node) {
    if (node) {
        DeleteList(node->next);
        delete node;
    }
}

// 0x80013234
int FlowServer_MapButton(unsigned int button) {
    switch (button) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 3;
    case 3:
        return 4;
    case 4:
        return 5;
    case 5:
        return 6;
    case 6:
        return 7;
    case 7:
        return 0;
    default:
        return 7;
    }
}
// @rename 0x8001329C __sinit_FlowServer_cpp

// @data 0x802A8C8C s_nextId__10FlowServer
// @rename 0x800127B0 __ct__10FlowServerFv
// @rename 0x80012858 __dt__10FlowServerFv
// @rename 0x800128F4 Add__10FlowServerFP10FlowClientiUiiPi
// @rename 0x800129E8 Remove__10FlowServerFUi
// @rename 0x80012B08 Find__10FlowServerFUi
// @rename 0x80012CC8 Update__10FlowServerFUiii
// @rename 0x80012D5C Update2__10FlowServerFUiUiii
// @rename 0x80012E08 HandleInput__10FlowServerFiii
// @rename 0x800130DC Broadcast__10FlowServerFUii
// @rename 0x800131A4 DeleteList__10FlowServerFPQ210FlowServer4Node
// @rename 0x80013234 FlowServer_MapButton__FUi
