#ifndef GAME_DRIVERAI_H
#define GAME_DRIVERAI_H

// The brain of an AiVehicle: runs a DriverScript (a list of Actions loaded from ai.seq by
// tDriverScriptLoader) and a list of steering Behaviours. The DriverAi TU is .text
// 0x800BAF4C-0x800BBB04 (__sinit 0x800BB974; weak tail: deque<T*>::pop_back 0x800BB9C8 and
// tSafeEntityCaster<DriverScript>::Cast 0x800BBAD0), .data 0x80216C80-0x80216E78.

#include "game/AiVehicle.h"
#include "game/PtrListIterator.h"
#include "msl/stack"

// TODO(header): the shared pointer-container instantiations. The original's std::list<T*> and
// std::deque<T*> of different pointer types share one set of weak functions (deduplicated by
// name), named after the first user: list<Scrooby::Drawable*> (CGuiScreenCredits) and
// deque<SoundLoadRequest*> (CSoundWrapper). The element type is spelled the same way here so the
// calls resolve to those functions (see game/NavSolver.h).
namespace Scrooby {
class Drawable;
}
struct SoundLoadRequest;
typedef PtrList AiPtrList;
typedef std::stack<SoundLoadRequest*> AiPtrStack;
// The pointer-list iterator with the out-of-line iterator(node*) ctor (game/PtrListIterator.h).
inline PtrListIterator AiPtrBegin(AiPtrList& list) {
    PtrListIterator it;
    it.node_ = list.end_.next_;
    return it;
}
inline PtrListIterator AiPtrEnd(AiPtrList& list) { return PtrListIterator(&list.end_); }
// end TODO(header)

class DriverAi;

// TODO(header): Action (the Action / Gas TU, .text 0x800B64CC-0x800B9870; vtable 0x80216728).
// One step of a driver script. size 0x68
#ifndef GAME_ACTION_TODO
#define GAME_ACTION_TODO
class Action : public tEntity {
public:
    virtual void Begin(DriverAi* driver) = 0;                         // 0xC
    virtual void Update(float dt, DriverAi* driver) = 0;              // 0x10
    virtual void End(DriverAi* driver) = 0;                           // 0x14
    virtual void Timeout(DriverAi* driver);                           // 0x18 (0x800B9830)
    virtual bool HandleEvent(int id, DriverAi* driver, void* data, unsigned int userData); // 0x1C

    int m_time;       // 0x10 ms since Begin
    int m_duration;   // 0x14 ms, 0 = until done
    int m_params[20]; // 0x18
};
extern "C" Action* fn_800B6DB0(Action* prototype); // clone
#endif
// end TODO(header)

// TODO(header): DriverScript (the Action / Gas TU; ctor 0x800B64CC, vtable 0x80216708). size 0x48
#ifndef GAME_DRIVERSCRIPT_TODO
#define GAME_DRIVERSCRIPT_TODO
class DriverScript : public tEntity {
public:
    DriverScript(); // 0x800B64CC
    virtual ~DriverScript();

    AiPtrList m_actions; // 0x10 Action*
    unsigned char m_pad1C[0x2C];
};
extern "C" void fn_800B64CC(DriverScript* self); // ctor
#endif
// end TODO(header)

#include "game/AiPlayer.h"

// What the steering behaviours chase. size 0x28
struct DriverTarget {
    DriverTarget() : m_unk0(5.0f) {}
    void SetPosition(const rmt::Vector& position) {
        rmt::Vector* p = &m_position;
        p->x = position.x;
        p->y = position.y;
        p->z = position.z;
    }

    float m_unk0;           // 0x0
    rmt::Vector m_position; // 0x4
    rmt::Vector m_velocity; // 0x10
    rmt::Vector m_unk1C;    // 0x1C
};

// The wait after a missed stop / respawn (20 s). A global in the DriverAi TU's .sdata, read by the
// Bus and Burns drivers.
extern "C" float lbl_802A3898;

// vtable __vt__8DriverAi 0x80216CE4, size 0x64
class DriverAi : public EventListener {
public:
    DriverAi(AiVehicle* vehicle, AiPlayer* player);
    virtual ~DriverAi();
    virtual void Reset();                         // 0x10
    virtual void Update(float dt);                // 0x14
    virtual void GetTarget(DriverTarget* target) = 0; // 0x18
    virtual void UpdateTimer(float dt);           // 0x1C
    virtual void Finish();                        // 0x20

    void SetScript(const char* name);  // 0x800BAF4C
    void UpdateTarget();               // 0x800BB2B4
    void PushAction(Action* action);   // 0x800BB2E4
    void NextAction();                 // 0x800BB374
    void ScaleVelocity(float scale);   // 0x800BB800
    void SetEnabled(bool enabled);     // 0x800BB89C
    bool IsWaiting();                  // 0x800BB95C

    AiPlayer* m_player;          // 0x8
    AiPtrList m_behaviours;      // 0xC Behaviour*
    unsigned int m_behaviourMask; // 0x18
    DriverTarget* m_target;      // 0x1C
    AiVehicle* m_vehicle;        // 0x20
    float m_unk24;               // 0x24
    Action* m_action;            // 0x28
    AiPtrList* m_script;         // 0x2C actions of m_driverScript
    DriverScript* m_driverScript; // 0x30
    AiPtrList::iterator m_scriptPos; // 0x34
    AiPtrStack m_stack;          // 0x38 interrupted actions
    float m_unk54;               // 0x54
    float m_unk58;               // 0x58 give-up distance
    float m_wait;                // 0x5C
    bool m_enabled;              // 0x60
#ifdef PORT
    // 0x61-0x64 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail61[3];
#endif
};

#endif
