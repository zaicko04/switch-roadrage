#ifndef GAME_PASSENGER_H
#define GAME_PASSENGER_H

#include "game/tMoveableObject.h"

// TODO(header): pure3d tAIMoveableObject (tAIMoveableObject.cpp, vtable 0x80210EF0). Its
// methods are called by fn_ name; HandleMessage (0x68) and slot 0x6C are pure.
struct AIMessage;
class tEventRecipient;
class tCompDrawVisibilityAnimationController;

struct tAIDrawData {
    unsigned char m_pad0[0x1E0];
    unsigned char m_unk1E0[0x44];   // 0x1E0 (byte 0xEC of it: see Passenger::fn_8008345C)
    float m_unk224;                 // 0x224
    unsigned char m_pad228[0xE4C];
    float m_unk1074;                // 0x1074
};
struct tAIDrawData1E0 {
    unsigned char m_pad0[0xEC];
    bool m_unkEC; // 0xEC
};
struct tAIDrawC {
    unsigned char m_pad0[0x14];
    tAIDrawData* m_data; // 0x14
};
struct tAIDrawB {
    unsigned char m_pad0[0xC];
    tAIDrawC* m_c; // 0xC
};
struct tAIDraw {
    unsigned char m_pad0[0xC0];
    tAIDrawB* m_b; // 0xC0
};

class tAIMoveableObject : public tMoveableObject {
public:
    tAIMoveableObject();          // 0x8008027C
    virtual ~tAIMoveableObject(); // 0x80080384
#ifdef PORT
    // GCC builds the vtables of the classes derived from this stand-in (Pedestrian, Passenger,
    // BurnsAi, Traffic), so it must name the base slots tAIMoveableObject overrides; without
    // them those slots fell back to tWorldObject / tMoveableObject. tWorldObject::SetPhysics
    // caches the rigid body's centre of mass instead of its origin, so every SetPosition then
    // moved a pedestrian's origin (its feet) a capsule's height (1.3) below the target.
    // vf14 / vf28 resolve through the GameCube vtable (SetFullTransform / SetPhysics).
    virtual void Display();                           // 0xC (inline, weak in game/cGridRenderable.cpp)
    virtual void Update(float dt);                    // 0x10
    virtual void vf14();                              // 0x14 SetFullTransform (0x80080E34)
    virtual rmt::Vector* GetPosition();               // 0x18
    virtual rmt::Matrix* GetTransform();              // 0x1C
    virtual void SetPosition(const rmt::Vector* pos); // 0x20
    virtual void vf28();                              // 0x28 SetPhysics (0x80080D98)
    virtual int vf38();                               // 0x38 (inline, returns 1)
#endif
    virtual void vf64(float f);                                          // 0x64
    virtual bool HandleMessage(unsigned int state, AIMessage* message, int unk) = 0; // 0x68
    virtual void vf6C(unsigned int state) = 0;                                      // 0x6C
    virtual void vf70();                                                 // 0x70 (0x8008159C)
    virtual void vf74(const char* anim);                                 // 0x74 (0x80081684)
    virtual void vf78(float f);                                          // 0x78
    virtual float vf7C();                                                // 0x7C
    virtual void vf80();                                                 // 0x80

    tAIDrawData* GetDrawData() { return m_draw->m_b->m_c->m_data; }
    unsigned long long GetCurrentAnim() { return m_animCount == 0 ? 0 : m_anims[m_animCount - 1]; }

    unsigned char m_pad90[0x4];
    int m_unk94;              // 0x94
    unsigned char m_pad98[0x10];
    unsigned int m_state;     // 0xA8
    int m_nextState;          // 0xAC
    float m_unkB0;            // 0xB0
    bool m_stateChanged;      // 0xB4
    bool m_unkB5;             // 0xB5
    tAIDraw* m_draw;          // 0xB8
    float m_unkBC;            // 0xBC height above ground
    unsigned char m_padC0[0x8];
    // vector<tUID> of the queued animations (capacity, size, data)
    unsigned int m_animCapacity;      // 0xC8
    unsigned int m_animCount;         // 0xCC
    unsigned long long* m_anims;      // 0xD0
    unsigned char m_padD4[0x4];
    bool m_unkD8;             // 0xD8
    float m_unkDC;            // 0xDC
    float m_unkE0;            // 0xE0
    unsigned char m_padE4[0x8];
    float m_unkEC;            // 0xEC
    unsigned char m_padF0[0x8];
    float m_unkF8;            // 0xF8
    unsigned char m_padFC[0x4];
    rmt::Vector m_unk100;     // 0x100
    bool m_unk10C;            // 0x10C
    unsigned char m_pad10D[0xB];
};
extern "C" void fn_80080484(tAIMoveableObject* object);
extern "C" void fn_80080514(tAIMoveableObject* object, int type, tAIMoveableObject* target, int a,
                            int b); // SendMessage
extern "C" void fn_8008122C(tAIMoveableObject* object, const char* mesh, const char* name,
                            const char* section, const char* anim); // LoadModel
extern "C" void fn_80081794(tAIMoveableObject* object, const char* anim); // PlayAnim
extern "C" void fn_80081154(tAIMoveableObject* object);
extern "C" void fn_800804B8(tAIMoveableObject* object, int state, bool now); // SetNextState
extern "C" void fn_800805A8(tAIMoveableObject* object);
extern "C" void fn_80080728(tAIMoveableObject* object, float dt);
extern "C" void fn_800809D8(tAIMoveableObject* object, rmt::Vector* target);
extern "C" void fn_800816D0(tAIMoveableObject* object, unsigned long long anim); // PlayAnim by uid
extern "C" void fn_80081860(tAIMoveableObject* object);
extern "C" void fn_80081920(tAIMoveableObject* object, tEventRecipient* recipient);
extern "C" void fn_80081944(tAIMoveableObject* object,
                            tCompDrawVisibilityAnimationController* controller);
// end TODO(header)

// TODO(header): locators (game/Locator*.cpp)
class Locator : public tEntity {
public:
    virtual void vf0C();
    void GetPosition(rmt::Vector* out) {
        out->x = m_position.x;
        out->y = m_position.y;
        out->z = m_position.z;
    }
    int m_unk10;              // 0x10
    rmt::Vector m_position;   // 0x14
};
class TriggerLocator : public Locator {};
class TimedTriggerLocator : public TriggerLocator {};
class PickupLocator : public TimedTriggerLocator {
public:
    unsigned char m_pad20[0x78];
    void* m_unk98;            // 0x98 the passenger waiting here
};
// end TODO(header)

// TODO(header): the passenger's voice dialog (passengerDialog behind IVoiceDialog; only the slots
// used here, called with the callback as argument)
#ifndef GAME_DIALOGCALLBACK_TODO_DECLARED
#define GAME_DIALOGCALLBACK_TODO_DECLARED
class DialogCallback {
public:
    virtual void vf08() = 0;
    virtual void vf0C(int event) = 0;
    virtual void vf10(int event) = 0;
};
#endif
class PassengerVoice {
public:
    virtual void AddRef();                              // 0x8
    virtual void Release();                             // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void SetCallback(DialogCallback* callback); // 0x1C
    virtual void ClearCallback(DialogCallback* callback); // 0x20
};
// end TODO(header)

class Passenger;

// vtable 0x80211478, size 0x8
class PassengerDialogCallback : public DialogCallback {
public:
    PassengerDialogCallback(Passenger* passenger) : m_passenger(passenger) {}
    virtual void vf08() {}
    virtual void vf0C(int event);
    virtual void vf10(int event);

    Passenger* m_passenger; // 0x4
};

#include "pure3d/tFrameController.h"

// A pedestrian that gets picked up and driven somewhere. vtable 0x80211600
class Passenger : public tAIMoveableObject {
public:
    Passenger(int character);
    virtual ~Passenger();
    virtual void OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse); // 0x30
    virtual bool HandleMessage(unsigned int state, AIMessage* message, int unk);     // 0x68
    virtual void vf6C(unsigned int state);                                             // 0x6C
    virtual void vf70();                                                    // 0x70
    virtual void vf74(const char* anim);                                    // 0x74
    virtual float vf7C();                                                   // 0x7C
    virtual void vf80();                                                    // 0x80
    virtual void SetPickup(Locator* locator) { m_pickup = locator; } // 0x84
    virtual Locator* GetPickup() { return m_pickup; }                 // 0x88
    virtual void SetDestination(Locator* locator) { m_destination = locator; } // 0x8C
    virtual Locator* GetDestination() { return m_destination; }             // 0x90
    virtual void SetCharacter(int character) { m_character = character; }   // 0x94
    virtual int GetCharacter() { return m_character; }                      // 0x98
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void StartDialog();                                             // 0xA8
    virtual void StopDialog();                                              // 0xAC
    virtual void Update(unsigned int ms); // 0xB0

    static void InitStatics();
    void fn_800833A8();
    void fn_80083440();
    void fn_8008345C(bool enable);
    void OnDialogEvent(int event);
    void Reset(TriggerLocator* pickup, Locator* destination);
    void Place(TriggerLocator* pickup, Locator* destination);
    static void SetTimeLimit(unsigned int ms);
    void UpdateTimer(float dt);
    static void AddTime(float seconds);
    static int GetRating();
    bool fn_80086000();
    float fn_80086150();
    void PlaceOnGround(const rmt::Vector& pos);
    bool IsInfirm();
    bool IsFarFromPickup();
    void fn_80085218();
    void fn_800857B0();
    unsigned int fn_80085974(rmt::Vector* out);
    bool fn_80085ABC(rmt::Vector* out);
    void fn_80085BB0(float dt);
    void fn_80085C34(float dt);

    Locator* m_pickup;           // 0x118
    Locator* m_destination;      // 0x11C
    int m_character;             // 0x120
    rmt::Vector m_unk124;        // 0x124
    rmt::Vector m_unk130;        // 0x130
    float m_unk13C;              // 0x13C
    bool m_unk140;               // 0x140
    bool m_unk141;               // 0x141
    unsigned char m_pad142[0x2];
    tFrameController* m_unk144;  // 0x144
    PassengerVoice* m_dialog;    // 0x148
    PassengerDialogCallback* m_dialogCallback; // 0x14C
    bool m_dialogActive;         // 0x150
    bool m_unk151;               // 0x151
    bool m_unk152;               // 0x152
    tAIDrawData1E0* m_unk154;    // 0x154
    unsigned char m_pad158[0xC];
    float m_unk164;              // 0x164
    bool m_unk168;               // 0x168
    float m_unk16C;              // 0x16C
    bool m_unk170;               // 0x170
};

#endif
