#ifndef GAME_NAVGRAPH_H
#define GAME_NAVGRAPH_H

#include "pure3d/tEntity.h"

class TriggerLocator;

// One edge of the navigation graph: the two trigger locators it joins.
struct NAVEdge {
    TriggerLocator* m_from; // 0x0
    TriggerLocator* m_to;   // 0x4
};

// The navigation graph loaded from a NAV chunk (0x1006). vtable 0x80210B68, size 0x18
class NAVGraph : public tEntity {
public:
    NAVGraph() : m_edges(0), m_count(0) {}
    virtual ~NAVGraph() {
        if (m_edges) {
            delete[] m_edges;
        }
    }
    void SetEdges(NAVEdge* edges, unsigned int count);

    NAVEdge* m_edges;     // 0x10
    unsigned int m_count; // 0x14
};

#endif
