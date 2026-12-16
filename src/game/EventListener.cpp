// The EventListener TU: .text 0x80010B6C-0x800127B0, .data 0x802058F0-0x80205948.
#include "game/EventListener.h"

// 0x80010B6C
EventListener::EventListener() {
    m_manager = 0;
}

// 0x80010B84
EventListener::~EventListener() {
    if (m_manager) {
        m_manager->RemoveAll(this);
    }
}

// 0x80010BF0
// NONMATCHING: MSL tree insert inlined: register allocation / frame size differ
bool EventManager::AddListener(EventListener* listener, int id, unsigned int userData) {
    if (listener->m_manager != 0 && listener->m_manager != this) {
        return false;
    }
    listener->m_manager = this;
    EventListenerMap::iterator it = m_listeners.find(id);
    if (it == m_listeners.end()) {
        m_listeners.insert(EventListenerMap::value_type(id, EventListenerSet()));
        it = m_listeners.find(id);
    }
    EventListenerSet& set = it->second;
    if (set.find(EventListenerEntry(listener, 0)) != set.end()) {
        return false;
    }
    set.insert(EventListenerEntry(listener, userData));
    return true;
}

// 0x80010E34
// NONMATCHING: inlined tree find/erase: register allocation differs
bool EventManager::RemoveListener(EventListener* listener, int id) {
    EventListenerMap::iterator it = m_listeners.find(id);
    if (it == m_listeners.end()) {
        return false;
    }
    EventListenerSet& set = it->second;
    if (set.find(EventListenerEntry(listener, 0)) == set.end()) {
        return false;
    }
    set.erase(EventListenerEntry(listener, 0));
    return true;
}

// 0x80010F08
// NONMATCHING: inlined tree clear: register allocation differs
bool EventManager::RemoveAll(EventListener* listener) {
    for (EventListenerMap::iterator it = m_listeners.begin(); it != m_listeners.end(); ++it) {
        it->second.erase(EventListenerEntry(listener, 0));
    }
    return true;
}

// FlowServer (a separate TU, #included below) calls this; keep it from being auto-inlined there.
#pragma auto_inline off
// 0x80010F80
// NONMATCHING: stack layout only: frame 0x78 vs 0x70, the set.end() temp at sp+0x40 vs 0x30 and the iterators 8 higher (++i gives 0x68 with the key holder 8 low)
int EventManager::TriggerEvent(int id, void* data) const {
    EventListenerMap::const_iterator it = m_listeners.find(id);
    if (it == m_listeners.end()) {
        return 0;
    }
    const EventListenerSet& set = it->second;
    int count = 0;
    for (EventListenerSet::const_iterator i = set.begin(); i != set.end();) {
        const EventListenerEntry& e = *i;
        i++;
        e.listener->HandleEvent(id, data, e.userData);
        count++;
    }
    return count;
}
#pragma auto_inline reset

// Weak functions (compiler-generated destructors, MSL tree instantiations)
// @rename 0x80010D5C __dt__Q23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>Fv
// @rename 0x80010DCC __dt__Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>Fv
// @rename 0x80011050 __ct__Q23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>FRCQ23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>
// @rename 0x80011090 __ct__Q33std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>8iteratorFPQ23std16__tree_node_base
// @rename 0x80011098 __dt__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>Fv
// @rename 0x800110FC __ct__Q33std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>14const_iteratorFPQ23std16__tree_node_base
// @rename 0x80011104 leftmost__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>CFv
// @rename 0x8001110C erase<18EventListenerEntry>__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FRC18EventListenerEntry
// @rename 0x80011178 increment__Q23std16__tree_node_baseFRPQ23std16__tree_node_base
// @rename 0x800111CC find<Q33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>10key_holder>__Q23std207__tree<Q23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>,Q33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>13value_compare>CFRCQ33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>10key_holder
// @rename 0x80011240 find<Q33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>10key_holder>__Q23std207__tree<Q23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>,Q33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>13value_compare>FRCQ33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>10key_holder
// @rename 0x800112B4 insert__Q23std207__tree<Q23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>,Q33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>13value_compare>FRCQ23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>
// @rename 0x80011370 destroy__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FPQ33std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>4node
// @rename 0x800114D4 find<18EventListenerEntry>__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FRC18EventListenerEntry
// @rename 0x80011570 insert__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FRC18EventListenerEntry
// @rename 0x80011654 __ct__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FRCQ23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>
// @rename 0x800116F0 __ct__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FRCQ23std26less<18EventListenerEntry>RCQ23std16__tree_allocator
// @rename 0x80011718 create_node__Q23std207__tree<Q23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>,Q33std90map<i,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>,Q23std7less<i>>13value_compare>FPQ23std16__tree_node_basebbRCQ23std77pair<Ci,Q23std60set<18EventListenerEntry,Q23std26less<18EventListenerEntry>>>
// @rename 0x80011818 create_node__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FPQ23std16__tree_node_basebbRC18EventListenerEntry
// @rename 0x80011924 copy__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FPCQ33std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>4node
// @rename 0x80011BF8 erase__Q23std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>FQ33std63__tree<18EventListenerEntry,Q23std26less<18EventListenerEntry>>8iterator
// @rename 0x80011CB0 balance_insert__Q23std14__tree_algo<i>FPQ23std16__tree_node_basePQ23std16__tree_node_base
// @rename 0x80011ED0 rotate_right__Q23std14__tree_algo<i>FPQ23std16__tree_node_baseRPQ23std16__tree_node_base
// @rename 0x80011F54 rotate_left__Q23std14__tree_algo<i>FPQ23std16__tree_node_baseRPQ23std16__tree_node_base
// @rename 0x80011FD8 balance_erase__Q23std14__tree_algo<i>FPQ23std16__tree_node_basePQ23std16__tree_node_base
