#ifndef PURE3D_TEVENT_H
#define PURE3D_TEVENT_H

// pure3d animation events: tEvent (abstract event), tBaseEvent (two name UIDs and an int),
// tGenericEvent (plus a user value and an optionally owned data block), tEventAnimation (events
// at frame times), tEventController (fires the events passed since the last update at a
// tEventRecipient) and tEventAnimationLoader.
//
// tEvent TU: .text 0x8016C950-0x8016CBAC (provisional units pure3d/tEvent.cpp from 0x8016C950,
// pure3d/tEventController.cpp up to 0x8016CBAC), .data 0x80253100-0x802531B8 (vtables
// tGenericEvent 0x80253164, tBaseEvent 0x80253180, tEvent 0x8025319C).
// tEventAnimation TU: .text 0x8016CBAC-0x8016D2C4 (pure3d/tEventController.cpp from 0x8016CBAC,
// pure3d/tEventAnimationLoader.cpp), .data 0x802531B8-0x80253448? (vtables tEventAnimationLoader
// 0x802532AC, tEventController 0x802533B8, tEventAnimation 0x802533F8), .sdata2
// 0x802AB9D0-0x802AB9E8.
//
#include "pure3d/tEntity.h"
#include "pure3d/tAnimation.h"
#include "pure3d/tFrameController.h"
#include "pure3d/tChunkHandler.h"

// vtable 0x8025319C, size 0x8. Slot names are provisional.
class tEvent : public tRefCounted {
public:
    tEvent() {}
    virtual ~tEvent();                         // 0x08 0x8016C974
    virtual tUID GetUID();                     // 0x0C 0x8016C950 (returns 0)
    virtual tUID GetSubUID();                  // 0x10 0x8016C95C (returns 0)
    virtual int GetValue();                    // 0x14 0x8016C968 (returns 0)
    virtual void SetValue(int value);          // 0x18 0x8016C970 (empty)
};

// vtable 0x80253180, size 0x1C
class tBaseEvent : public tEvent {
public:
    virtual ~tBaseEvent();                     // 0x8016CA78
    virtual tUID GetUID();                     // 0x8016C9D8
    virtual tUID GetSubUID();                  // 0x8016CA20
    virtual int GetValue();                    // 0x8016CA68
    virtual void SetValue(int value);          // 0x8016CA70
    void SetName(const char* name);            // 0x8016C9E8 m_uid = tName::MakeUID(name)
    void SetSubName(const char* name);         // 0x8016CA30 m_subUID = tName::MakeUID(name)

    tUID m_uid;    // 0x8
    tUID m_subUID; // 0x10
    int m_value;   // 0x18
#ifdef PORT
    // 0x1C-0x20 is tail padding (8-byte aligned by tUID): CodeWarrior never reuses it, GCC would.
    unsigned char port_tail1C[4];
#endif
};

// vtable 0x80253164, size 0x2C
class tGenericEvent : public tBaseEvent {
public:
    virtual ~tGenericEvent();                  // 0x8016CAEC
    unsigned int GetType();                    // 0x8016CB88
    void SetType(int type);                    // 0x8016CB90
    void* GetData();                           // 0x8016CB98
    void SetData(void* data, bool owned);      // 0x8016CBA0 owned data is delete[]d by the dtor

    int m_type;    // 0x20
    void* m_data;  // 0x24
    bool m_owned;  // 0x28
};

// The receiver of fired events. vtable 0x80211818 (the game's subclasses define their own).
class tEventRecipient : public tEntity {
public:
    // The game's recipients are declared (in TODO(header) blocks) as HandleEvent(tEvent*), but
    // tEventController::Update passes its user data as a second argument.
    virtual void HandleEvent(tEvent* event, void* userData) = 0; // 0x0C
};

// vtable 0x802533F8, size 0x30 (tSequencerLoader::ParseEventAnim news 0x30)
class tEventAnimation : public tAnimation {
public:
    tEventAnimation(int count);  // 0x8016CBAC
    virtual ~tEventAnimation();  // 0x8016CC98
    inline void Fire(tEventRecipient* recipient, void* userData, float from, float to);

    unsigned int m_unk1C; // 0x1C
    int m_count;        // 0x20
    float* m_times;     // 0x24 frame of each event
    tEvent** m_events;  // 0x28 ref-counted
    unsigned int m_unk2C; // 0x2C never set in the tEventAnimation TU
};

// vtable 0x802533B8, size 0x38
class tEventController : public tSimpleFrameController {
public:
    tEventController();                                   // 0x8016CD64
    tEventController(const tEventController& c) : m_lastFrame(0.0f) {
        SetNameObject(*(const tName*)&c);
        SetRecipient(c.GetRecipient());
        SetUserData(c.GetUserData());
        m_speed = c.m_speed;
    }
    virtual ~tEventController();                          // 0x8016CDB4
    virtual tFrameController* Clone();                    // 0x20 0x8016CE18
    virtual void Update();                                // 0x24 0x8016CF8C
    virtual void SetAnimation(tAnimation* anim);          // 0x28 0x8016CF24
    virtual void SetAnimation(tAnimation* anim, float frame, float blendFrames); // 0x2C 0x8016CF58
    virtual bool ValidAnimation(tAnimation* anim);        // 0x38 0x8016CEE4

    void SetRecipient(tEventRecipient* recipient);       // 0x8016CEC4
    tEventRecipient* GetRecipient() const;                // 0x8016CECC
    void SetUserData(void* data);                         // 0x8016CED4
    void* GetUserData() const;                            // 0x8016CEDC

    int m_unk24;                  // 0x24
    tEventRecipient* m_recipient; // 0x28 not ref-counted
    void* m_userData;             // 0x2C passed to HandleEvent
    float m_lastFrame;            // 0x30 frame of the previous Update
    int m_unk34;                  // 0x34
};

// vtable 0x802532AC (chunk id unknown: the ctor was dead-stripped). LoadObject is a stub.
class tEventAnimationLoader : public tSimpleChunkHandler {
public:
    tEventAnimationLoader();                                            // stripped
    virtual ~tEventAnimationLoader() {}                                 // 0x8016D240 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8016D238
};

#endif
