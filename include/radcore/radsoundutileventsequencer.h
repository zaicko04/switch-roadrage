#ifndef RADCORE_RADSOUNDUTILEVENTSEQUENCER_H
#define RADCORE_RADSOUNDUTILEVENTSEQUENCER_H

// radsound event sequencer: a list of timed sound events (queue a stream file, play a stream,
// play a clip) started by a timer once their time (milliseconds after Play) has passed. Events
// with a negative time are "prepare" events, started by Prepare (or by Play when not prepared).
// Portable code.
//
// TU radsoundutileventsequencer.cpp: .text 0x801ED864-0x801EE7C0 (the two MI thunks at
// 0x801EE7B0 sit at the head of provisional radSoundHalListener), .data 0x80267358-0x802675D0.

#include "radcore/radsoundutil.h"         // ref<T>, fn_801F799C, IRadTimer*
#include "radcore/radsoundstreamplayer.h" // IRadSoundStreamPlayer, IRadSoundClip(Player), fn_801F2BC4
#include "radcore/radstring.h"            // IRadString, fn_801E29A8 (radStringCreate)

// Sequencer states passed to the callback.
enum radSoundUtilEventSequencerState {
    radSoundUtilEventSequencerState_Playing = 2, // Play
    radSoundUtilEventSequencerState_Done = 3     // every event is done
};

typedef void (*radSoundUtilEventSequencerCallback)(void* userData, int state);

class IRadSoundUtilEventSequencer : public IRefCount {
public:
    virtual void Prepare() = 0;                // 0x10 (starts the negative-time events)
    virtual void Play(unsigned int unk) = 0;   // 0x14 (argument unused here)
    virtual void Stop() = 0;                   // 0x18
    virtual void RegisterCallback(radSoundUtilEventSequencerCallback callback,
                                  void* userData) = 0; // 0x1C
    virtual void QueueStream(int time, IRadSoundStreamPlayer* player,
                             const char* fileName) = 0;              // 0x20
    virtual void PlayStream(int time, IRadSoundStreamPlayer* player) = 0; // 0x24
    virtual void PlayClip(int time, IRadSoundClip* clip, float trim) = 0; // 0x28
    // A sequencer played (Play(0)) when this one is done, and stopped with it.
    virtual void SetNextSequencer(IRadSoundUtilEventSequencer* sequencer) = 0; // 0x2C
    virtual IRadSoundUtilEventSequencer* GetNextSequencer() = 0;              // 0x30
};

IRadSoundUtilEventSequencer* radSoundUtilEventSequencerCreate(radMemoryAllocator allocator); // 0x801EE4B4

// One timed event (allocated from the sequencer's allocator).
class SequencerEvent : public radObject {
public:
    SequencerEvent(int time) : m_pNext(0), m_time(time) {}
    virtual ~SequencerEvent();
    virtual void Start() = 0;   // 0xC
    virtual void Stop() = 0;    // 0x10
    virtual bool IsDone() = 0;  // 0x14

    SequencerEvent* m_pNext; // 0x8
    int m_time;              // 0xC (milliseconds after Play; < 0: prepare event)
};

// Sets the stream player's file.
class SequencerEvent_QueueStream : public SequencerEvent {
public:
    SequencerEvent_QueueStream(int time, IRadSoundStreamPlayer* player, const char* fileName);
    virtual void Start();
    virtual void Stop();
    virtual bool IsDone();

    ref<IRadSoundStreamPlayer> m_xPlayer; // 0x10
    ref<IRadString> m_xFileName;          // 0x14
};

class SequencerEvent_PlayStream : public SequencerEvent {
public:
    SequencerEvent_PlayStream(int time, IRadSoundStreamPlayer* player);
    virtual void Start();
    virtual void Stop();
    virtual bool IsDone();

    ref<IRadSoundStreamPlayer> m_xPlayer; // 0x10
};

// Plays the clip on a new clip player.
class SequencerEvent_PlayClip : public SequencerEvent {
public:
    SequencerEvent_PlayClip(int time, IRadSoundClip* clip, float trim);
    virtual void Start();
    virtual void Stop();
    virtual bool IsDone();

    float m_trim;                          // 0x10
    ref<IRadSoundClip> m_xClip;            // 0x14
    ref<IRadSoundClipPlayer> m_xPlayer;    // 0x18
};

class radSoundUtilEventSequencer : public IRadSoundUtilEventSequencer,
                                   public IRadTimerCallback,
                                   public radRefCount {
public:
    virtual void Prepare();
    virtual void Play(unsigned int unk);
    virtual void Stop();
    virtual void RegisterCallback(radSoundUtilEventSequencerCallback callback, void* userData);
    virtual void QueueStream(int time, IRadSoundStreamPlayer* player, const char* fileName);
    virtual void PlayStream(int time, IRadSoundStreamPlayer* player);
    virtual void PlayClip(int time, IRadSoundClip* clip, float trim);
    virtual void SetNextSequencer(IRadSoundUtilEventSequencer* sequencer);
    virtual IRadSoundUtilEventSequencer* GetNextSequencer();
    virtual void AddRef();
    virtual void Release();

    radSoundUtilEventSequencer();
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData);
    virtual ~radSoundUtilEventSequencer();

    void DeleteEvents(SequencerEvent* event);
    void AddEvent(SequencerEvent* event);

    SequencerEvent* m_pEvents;        // 0x14 timed events, sorted by time
    SequencerEvent* m_pPrepareEvents; // 0x18 negative-time events
    SequencerEvent* m_pNextEvent;     // 0x1C next timed event to start
    unsigned int m_startTime;         // 0x20
    bool m_prepared;                  // 0x24
    radSoundUtilEventSequencerCallback m_callback; // 0x28
    void* m_userData;                              // 0x2C
    ref<IRadTimer> m_xTimer;                       // 0x30
    ref<IRadSoundUtilEventSequencer> m_xNextSequencer; // 0x34
};

#endif
