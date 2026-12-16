// UNIT-NOTE: radcore/radsoundmultiplier.cpp: .text 0x801EC104-0x801EC4C4, .data 0x80266BD8-0x80266CF0.
#include "radcore/radsoundutil.h"

class radSoundMultiplier : public IRadSoundMultiplier, public radRefCount {
public:
    radSoundMultiplier(radMemoryAllocator allocator);
    virtual ~radSoundMultiplier();

    virtual void AddRef();
    virtual void Release();
    virtual void AddObject(IRefCount* object, const char* method);
    virtual void RemoveObject(IRefCount* object, const char* method);
    virtual void SetValueA(float value);
    virtual float GetValueA();
    virtual void SetValueB(float value);
    virtual float GetValueB();
    virtual float GetValue();

    ref<IRadTypeInfoDistributor> m_xDistributor; // 0x10
    float m_valueA;                              // 0x14
    float m_valueB;                              // 0x18
};

// 0x801EC104
IRadSoundMultiplier* radSoundMultiplierCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundMultiplier(allocator);
}

// 0x801EC148
radSoundMultiplier::radSoundMultiplier(radMemoryAllocator allocator)
    : radRefCount(0), m_valueA(1.0f), m_valueB(1.0f) {
    m_xDistributor = radTypeInfoDistributorCreate(allocator);
}

// 0x801EC230
void radSoundMultiplier::AddRef() {
    radRefCount::AddRef();
}

// 0x801EC240
void radSoundMultiplier::Release() {
    radRefCount::Release();
}

// 0x801EC29C
void radSoundMultiplier::AddObject(IRefCount* object, const char* method) {
    m_xDistributor.Get()->AddMethod(object, method);
    float value = m_valueA * m_valueB;
    m_xDistributor->Distribute((radTypeInfoArg*)(&value), 1);
}

// 0x801EC304
void radSoundMultiplier::RemoveObject(IRefCount* object, const char* method) {
    m_xDistributor->RemoveMethod(object, method);
}

// 0x801EC334
float radSoundMultiplier::GetValue() {
    return m_valueA * m_valueB;
}

// 0x801EC344
void radSoundMultiplier::SetValueA(float value) {
    if (value != m_valueA) {
        m_valueA = value;
        float product = radSoundMultiplier::GetValue();
        m_xDistributor->Distribute((radTypeInfoArg*)(&product), 1);
    }
}

// 0x801EC39C
float radSoundMultiplier::GetValueA() {
    return m_valueA;
}

// 0x801EC3A4
void radSoundMultiplier::SetValueB(float value) {
    if (value != m_valueB) {
        m_valueB = value;
        float product = radSoundMultiplier::GetValue();
        m_xDistributor->Distribute((radTypeInfoArg*)(&product), 1);
    }
}

// 0x801EC3FC
float radSoundMultiplier::GetValueB() {
    return m_valueB;
}

// 0x801EC404
radSoundMultiplier::~radSoundMultiplier() {
}

// @rename 0x801EC4BC @4@__dt__18radSoundMultiplierFv
