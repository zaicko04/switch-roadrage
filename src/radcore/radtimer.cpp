// UNIT-NOTE: radcore radTimer TU (radTimerList and radTimer): .text 0x801E3854-0x801E40D8 (ends
// with the radTimerList dtor thunk 0x801E40D0), .data 0x80265870-0x802659D8,
// .sbss 0x802A9A70-0x802A9A98.
#include "radcore/radtimer.h"
#include "sdk/os.h"

static unsigned int s_initializeCount; // 0x802A9A70
static bool s_baseTimeValid;           // 0x802A9A74
static OSTime s_unk78;                 // 0x802A9A78
static OSTime s_milliseconds;          // 0x802A9A80
static OSTime s_baseTime;              // 0x802A9A88
static OSTime s_seconds;               // 0x802A9A90
// @data 0x802A9A70 s_initializeCount
// @data 0x802A9A74 s_baseTimeValid
// @data 0x802A9A78 s_unk78
// @data 0x802A9A80 s_milliseconds
// @data 0x802A9A88 s_baseTime
// @data 0x802A9A90 s_seconds

// 0x801E3854
void fn_801E3854() {
    s_initializeCount++;
    if (s_initializeCount == 1) {
        s_unk78 = 0;
        s_milliseconds = 0;
        s_seconds = 0;
    }
}

// 0x801E388C
void fn_801E388C() {
    s_initializeCount--;
}

// 0x801E389C
unsigned int fn_801E389C() {
    OSTime now = OSGetTime();
    if (!s_baseTimeValid) {
        s_baseTimeValid = true;
        s_baseTime = now;
    }
    s_milliseconds = OSTicksToMilliseconds(now - s_baseTime);
    return (unsigned int)s_milliseconds;
}

// 0x801E3910
unsigned int fn_801E3910() {
    OSTime now = OSGetTime();
    if (!s_baseTimeValid) {
        s_baseTimeValid = true;
        s_baseTime = now;
    }
    s_seconds = (now - s_baseTime) / OS_TIMER_CLOCK;
    return (unsigned int)s_seconds;
}

// 0x801E397C
void fn_801E397C(IRadTimerList** list, unsigned int numTimers, radMemoryAllocator allocator) {
    *list = new (allocator) radTimerList(numTimers, allocator);
}

// 0x801E39D4
radTimerList::radTimerList(unsigned int numTimers, radMemoryAllocator allocator)
    : m_refCount(1), m_serviced(false), m_numTimers(numTimers) {
    fn_801D16B0(&m_pTimerPool, sizeof(radTimer), numTimers, false, 0, allocator);
    m_pTimers = (radTimer**)fn_801D1564(allocator, numTimers * sizeof(radTimer*));
    for (unsigned int i = 0; i < numTimers; i++) {
        m_pTimers[i] = 0;
    }
}

// 0x801E3AB0
radTimerList::~radTimerList() {
    fn_801D148C(m_pTimers);
    m_pTimerPool->Release();
}

// 0x801E3B44
void radTimerList::AddRef() {
    m_refCount++;
}

// 0x801E3B54
void radTimerList::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801E3BA4
void radTimerList::CreateTimer(IRadTimer** timer, unsigned int timeout, IRadTimerCallback* callback,
                               void* userData, bool start, int type) {
    *timer = new (this) radTimer(this, timeout, callback, userData, start, type);
}

// 0x801E3C18
void radTimerList::Service() {
    Service(fn_801E389C());
}

// 0x801E3CAC
void radTimerList::Service(unsigned int milliseconds) {
    radTimer* timer;
    unsigned int elapsed;
    unsigned int i;
    if (!m_serviced) {
        m_lastTime = milliseconds;
        m_serviced = true;
    } else {
        elapsed = milliseconds - m_lastTime;
        m_lastTime = milliseconds;
        if (elapsed != 0) {
            for (i = 0; i < m_numTimers; i++) {
                if (m_pTimers[i] != 0) {
                    timer = m_pTimers[i];
                    timer->m_elapsed += elapsed;
                    if (timer->m_elapsed >= timer->m_timeout) {
                        if (timer->m_type == 1) {
                            timer->Stop();
                        }
                        unsigned int timerElapsed = timer->m_elapsed;
                        timer->m_elapsed = 0;
                        if (timer->m_callback != 0) {
                            timer->m_callback->OnTimerDone(timerElapsed, timer->m_userData);
                        }
                    }
                }
            }
        }
    }
}

// 0x801E3D98
radTimer::radTimer(radTimerList* list, unsigned int timeout, IRadTimerCallback* callback,
                   void* userData, bool start, int type)
    : m_refCount(1), m_type(type), m_timeout(timeout), m_running(false), m_callback(callback),
      m_userData(userData), m_pTimerList(list) {
    list->AddRef();
    if (start) {
        Start();
    }
}

// 0x801E3E40
radTimer::~radTimer() {
    if (m_running) {
        Stop();
    }
}

// 0x801E3EB0
void* radTimer::operator new(unsigned long size, radTimerList* list) {
    return list->m_pTimerPool->GetMemory();
}

// 0x801E3EE0
void radTimer::AddRef() {
    m_refCount++;
}

// 0x801E3EF0
void radTimer::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        radTimerList* list = m_pTimerList;
        this->~radTimer();
        list->m_pTimerPool->FreeMemory(this);
        list->Release();
    }
}

// 0x801E3F78
void radTimer::Start() {
    if (!m_running) {
        m_elapsed = 0;
        m_running = true;
        for (unsigned int i = 0; i < m_pTimerList->m_numTimers; i++) {
            if (m_pTimerList->m_pTimers[i] == 0) {
                m_pTimerList->m_pTimers[i] = this;
                return;
            }
        }
    }
}

// 0x801E3FD0
void radTimer::Stop() {
    if (m_running) {
        m_running = false;
        for (unsigned int i = 0; i < m_pTimerList->m_numTimers; i++) {
            if (m_pTimerList->m_pTimers[i] == this) {
                m_pTimerList->m_pTimers[i] = 0;
                return;
            }
        }
    }
}

// 0x801E4024
void radTimer::RegisterCallback(IRadTimerCallback* callback, void* userData) {
    m_callback = callback;
    m_userData = userData;
}

// 0x801E4030
void radTimer::UnregisterCallback() {
    m_callback = 0;
}

// 0x801E403C
unsigned int radTimer::GetTimeout() {
    return m_timeout;
}

// 0x801E4044
void radTimer::SetTimeout(unsigned int timeout) {
    if (m_running) {
        Stop();
        m_timeout = timeout;
        Start();
    } else {
        m_timeout = timeout;
    }
}

// 0x801E40B0
int radTimer::GetType() {
    return m_type;
}

// 0x801E40B8
void radTimer::SetType(int type) {
    m_type = type;
}

// 0x801E40C0
bool radTimer::IsStopped() {
    return !m_running;
}

// @rename 0x801E40D0 @4@__dt__12radTimerListFv
