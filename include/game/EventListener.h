#ifndef GAME_EVENTLISTENER_H
#define GAME_EVENTLISTENER_H

#include "msl/map"
#include "msl/set"

class EventManager;

class EventListener {
public:
    EventListener();
    virtual ~EventListener();
    virtual void HandleEvent(int id, void* data, unsigned int userData) = 0;

    EventManager* m_manager; // 0x4
};

struct EventListenerEntry {
    EventListenerEntry(EventListener* l, unsigned int d) : listener(l), userData(d) {}

    EventListener* listener; // 0x0
    unsigned int userData;   // 0x4
};

inline bool operator<(const EventListenerEntry& a, const EventListenerEntry& b) {
    if (a.listener < b.listener) {
        return true;
    }
    return false;
}

typedef std::set<EventListenerEntry> EventListenerSet;
typedef std::map<int, EventListenerSet> EventListenerMap;

// size 0x14. The destructor is inline: it and the vtable are emitted in the TU that defines the
// global instance (lbl_80269D84, the CGameSettings TU).
class EventManager {
public:
    virtual ~EventManager() {}

    bool AddListener(EventListener* listener, int id, unsigned int userData);
    bool RemoveListener(EventListener* listener, int id);
    bool RemoveAll(EventListener* listener);
    int TriggerEvent(int id, void* data) const;

    EventListenerMap m_listeners; // 0x4
};

#endif
