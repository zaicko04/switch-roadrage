// UNIT-NOTE: the CGuiWindow TU: .text 0x8004BFA8-0x8004C6C4 (ctor, dtor, HandleMessage, the three
// sequencer helpers, then the weak sr::CArray<CGuiSequencer*> dtor 0x8004C4BC and Insert
// 0x8004C51C), .data 0x8020B348-0x8020B3B0; no __sinit.
#include "game/CGuiWindow.h"

// TODO(header): CGuiSequencer (see game/CGuiSequencerAction.h; only what is used here)
class CGuiSequencer : public CGuiEntity {
public:
    CGuiSequencer(CGuiWindow* owner); // 0x80048218
    virtual ~CGuiSequencer();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    bool IsLoopingForever(); // 0x800484BC
    bool IsDone() { return m_done; }

    unsigned char m_pad8[0x20];
    bool m_done; // 0x28
};
// end TODO(header)

// 0x8004BFA8
CGuiWindow::CGuiWindow(int id, CGuiEntity* parent) : CGuiEntity(parent), m_state(kGuiWindowHidden), m_id(id) {}

// 0x8004C018
CGuiWindow::~CGuiWindow() {
    ClearSequencers();
}

// 0x8004C0A0
void CGuiWindow::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case kGuiMsgOpen:
        if (m_state == kGuiWindowHidden) {
            Reset();
            m_state = kGuiWindowOpening;
        }
        break;
    case kGuiMsgClose:
        if (m_state != kGuiWindowClosing && m_state != kGuiWindowHidden) {
            ClearSequencers();
            Hide();
            m_state = kGuiWindowClosing;
        }
        break;
    case kGuiMsgPause:
        m_savedState = m_state;
        m_state = kGuiWindowPaused;
        break;
    case kGuiMsgResume:
        m_state = m_savedState;
        break;
    case kGuiMsgUpdate:
        if (m_state == kGuiWindowHidden || m_state == kGuiWindowPaused) {
            return;
        }
        switch (m_state) {
        case kGuiWindowOpening:
            if (UpdateSequencers() == true) {
                m_state = kGuiWindowOpen;
                Show();
            }
            break;
        case kGuiWindowClosing:
            if (UpdateSequencers() == true) {
                ClearSequencers();
                m_state = kGuiWindowHidden;
                m_parent->HandleMessage(kGuiMsgClosed, 0, 0);
            }
            break;
        }
        for (int i = 0; i < m_sequencers.Count(); i++) {
            m_sequencers[i]->HandleMessage(message, param1, param2);
        }
        break;
    }
}

// 0x8004C288
void CGuiWindow::AddSequencer(CGuiSequencer* sequencer) {
    sequencer->fn_8001BF6C(this);
    m_sequencers.Add(sequencer);
}

template <class T>
inline void DeleteAll(sr::CArray<T>& a) {
    for (int i = 0; i < a.m_capacity; i++) {
        if (i < a.m_count) {
            delete a.m_data[i];
        }
        a.m_data[i] = 0;
    }
    a.m_count = 0;
}

template <class T>
inline void RemoveAt(sr::CArray<T>& a, int index) {
    for (int i = index; i < a.m_count - 1; i++) {
        a.m_data[i] = a.m_data[i + 1];
    }
    a.m_count = a.m_count - 1;
}

// 0x8004C2D0
void CGuiWindow::ClearSequencers() {
    for (int i = 0; i < m_sequencers.m_count; i++) {
        m_sequencers[i]->HandleMessage(kGuiMsgClose, 0, 0);
    }
    DeleteAll(m_sequencers);
}

// 0x8004C3BC
bool CGuiWindow::UpdateSequencers() {
    bool done = true;
    if (m_sequencers.Count() == 0) {
        return true;
    }
    for (int i = m_sequencers.Count() - 1; i >= 0; i--) {
        if (!m_sequencers[i]->IsLoopingForever()) {
            if (m_sequencers[i]->IsDone()) {
                delete m_sequencers.m_data[i];
                RemoveAt(m_sequencers, i);
            } else {
                done = false;
            }
        }
    }
    return done;
}

// @data 0x8020B3A4 __vt__Q22sr24CArray<P13CGuiSequencer>
// @rename 0x8004C4BC __dt__Q22sr24CArray<P13CGuiSequencer>Fv
// @rename 0x8004C51C Insert__Q22sr24CArray<P13CGuiSequencer>FRCP13CGuiSequenceri
