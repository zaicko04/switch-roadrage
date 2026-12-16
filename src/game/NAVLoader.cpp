// UNIT-NOTE: the NAVLoader TU is .text 0x8007F2EC-0x8007F8AC. Its first function, the
// NAVLoader ctor 0x8007F2EC, is the provisional unit pure3d/tChunkHandler.cpp (not mine, so it
// is defined here without an address). Then this unit (0x8007F334-0x8007F7C8), the __sinit
// (game/unk_8007F7C8.cpp), the weak NAVGraph dtor (game/NAVGraph.cpp) and the weak
// tSafeEntityCaster<TriggerLocator>::Cast 0x8007F878 (pure3d/tSafeEntityCaster_TriggerLocator_.cpp).
// .data 0x80210A7C-0x80210BD0, .sdata 0x802A2734-0x802A2774, .bss 0x8027BD78, .sbss 0x802A9118.
#define PURE3D_SAFECASTER_CTOR_OUTOFLINE
#define PURE3D_P3DCONTEXT_GAME_FORM
#include "game/NAVLoader.h"

#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

inline tInventory* p3dInventory() {
    tInventory* inventory = p3dContext()->m_inventory;
    return inventory;
}
template <class T>
inline T* p3dFind(const char* name) {
    return p3dInventory()->tEntityStore::Find<T>(name);
}

#include "game/Locator.h"

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector and an unknown 8-byte type whose ctor sets its first word to -1
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// The ctor is the provisional unit pure3d/tChunkHandler.cpp.
// 0x8007F2EC
NAVLoader::NAVLoader() {}

// 0x8007F334
NAVLoader::~NAVLoader() {}

// 0x8007F3A8
// NONMATCHING: register allocation only (file/locator buffer vs inventory/graph swap)
int NAVLoader::Load(tChunkFile* file, tEntityStore* store) {
    tInventory* inventory = p3dInventory();
    NAVGraph* graph = new NAVGraph;
    char name[256];
    file->GetPString(name);
    fn_80146EEC(graph, name);

    unsigned int count = file->GetLong();
    NAVEdge* edges = new NAVEdge[count];
    NAVEdge* edge = edges;
    for (unsigned int i = 0; i < count; i++) {
        char locator[256];
        file->GetPString(locator);
        edge->m_from = p3dFind<TriggerLocator>(locator);
        file->GetPString(locator);
        edge->m_to = p3dFind<TriggerLocator>(locator);
        edge++;
    }
    graph->SetEdges(edges, count);
    graph->m_count = count;
    delete[] edges;

    inventory->PushSection("NAV");
    inventory->Store(graph);
    inventory->PopSection();
    return 0;
}

// 0x8007F604
bool NAVLoader::CheckChunkID(unsigned int id) {
    return id == 0x1006;
}

// 0x8007F614
void NAVGraph::SetEdges(NAVEdge* edges, unsigned int count) {
    if (m_edges) {
        delete[] m_edges;
    }
    m_edges = new NAVEdge[count];
    for (unsigned int i = 0; i < count; i++) {
        m_edges[i] = edges[i];
    }
}

// @rename 0x8007F7C8 __sinit_NAVLoader_cpp
// @rename 0x8007F804 __dt__8NAVGraphFv
// @rename 0x8007F878 Cast__35tSafeEntityCaster<14TriggerLocator>FP7tEntity
