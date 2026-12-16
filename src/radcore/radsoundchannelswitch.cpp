// UNIT-NOTE: radcore/radsoundchannelswitch.cpp: .text 0x801ED048-0x801ED42C, .data 0x80267128-0x80267250.
#include "radcore/radsoundutil.h"

class radSoundChannelSwitch : public IRadSoundChannelSwitch, public radRefCount {
public:
    radSoundChannelSwitch(radMemoryAllocator allocator);
    virtual ~radSoundChannelSwitch();

    virtual void AddRef();
    virtual void Release();
    virtual void SetValueA(float value);
    virtual float GetValueA();
    virtual void SetValueB(float value);
    virtual float GetValueB();
    virtual void SetSwitch(bool on);
    virtual bool GetSwitch();
    virtual void AddObject(IRefCount* object, const char* method);
    virtual void RemoveObject(IRefCount* object, const char* method);

    // Distributes the selected value.
    void Distribute() { m_xDistributor->Distribute((radTypeInfoArg*)(m_on ? &m_valueA : &m_valueB), 1); }

    unsigned int m_unused10;                     // 0x10 (never written)
    ref<IRadTypeInfoDistributor> m_xDistributor; // 0x14
    float m_valueA;                              // 0x18
    float m_valueB;                              // 0x1C
    bool m_on;                                   // 0x20
};

// 0x801ED048
IRadSoundChannelSwitch* radSoundChannelSwitchCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundChannelSwitch(allocator);
}

// 0x801ED08C
radSoundChannelSwitch::radSoundChannelSwitch(radMemoryAllocator allocator)
    : radRefCount(0), m_valueA(1.0f), m_valueB(1.0f), m_on(true) {
    m_xDistributor = radTypeInfoDistributorCreate(allocator);
}

// 0x801ED17C
radSoundChannelSwitch::~radSoundChannelSwitch() {
}

// 0x801ED234
void radSoundChannelSwitch::AddRef() {
    radRefCount::AddRef();
}

// 0x801ED244
void radSoundChannelSwitch::Release() {
    radRefCount::Release();
}

// 0x801ED2A0
void radSoundChannelSwitch::SetValueA(float value) {
    m_valueA = value;
    if (m_on == true) {
        Distribute();
    }
}

// 0x801ED2F8
float radSoundChannelSwitch::GetValueA() {
    return m_valueA;
}

// 0x801ED300
void radSoundChannelSwitch::SetValueB(float value) {
    m_valueB = value;
    if (m_on == false) {
        Distribute();
    }
}

// 0x801ED354
float radSoundChannelSwitch::GetValueB() {
    return m_valueB;
}

// 0x801ED35C
void radSoundChannelSwitch::SetSwitch(bool on) {
    if (m_on != on) {
        m_on = on;
        Distribute();
    }
}

// 0x801ED3BC
bool radSoundChannelSwitch::GetSwitch() {
    return m_on;
}

// 0x801ED3C4
void radSoundChannelSwitch::AddObject(IRefCount* object, const char* method) {
    m_xDistributor->AddMethod(object, method);
}

// 0x801ED3F4
void radSoundChannelSwitch::RemoveObject(IRefCount* object, const char* method) {
    m_xDistributor->RemoveMethod(object, method);
}

// @rename 0x801ED424 @4@__dt__21radSoundChannelSwitchFv
