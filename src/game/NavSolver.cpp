// The NavSolver TU (class name unknown, see game/NavSolver.h): .text 0x8007BBD4-0x8007C7B8,
// .data 0x80210830-0x80210894 ("Locators", the solve-time message; the 15-int table at
// 0x80210858 may belong to the CNavManager TU), .sdata 0x802A2688 ("NAV"), .bss 0x8027BCF8,
// .sbss 0x802A90A8.
// UNIT-NOTE: the TU ends with its __sinit (0x8007C73C) and the weak NavEdge::~NavEdge at
// 0x8007C778, which the provisional unit game/CNavManager.cpp currently starts with; the
// CNavManager TU really starts at 0x8007C7B8.
#include "game/NavSolver.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" float sqrtf(float x);
int fn_80018A7C(); // milliseconds timer (CGameSettings TU)

// TODO(header): Pure3D stand-ins (tEntity, inventory sections and their iterator, context)
class tRefCounted {
public:
    virtual ~tRefCounted();
    int m_refCount; // 0x4
};

class tEntity : public tRefCounted {
public:
    unsigned long long m_uid; // 0x8
    unsigned long long GetUID() const { return m_uid; }
};

struct tEntityTable;
struct tEntityTableIterator {
    unsigned char m_pad0[0x8];
};
extern "C" void fn_801471C8(tEntityTableIterator* self, tEntityTable* table); // ctor
extern "C" void fn_801471E8(tEntityTableIterator* self, short flags);         // dtor
extern "C" tEntity* fn_8014723C(tEntityTableIterator* self);                  // First
extern "C" tEntity* fn_80147264(tEntityTableIterator* self);                  // Next

class tInventory : public tRefCounted {
public:
    unsigned char m_pad8[0x4];
    int m_current;                  // 0xC
    unsigned char m_pad10[0x48];
    tEntityTable* m_sections[1];    // 0x58
};
extern "C" void fn_80150674(tInventory* inv, const char* name); // push current section
extern "C" void fn_80150754(tInventory* inv);                   // pop current section

struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tContext* p3dContext() { return *fn_801402F0(); }
// end TODO(header)

// TODO(header): Locator (game), NAVGraph (game/NAVGraph.cpp)
class Locator : public tEntity {
public:
    virtual unsigned int GetFlags(); // 0xC
    unsigned char m_pad10[0x4];
    rmt::Vector m_position; // 0x14
};

struct NAVGraphEdge {
    Locator* m_from; // 0x0
    Locator* m_to;   // 0x4
};
class NAVGraph : public tEntity {
public:
    NAVGraphEdge* m_edges;   // 0x10
    unsigned int m_count;    // 0x14
};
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

// 0x8007BBD4
NavEdge::NavEdge() {
    m_from = 0;
    m_to = 0;
}

// 0x8007BBE4
NavSolver::NavSolver() {
    m_directed = false;
    m_start = 0;
    m_end = 0;
}

// 0x8007BC3C
NavSolver::~NavSolver() {
    Clear();
}

// 0x8007BCBC
// NONMATCHING: frame 0x178 vs 0xc0 (the stack slots of the inlined list/inventory helpers are not reproduced); register allocation of the two loops differs
void NavSolver::Build() {
    Clear();

    fn_80150674(p3dContext()->m_inventory, "Locators");
    tInventory* inventory = p3dContext()->m_inventory;
    tEntityTableIterator it;
    fn_801471C8(&it, inventory->m_sections[inventory->m_current]);
    for (tEntity* entity = fn_8014723C(&it); entity != 0; entity = fn_80147264(&it)) {
        Locator* locator = (Locator*)entity;
        if (locator->GetFlags() & 0x21230) {
            NavNode* node = new NavNode(locator);
            m_nodes.push_back((Scrooby::Drawable*&)node);
        }
    }
    fn_80150754(p3dContext()->m_inventory);

    fn_80150674(p3dContext()->m_inventory, "NAV");
    tInventory* inventory2 = p3dContext()->m_inventory;
    tEntityTableIterator it2;
    fn_801471C8(&it2, inventory2->m_sections[inventory2->m_current]);
    for (NAVGraph* graph = (NAVGraph*)fn_8014723C(&it2); graph != 0;
         graph = (NAVGraph*)fn_80147264(&it2)) {
        NAVGraphEdge* src = graph->m_edges;
        NavEdge* edges = new NavEdge[graph->m_count];
        m_edgeArrays.push_back((Scrooby::Drawable*&)edges);
        for (unsigned int i = 0; i < graph->m_count; i++) {
            NavNode* from = FindNode(src->m_from->m_uid);
            NavNode* to = FindNode(src->m_to->m_uid);
            NavEdge* edge = &edges[i];
            edge->m_from = from;
            edge->m_to = to;
            from->m_edges.push_back((Scrooby::Drawable*&)edge);
            to->m_edges.push_back((Scrooby::Drawable*&)edge);
            src++;
        }
    }
    fn_80150754(p3dContext()->m_inventory);
    fn_801471E8(&it2, -1);
    fn_801471E8(&it, -1);
}

// 0x8007BF8C
// NONMATCHING: first loop's end() temporary at 0x54 vs 0x4c (frame size right) and r29/r30 swapped for the node; second loop hoists &m_edgeArrays.end_ in the target
void NavSolver::Clear() {
    for (NavPtrIterator it = NavOps(m_nodes).begin(); it != NavOps(m_nodes).end(); ++it) {
        delete NavDeref<NavNode>(it);
    }
    m_nodes.clear();
    for (NavPtrIterator it2 = NavOps(m_edgeArrays).begin(); it2 != NavOps(m_edgeArrays).end(); ++it2) {
        delete[] (NavEdge*&)*it2;
    }
    m_edgeArrays.clear();
    m_start = 0;
    m_end = 0;
}

// 0x8007C080
// NONMATCHING: frame 0x140 vs 0x128, end() temporaries at 0x5c/0x78 vs 0x74/0x94; code otherwise identical
void NavSolver::SetStart(unsigned long long uid) {
    if (m_start == 0 || uid != m_start->m_locator->GetUID()) {
        int startTime = fn_80018A7C();
        ResetNodes();
        for (NavPtrIterator it = NavOps(m_nodes).begin(); it != NavOps(m_nodes).end(); ++it) {
            NavNode* node = NavDeref<NavNode>(it);
            if (uid == node->m_locator->GetUID()) {
                node->m_dist = 0.0f;
                m_start = node;
            } else {
                node->m_dist = 3.4028235e38f;
            }
        }
        for (unsigned int i = 0; i < m_nodes.size(); i++) {
            NavNode* node = GetClosestUnvisited();
            node->m_visited = true;
            Relax(node);
        }
        int endTime = fn_80018A7C();
        char buf[128];
        sprintf(buf, "$$$$$$$ Solve Time: %d\n", endTime - startTime);
    }
}

// 0x8007C1A8
// NONMATCHING: frame 0x48 vs 0x38 (GetUID() adds 0x18; 0x10 of inline temporaries still missing); code identical
void NavSolver::SetEnd(unsigned long long uid) {
    if (m_end == 0 || uid != m_end->m_locator->GetUID()) {
        m_end = FindNode(uid);
    }
}

// 0x8007C204
int NavSolver::GetRouteLength() {
    if (m_end->m_prev) {
        NavNode* node = m_end;
        int count = 0;
        NavNode* next;
        do {
            next = node->m_prev;
            count++;
            node = next;
        } while (next);
        return count;
    }
    return 2;
}

// 0x8007C23C
// NONMATCHING: frame 8 bytes larger in the original (return-value temporary)
rmt::Vector NavSolver::GetRoutePoint(int index) {
    return GetRouteLocator(index)->m_position;
}

// 0x8007C288
Locator* NavSolver::GetRouteLocator(int index) {
    NavNode* node = m_end;
    for (int i = 0; i < index; i++) {
        if (node->m_prev == 0) {
            return m_start->m_locator;
        }
        node = node->m_prev;
    }
    return node->m_locator;
}

// 0x8007C2C0
float NavSolver::GetEndDistance() {
    return GetDistance(m_end->m_locator->GetUID(), false);
}

// 0x8007C2F4
// NONMATCHING: frame 0x60 vs 0x28 and float register order (an inline rmt::Vector helper not reproduced)
float NavSolver::GetDistance(unsigned long long uid, bool direct) {
    NavNode* node = FindNode(uid);
    float dist = node->m_dist;
    if (direct == true && dist > 1000000.0f) {
        rmt::Vector& a = m_start->m_locator->m_position;
        rmt::Vector& b = node->m_locator->m_position;
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        float dz = a.z - b.z;
        return sqrtf(dx * dx + dy * dy + dz * dz);
    }
    return dist;
}

// 0x8007C394
bool NavSolver::GetStartPosition(rmt::Vector* out) {
    if (m_start) {
        rmt::Vector& p = m_start->m_locator->m_position;
        out->x = p.x;
        out->y = p.y;
        out->z = p.z;
        return true;
    }
    return false;
}

// 0x8007C3CC
void NavSolver::ResetNodes() {
    for (NavPtrIterator it = NavOps(m_nodes).begin(); it != NavOps(m_nodes).end(); ++it) {
        NavNode* node = NavDeref<NavNode>(it);
        node->m_visited = false;
        node->m_prev = 0;
    }
}

// 0x8007C438
// NONMATCHING: frame 0x90 vs 0x80, end() temporary 0x4c vs 0x5c (some inline temporaries in the uid compare not reproduced); code identical
NavNode* NavSolver::FindNode(unsigned long long uid) {
    for (NavPtrIterator it = NavOps(m_nodes).begin(); it != NavOps(m_nodes).end(); ++it) {
        NavNode* node = NavDeref<NavNode>(it);
        if (uid == node->m_locator->GetUID()) {
            return node;
        }
    }
    return 0;
}

// 0x8007C4CC
NavNode* NavSolver::GetClosestUnvisited() {
    NavNode* best = 0;
    for (NavPtrIterator it = NavOps(m_nodes).begin(); it != NavOps(m_nodes).end(); ++it) {
        NavNode* node = NavDeref<NavNode>(it);
        if (node->IsVisited() == false) {
            if (best == 0) {
                if (node->GetDist() <= 3.4028235e38f) {
                    best = node;
                }
            } else if (node->GetDist() < best->GetDist()) {
                best = node;
            }
        }
    }
    return best;
}

// 0x8007C580
// NONMATCHING: frame 0xf8 vs 0xa0, end() temporary 0x48 vs 0x90; the target also hoists &node->m_edges.end_ (r27) out of the loop
void NavSolver::Relax(NavNode* node) {
    for (NavPtrIterator it = NavOps(node->m_edges).begin(); it != NavOps(node->m_edges).end(); ++it) {
        NavEdge* edge = NavDeref<NavEdge>(it);
        NavNode* to = edge->m_to;
        if (to == node) {
            NavNode* from = edge->m_from;
            if (!from->m_visited) {
                rmt::Vector d(to->m_locator->m_position);
                rmt::Vector* pd = &d;
                pd->Sub(from->m_locator->m_position);
                float dist = node->m_dist + pd->Magnitude();
                if (from->m_dist > dist) {
                    from->m_dist = dist;
                    from->m_prev = node;
                }
            }
        } else if (!m_directed && edge->m_from == node && !to->m_visited) {
            rmt::Vector d(to->m_locator->m_position);
            rmt::Vector* pd = &d;
            pd->Sub(edge->m_from->m_locator->m_position);
            float dist = node->m_dist + pd->Magnitude();
            if (to->m_dist > dist) {
                to->m_dist = dist;
                to->m_prev = node;
            }
        }
    }
}

// @rename 0x8007C73C __sinit_NavSolver_cpp
// @rename 0x8007C778 __dt__7NavEdgeFv

// Shared weak std::list<T*> implementation (__list_imp<const void*>, include/msl/list):
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
