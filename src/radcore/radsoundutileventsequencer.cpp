// UNIT-NOTE: radcore/radsoundutileventsequencer.cpp: .text 0x801ED864-0x801EE7C0,
// .data 0x80267358-0x802675D0. The SequencerEvent classes are radcore classes of this TU.
#include "radcore/radsoundutileventsequencer.h"

// 0x801ED864
SequencerEvent::~SequencerEvent() {}

// 0x801ED8CC
SequencerEvent_QueueStream::SequencerEvent_QueueStream(int time, IRadSoundStreamPlayer* player,
                                                       const char* fileName)
    : SequencerEvent(time), m_xPlayer(player) {
    fn_801E29A8(&m_xFileName, m_thisAllocator);
    m_xFileName->Copy(fileName);
}

// 0x801ED988
void SequencerEvent_QueueStream::Start() {
    m_xPlayer.Get()->SetFile(m_xFileName->GetChars());
}

// 0x801ED9E0
void SequencerEvent_QueueStream::Stop() {
    m_xPlayer->Stop();
}

// 0x801EDA10
bool SequencerEvent_QueueStream::IsDone() {
    return true;
}

// 0x801EDA18
SequencerEvent_PlayStream::SequencerEvent_PlayStream(int time, IRadSoundStreamPlayer* player)
    : SequencerEvent(time), m_xPlayer(player) {}

// 0x801EDA98
void SequencerEvent_PlayStream::Start() {
    m_xPlayer->Play(false);
}

// 0x801EDACC
void SequencerEvent_PlayStream::Stop() {
    m_xPlayer->SetFile(0);
}

// 0x801EDB00
bool SequencerEvent_PlayStream::IsDone() {
    return m_xPlayer->GetState() == radSoundStreamPlayerState_NoSource;
}

// 0x801EDB3C
SequencerEvent_PlayClip::SequencerEvent_PlayClip(int time, IRadSoundClip* clip, float trim)
    : SequencerEvent(time), m_trim(trim), m_xClip(clip) {}

// 0x801EDBC8
void SequencerEvent_PlayClip::Start() {
    m_xPlayer = fn_801F2BC4(m_thisAllocator);
    m_xPlayer.Get()->SetClip(m_xClip);
    m_xPlayer->SetTrim(m_trim);
    m_xPlayer->Play(false);
}

// 0x801EDC88
void SequencerEvent_PlayClip::Stop() {
    if (m_xPlayer != 0) {
        m_xPlayer = 0;
    }
}

// 0x801EDCFC
bool SequencerEvent_PlayClip::IsDone() {
    bool done = false;
    if (m_xPlayer != 0 && m_xPlayer.Get()->GetState() == radSoundClipPlayerState_Stopped) {
        done = true;
    }
    return done;
}

// 0x801EDD50
void radSoundUtilEventSequencer::Prepare() {
    SequencerEvent* event = m_pPrepareEvents;
    while (event != 0) {
        event->Start();
        event = event->m_pNext;
    }
    m_prepared = true;
}

// 0x801EDDA8
void radSoundUtilEventSequencer::Play(unsigned int unk) {
    if (!m_prepared) {
        Prepare();
    }
    if (m_pEvents != 0) {
        m_startTime = fn_801E389C();
        m_pNextEvent = m_pEvents;
        m_xTimer.Get()->Start();
    }
    if (m_callback != 0) {
        m_callback(m_userData, radSoundUtilEventSequencerState_Playing);
    }
}

// 0x801EDE3C
void radSoundUtilEventSequencer::QueueStream(int time, IRadSoundStreamPlayer* player,
                                             const char* fileName) {
    SequencerEvent* event = new (m_thisAllocator) SequencerEvent_QueueStream(time, player, fileName);
    AddEvent(event);
}

// 0x801EDEA4
void radSoundUtilEventSequencer::PlayStream(int time, IRadSoundStreamPlayer* player) {
    SequencerEvent* event = new (m_thisAllocator) SequencerEvent_PlayStream(time, player);
    AddEvent(event);
}

// 0x801EDF04
void radSoundUtilEventSequencer::PlayClip(int time, IRadSoundClip* clip, float trim) {
    SequencerEvent* event = new (m_thisAllocator) SequencerEvent_PlayClip(time, clip, trim);
    AddEvent(event);
}

// 0x801EDF74
radSoundUtilEventSequencer::radSoundUtilEventSequencer()
    : radRefCount(0), m_pEvents(0), m_pPrepareEvents(0), m_pNextEvent(0), m_startTime(0),
      m_prepared(0), m_callback(0), m_userData(0) {
    fn_801F799C()->GetRootTimerList()->CreateTimer(m_xTimer.Address(), 1, this, 0, false, 0);
}

// 0x801EE080
radSoundUtilEventSequencer::~radSoundUtilEventSequencer() {
    Stop();
    DeleteEvents(m_pPrepareEvents);
    DeleteEvents(m_pEvents);
    m_xTimer.Get()->Stop();
}

// 0x801EE1AC
void radSoundUtilEventSequencer::DeleteEvents(SequencerEvent* event) {
    while (event != 0) {
        SequencerEvent* next = event->m_pNext;
        delete event;
        event = next;
    }
}

// 0x801EE204
void radSoundUtilEventSequencer::AddEvent(SequencerEvent* event) {
    int time = event->m_time;
    if (time < 0) {
        SequencerEvent* current = m_pPrepareEvents;
        SequencerEvent* previous = 0;
        while (current != 0) {
            previous = current;
            current = current->m_pNext;
        }
        event->m_pNext = 0;
        if (previous == 0) {
            m_pPrepareEvents = event;
        } else {
            previous->m_pNext = event;
        }
        // The original also makes every new prepare event the list head (dropping the others).
        m_pPrepareEvents = event;
    } else {
        SequencerEvent* head = m_pEvents;
        SequencerEvent* current = head;
        SequencerEvent* previous = 0;
        while (current != 0) {
            if (current->m_time > time) {
                break;
            }
            previous = current;
            current = current->m_pNext;
        }
        if (previous == 0) {
            event->m_pNext = head;
            m_pEvents = event;
        } else {
            event->m_pNext = previous->m_pNext;
            previous->m_pNext = event;
        }
    }
}

// 0x801EE2A0
void radSoundUtilEventSequencer::Stop() {
    if (m_xNextSequencer != 0) {
        m_xNextSequencer->Stop();
    }
    SequencerEvent* event = m_pEvents;
    while (event != 0) {
        event->Stop();
        event = event->m_pNext;
    }
    m_xTimer.Get()->Stop();
    m_startTime = 0;
    m_prepared = false;
}

// 0x801EE32C
void radSoundUtilEventSequencer::OnTimerDone(unsigned int elapsedTime, void* userData) {
    int time = fn_801E389C() - m_startTime;
    while (m_pNextEvent != 0) {
        if (m_pNextEvent->m_time > time) {
            break;
        }
        m_pNextEvent->Start();
        m_pNextEvent = m_pNextEvent->m_pNext;
    }
    if (m_pNextEvent == 0) {
        SequencerEvent* event = m_pEvents;
        while (event != 0) {
            if (!event->IsDone()) {
                break;
            }
            event = event->m_pNext;
        }
        if (event == 0) {
            if (m_xNextSequencer != 0) {
                m_xNextSequencer.Get()->Play(0);
            }
            m_xTimer.Get()->Stop();
            m_startTime = 0;
            m_prepared = false;
            if (m_callback != 0) {
                m_callback(m_userData, radSoundUtilEventSequencerState_Done);
            }
        }
    }
}

// 0x801EE434
void radSoundUtilEventSequencer::SetNextSequencer(IRadSoundUtilEventSequencer* sequencer) {
    m_xNextSequencer = sequencer;
}

// 0x801EE4A0
IRadSoundUtilEventSequencer* radSoundUtilEventSequencer::GetNextSequencer() {
    return m_xNextSequencer;
}

// 0x801EE4A8
void radSoundUtilEventSequencer::RegisterCallback(radSoundUtilEventSequencerCallback callback,
                                                  void* userData) {
    m_callback = callback;
    m_userData = userData;
}

// 0x801EE4B4
IRadSoundUtilEventSequencer* radSoundUtilEventSequencerCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundUtilEventSequencer;
}

// 0x801EE4E8
void radSoundUtilEventSequencer::AddRef() {
    radRefCount::AddRef();
}

// 0x801EE4F8
void radSoundUtilEventSequencer::Release() {
    radRefCount::Release();
}

// @rename 0x801EE554 __dt__23SequencerEvent_PlayClipFv
// @rename 0x801EE62C __dt__25SequencerEvent_PlayStreamFv
// @rename 0x801EE6D8 __dt__26SequencerEvent_QueueStreamFv
// @rename 0x801EE7B0 @4@OnTimerDone__26radSoundUtilEventSequencerFUiPv
// @rename 0x801EE7B8 @8@__dt__26radSoundUtilEventSequencerFv
