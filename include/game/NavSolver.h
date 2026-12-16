#ifndef GAME_NAVSOLVER_H
#define GAME_NAVSOLVER_H

#include "msl/list"

// The class name is not known (no RTTI, no strings naming it); "NavSolver" comes from the
// "Solve Time" message it prints. It is embedded in CNavManager at +0xC.

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

namespace Scrooby {
class Drawable;
}
class Locator;

// The pointer list instance: the target calls the same weak std::list functions as
// CGuiScreenCredits / cGridManager (ctor 0x80039838, insert 0x8003976C, clear 0x800396F4), so
// the element type must be the same pointer type.
typedef std::list<Scrooby::Drawable*> NavPtrList;

// TODO(header): a local model of the list<T*> iterator. In the target, end() in a loop condition
// calls the iterator(node*) constructor out of line (0x800396EC, weak, kept in the
// CGuiScreenCredits TU); CW does the same here because the ctor is reached at the inline depth
// limit through NavListOps::end() -> __list_imp::end(). begin() keeps a named local, which gives
// ResetNodes' exact frame. NavListOps is a never-constructed view of NavPtrList.
typedef std::__list_imp<const void*, std::allocator<const void*> > NavBaseList;
struct NavPtrIterator : public NavBaseList::iterator {
    NavPtrIterator() {}
    NavPtrIterator(std::__list_node_base* n) : NavBaseList::iterator(n) {}
    NavPtrIterator(const NavBaseList::iterator& i) : NavBaseList::iterator(i) {}
    const void*& operator*() const { return ((NavBaseList::node*)node_)->value_; }
    NavPtrIterator& operator++() {
        node_ = node_->next_;
        return *this;
    }
    bool operator!=(const NavPtrIterator& x) const { return node_ != x.node_; }
};
struct NavListOps : public NavBaseList {
    NavListOps(); // never constructed: a view of NavPtrList
    NavPtrIterator begin() {
        NavPtrIterator it(this->end_.next_);
        return it;
    }
    NavPtrIterator end() { return NavBaseList::end(); }
};
inline NavListOps& NavOps(NavPtrList& list) { return (NavListOps&)list; }
template <class T>
inline T* NavDeref(const NavPtrIterator& it) {
    return (T*)*it;
}
// end TODO(header)

struct NavNode;

// An edge of the navigation graph (two nodes). Allocated in arrays, one per NAVGraph.
struct NavEdge {
    NavEdge();
    ~NavEdge() {}

    NavNode* m_from; // 0x0
    NavNode* m_to;   // 0x4
};

// A node of the navigation graph: one locator of the "Locators" inventory section.
// size 0x1C
struct NavNode {
    NavNode(Locator* locator) : m_locator(locator), m_prev(0), m_dist(0.0f), m_visited(false) {}
    ~NavNode() { m_edges.clear(); }

    float GetDist() { return m_dist; }
    bool IsVisited() { return m_visited; }
    Locator* m_locator; // 0x0
    NavNode* m_prev;    // 0x4 previous node on the shortest path
    float m_dist;       // 0x8 path length from the start node
    bool m_visited;     // 0xC
    NavPtrList m_edges; // 0x10 NavEdge*
};

// Builds a graph from the level's locators and NAVGraph edges and runs Dijkstra from a start
// locator; the route to the end locator is read back through the m_prev links.
// size 0x24
class NavSolver {
public:
    NavSolver();
    ~NavSolver();
    void Build();
    void Clear();
    void SetStart(unsigned long long uid);
    void SetEnd(unsigned long long uid);
    int GetRouteLength();
    rmt::Vector GetRoutePoint(int index);
    Locator* GetRouteLocator(int index);
    float GetEndDistance();
    float GetDistance(unsigned long long uid, bool direct);
    bool GetStartPosition(rmt::Vector* out);
    void ResetNodes();
    NavNode* FindNode(unsigned long long uid);
    NavNode* GetClosestUnvisited();
    void Relax(NavNode* node);

    NavPtrList m_nodes;      // 0x0 NavNode*
    NavPtrList m_edgeArrays; // 0xC NavEdge[] (one per NAVGraph)
    bool m_directed;         // 0x18 edges are only followed from m_from to m_to
    NavNode* m_start;        // 0x1C
    NavNode* m_end;          // 0x20
};

#endif
