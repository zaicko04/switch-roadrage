#ifndef GAME_DRIVERSCRIPT_H
#define GAME_DRIVERSCRIPT_H

// The DriverScript TU (src/game/DriverScript.cpp): .text 0x800B64CC-0x800B9870 (__sinit 0x800B9720; weak
// tail 0x800B9774-0x800B9870: Action::Action, the two Action defaults and
// tSafeEntityCaster<Action>::Cast, the provisional unit game/Action.cpp),
// .data 0x802166A0-0x80216A50, .sdata 0x802A3748-0x802A3830, .sdata2 0x802AAE58-0x802AAEA0.
// A DriverScript is the set of prototype Actions an AI driver can run (one of each kind). The
// actions are registered in the pure3d inventory under their names ("gas", "brake", ...) so
// scripts and other actions can look them up and clone them.

#include "game/tWorldObject.h"
#include "msl/list"

// TODO(header): the shared pointer-list instantiation (see game/DriverAi.h): std::list<T*> of
// any pointer type uses the weak functions of list<Scrooby::Drawable*>.
namespace Scrooby {
class Drawable;
}
// end TODO(header)

class DriverAi;

// One step of a driver script. vtable 0x80216728, size 0x68
#ifndef GAME_ACTION_TODO
#define GAME_ACTION_TODO
class Action : public tEntity {
public:
    // Not inlined (it has a loop): emitted in the weak tail at 0x800B9774.
    Action() {
        m_time = 0;
        m_duration = 0;
        for (unsigned int i = 0; i < 20; i++) {
            m_params[i] = 0;
        }
    }
    virtual void Begin(DriverAi* driver) = 0;                       // 0xC
    virtual void Update(float dt, DriverAi* driver) = 0;            // 0x10
    virtual void Finish(DriverAi* driver) = 0;                      // 0x14
    virtual void Timeout(DriverAi* driver) {}                       // 0x18 (0x800B9830)
    virtual bool HandleEvent(int id, DriverAi* driver, void* data) { // 0x1C (0x800B9834)
        return false;
    }
    virtual Action* Clone() = 0;                                    // 0x20

    // Copies the script parameters into a clone.
    void CopyParams(const Action* other) {
        m_time = other->m_time;
        m_duration = other->m_duration;
        for (unsigned int i = 0; i < 20; i++) {
            m_params[i] = other->m_params[i];
        }
    }

    // Adds the action to the pure3d inventory unless one with its name is there already.
    inline void Register();
    int GetParam(int i) { int value = m_params[i]; return value; }

    static Action* Copy(Action* prototype); // 0x800B6DB0

    int m_time;       // 0x10 ms since Begin
    int m_duration;   // 0x14 ms, 0 = until done
    int m_params[20]; // 0x18
};
extern "C" Action* fn_800B6DB0(Action* prototype); // Action::Copy
#endif

// vtable 0x80216708, size 0x48
#ifndef GAME_DRIVERSCRIPT_TODO
#define GAME_DRIVERSCRIPT_TODO
class DriverScript : public tEntity {
public:
    DriverScript();
    virtual ~DriverScript();

    void AddAction(Action* action);

    std::list<Scrooby::Drawable*> m_list; // 0x10 (Action*)
    int m_count;                          // 0x1C
    Action* m_actions[10];                // 0x20
};
extern "C" void fn_800B64CC(DriverScript* self); // ctor
#endif

#endif
