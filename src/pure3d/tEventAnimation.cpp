// UNIT-NOTE: the event animation TU: .text 0x8016CBAC-0x8016D2C4 (tEventAnimation,
// tEventController, tEventAnimationLoader), .data 0x802531B8-0x80253410, .sdata2
// 0x802AB9D0-0x802AB9E8.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tEvent.h"

// Fires the events with a frame in (from, to] at the recipient; a range starting at frame 0
// includes the events at frame 0.
inline void tEventAnimation::Fire(tEventRecipient* recipient, void* userData, float from, float to) {
    if (from == 0.0f) {
        from = -0.00001f;
    }
    for (int i = 0; i < m_count; i++) {
        tEvent* event = m_events[i];
        if (event && m_times[i] > from && m_times[i] <= to) {
            recipient->HandleEvent(event, userData);
        }
    }
}

// 0x8016CBAC
tEventAnimation::tEventAnimation(int count) {
    m_count = count;
    if (m_count == 0) {
        m_times = 0;
        m_events = 0;
    } else {
        m_times = new float[m_count];
        m_events = new tEvent*[m_count];
        for (int i = 0; i < m_count; i++) {
            m_events[i] = 0;
            m_times[i] = 0.0f;
        }
    }
}

// 0x8016CC98
tEventAnimation::~tEventAnimation() {
    for (int i = 0; i < m_count; i++) {
        if (m_events[i]) {
            m_events[i]->Release();
        }
    }
    delete[] m_times;
    delete[] m_events;
}

// 0x8016CD64
tEventController::tEventController() {
    m_recipient = 0;
    m_userData = 0;
    m_lastFrame = 0.0f;
}

// 0x8016CDB4
tEventController::~tEventController() {}

// 0x8016CE18
tFrameController* tEventController::Clone() {
    return new tEventController(*this);
}

// 0x8016CEC4
void tEventController::SetRecipient(tEventRecipient* recipient) {
    m_recipient = recipient;
}

// 0x8016CECC
tEventRecipient* tEventController::GetRecipient() const {
    return m_recipient;
}

// 0x8016CED4
void tEventController::SetUserData(void* data) {
    m_userData = data;
}

// 0x8016CEDC
void* tEventController::GetUserData() const {
    return m_userData;
}

// 0x8016CEE4
bool tEventController::ValidAnimation(tAnimation* anim) {
    return dynamic_cast<tEventAnimation*>(anim) != 0;
}

// 0x8016CF24
void tEventController::SetAnimation(tAnimation* anim) {
    tSimpleFrameController::SetAnimation(anim);
    m_lastFrame = m_frame;
}

// 0x8016CF58
void tEventController::SetAnimation(tAnimation* anim, float frame, float blendFrames) {
    tSimpleFrameController::SetAnimation(anim, frame, blendFrames);
    m_lastFrame = m_frame;
}

// 0x8016CF8C
void tEventController::Update() {
    if (m_lastFrame != m_frame) {
        tEventAnimation* anim = dynamic_cast<tEventAnimation*>(m_animation);
        if (anim && m_recipient) {
            if (m_lastFrame > m_frame) {
                // wrapped around: fire to the end, then from the start
                anim->Fire(m_recipient, m_userData, anim->RelativeFrame(m_lastFrame, -1.0f, -1.0f),
                           anim->RelativeFrame((float)anim->m_numFrames, -1.0f, -1.0f));
                anim->Fire(m_recipient, m_userData, anim->RelativeFrame(0.0f, -1.0f, -1.0f),
                           anim->RelativeFrame(m_frame, -1.0f, -1.0f));
            } else {
                anim->Fire(m_recipient, m_userData, anim->RelativeFrame(m_lastFrame, -1.0f, -1.0f),
                           anim->RelativeFrame(m_frame, -1.0f, -1.0f));
            }
            m_lastFrame = m_frame;
        }
    }
}

// 0x8016D238
tEntity* tEventAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    return 0;
}

// @rename 0x8016D240 __dt__21tEventAnimationLoaderFv


