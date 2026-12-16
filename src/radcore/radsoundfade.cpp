// UNIT-NOTE: radcore/radsoundfade.cpp: .text 0x801EB4F8-0x801EC104, .data 0x80266A50-0x80266BD8.
#include "radcore/radsoundutil.h"
#include "radcore/radweakcallbackwrapper.h"

class radSoundFade : public IRadSoundFade, public IRadTimerCallback, public radRefCount {
public:
    radSoundFade(radMemoryAllocator allocator);
    virtual ~radSoundFade();
    virtual void UpdateValue();
    virtual void NotifyCallbacks();
    virtual void OnTimerDone(unsigned int elapsedTime, void* userData);

    virtual void AddRef();
    virtual void Release();
    virtual void SetRange(float min, float max);
    virtual void GetRange(float* min, float* max);
    virtual void SetFadeTime(unsigned int milliseconds);
    virtual unsigned int GetFadeTime();
    virtual void SetUpdateInterval(unsigned int milliseconds);
    virtual unsigned int GetUpdateInterval();
    virtual void SetValue(float value);
    virtual float GetValue();
    virtual void AddObject(IRefCount* object, const char* method);
    virtual void RemoveObject(IRefCount* object, const char* method);
    virtual void Fade(bool toMax);
    virtual void RegisterCallback(radSoundFadeCallback callback, void* userData);
    virtual void UnregisterCallback(radSoundFadeCallback callback, void* userData);
    virtual radSoundFadeState GetState();

    // Recomputes the step per update and the target value.
    void Recalculate() {
        float range = __fabsf(m_max - m_min);
        m_step = range / (float)(m_fadeTime / m_xTimer.Get()->GetTimeout());
        m_target = m_toMax ? m_max : m_min;
    }

    radMemoryAllocator m_allocator;          // 0x14
    unsigned int m_fadeTime;                 // 0x18
    float m_max;                             // 0x1C
    float m_min;                             // 0x20
    float m_step;                            // 0x24
    float m_target;                          // 0x28
    float m_value;                           // 0x2C
    bool m_toMax;                            // 0x30
    radSoundFadeState m_lastState;           // 0x34
    ref<IRadTimer> m_xTimer;                 // 0x38
    ref<IRadTypeInfoDistributor> m_xDistributor; // 0x3C
    ref<IRadObjectList> m_xCallbacks;        // 0x40
};

// 0x801EB4F8
IRadSoundFade* radSoundFadeCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundFade(allocator);
}

// 0x801EB53C
radSoundFade::radSoundFade(radMemoryAllocator allocator)
    : radRefCount(0), m_allocator(allocator), m_fadeTime(1000), m_max(1.0f), m_min(0.0f),
      m_step(0.0f), m_target(0.0f), m_value(0.0f), m_toMax(true),
      m_lastState(radSoundFadeState_Min) {
    fn_801F799C()->GetRootTimerList()->CreateTimer(&m_xTimer, 16, this, 0, true, 0);
    m_xDistributor = radTypeInfoDistributorCreate(m_allocator);
    radObjectListCreate(&m_xCallbacks, m_allocator);
    float range = __fabsf(m_max - m_min);
    m_step = range / (float)(m_fadeTime / m_xTimer->GetTimeout());
    m_target = m_toMax ? m_max : m_min;
}

// 0x801EB73C
void radSoundFade::AddRef() {
    radRefCount::AddRef();
}

// 0x801EB74C
void radSoundFade::Release() {
    radRefCount::Release();
}

// 0x801EB7A8
void radSoundFade::SetRange(float min, float max) {
    m_min = min;
    m_max = max;
    Recalculate();
}

// 0x801EB848
void radSoundFade::GetRange(float* min, float* max) {
    if (min != 0) {
        *min = m_min;
    }
    if (max != 0) {
        *max = m_max;
    }
}

// 0x801EB86C
void radSoundFade::SetFadeTime(unsigned int milliseconds) {
    m_fadeTime = milliseconds;
    Recalculate();
}

// 0x801EB908
unsigned int radSoundFade::GetFadeTime() {
    return m_fadeTime;
}

// 0x801EB910
void radSoundFade::AddObject(IRefCount* object, const char* method) {
    m_xDistributor.Get()->AddMethod(object, method);
    m_xDistributor->Distribute((radTypeInfoArg*)(&m_value), 1);
}

// 0x801EB968
void radSoundFade::RemoveObject(IRefCount* object, const char* method) {
    m_xDistributor->RemoveMethod(object, method);
}

// 0x801EB998
void radSoundFade::UpdateValue() {
    m_xDistributor->Distribute((radTypeInfoArg*)(&m_value), 1);
}

// 0x801EB9D4
void radSoundFade::Fade(bool toMax) {
    m_toMax = toMax;
    Recalculate();
    NotifyCallbacks();
    m_xTimer.Get()->Start();
}

// 0x801EBA98
// NONMATCHING: stack layout only (the wrapper ref sits one slot lower in the original)
void radSoundFade::RegisterCallback(radSoundFadeCallback callback, void* userData) {
    ref<IRadWeakCallbackWrapper> xWrapper;
    radWeakCallbackWrapperCreate(&xWrapper, m_allocator);
    xWrapper->SetWeakCallback((void*)callback);
    xWrapper->SetUserData(userData);
    m_xCallbacks.Get()->AddObject(xWrapper);
}

// 0x801EBB44
void radSoundFade::UnregisterCallback(radSoundFadeCallback callback, void* userData) {
    IRadWeakCallbackWrapper* pWrapper;
    for (unsigned int i = 0; i < m_xCallbacks->GetSize(); i++) {
        pWrapper = (IRadWeakCallbackWrapper*)m_xCallbacks.Get()->GetAt(i);
        if (pWrapper->GetWeakCallback() == (void*)callback && pWrapper->GetUserData() == userData) {
            m_xCallbacks->RemoveObject(pWrapper);
            return;
        }
    }
}

// 0x801EBC08
void radSoundFade::NotifyCallbacks() {
    if (m_lastState != GetState()) {
        m_lastState = GetState();
        IRadWeakCallbackWrapper* pWrapper;
        for (unsigned int i = 0; i < m_xCallbacks->GetSize(); i++) {
            pWrapper = (IRadWeakCallbackWrapper*)m_xCallbacks.Get()->GetAt(i);
            ((radSoundFadeCallback)pWrapper->GetWeakCallback())(pWrapper->GetUserData(), m_lastState);
        }
    }
}

// 0x801EBCE4
radSoundFadeState radSoundFade::GetState() {
    if (m_target == m_value) {
        return m_target == m_min ? radSoundFadeState_Min : radSoundFadeState_Max;
    } else {
        return m_target == m_min ? radSoundFadeState_ToMin : radSoundFadeState_ToMax;
    }
}

// 0x801EBD2C
void radSoundFade::SetUpdateInterval(unsigned int milliseconds) {
    m_xTimer.Get()->SetTimeout(milliseconds);
    Recalculate();
}

// 0x801EBDD8
unsigned int radSoundFade::GetUpdateInterval() {
    return m_xTimer->GetTimeout();
}

// 0x801EBE08
void radSoundFade::SetValue(float value) {
    m_value = value;
    Recalculate();
    UpdateValue();
}

// 0x801EBEB8
float radSoundFade::GetValue() {
    return m_value;
}

// 0x801EBEC0
void radSoundFade::OnTimerDone(unsigned int elapsedTime, void* userData) {
    float delta = m_step * (float)(elapsedTime / m_xTimer.Get()->GetTimeout());
    if (m_value < m_target) {
        m_value += delta;
        if (m_value >= m_target) {
            m_value = m_target;
        }
        UpdateValue();
    } else if (m_value > m_target) {
        m_value -= delta;
        if (m_value <= m_target) {
            m_value = m_target;
        }
        UpdateValue();
    }
    if (m_value == m_target) {
        m_xTimer->Stop();
        NotifyCallbacks();
    }
}

// 0x801EBFDC
radSoundFade::~radSoundFade() {
}

// @rename 0x801EC0F4 @4@OnTimerDone__12radSoundFadeFUiPv
// @rename 0x801EC0FC @8@__dt__12radSoundFadeFv
