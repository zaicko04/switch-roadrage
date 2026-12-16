// UNIT-NOTE: radcore/radsoundknob.cpp: .text 0x801EC4C4-0x801EC7F0, .data 0x80266CF0-0x80266DE8.
#include "radcore/radsoundutil.h"

class radSoundKnob : public IRadSoundKnob, public radRefCount {
public:
    radSoundKnob(radMemoryAllocator allocator);
    virtual ~radSoundKnob();

    virtual void AddRef();
    virtual void Release();
    virtual void AddObject(IRefCount* object, const char* method);
    virtual void RemoveObject(IRefCount* object, const char* method);
    virtual void SetValue(float value);
    virtual float GetValue();

    float m_value;                               // 0x10
    ref<IRadTypeInfoDistributor> m_xDistributor; // 0x14
};

// 0x801EC4C4
IRadSoundKnob* radSoundKnobCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundKnob(allocator);
}

// 0x801EC508
radSoundKnob::radSoundKnob(radMemoryAllocator allocator) : radRefCount(0), m_value(1.0f) {
    m_xDistributor = radTypeInfoDistributorCreate(allocator);
}

// 0x801EC5EC
void radSoundKnob::AddRef() {
    radRefCount::AddRef();
}

// 0x801EC5FC
void radSoundKnob::Release() {
    radRefCount::Release();
}

// 0x801EC658
void radSoundKnob::AddObject(IRefCount* object, const char* method) {
    m_xDistributor.Get()->AddMethod(object, method);
    m_xDistributor->Distribute((radTypeInfoArg*)(&m_value), 1);
}

// 0x801EC6B0
void radSoundKnob::RemoveObject(IRefCount* object, const char* method) {
    m_xDistributor->RemoveMethod(object, method);
}

// 0x801EC6E0
void radSoundKnob::SetValue(float value) {
    if (m_value != value) {
        m_value = value;
        m_xDistributor->Distribute((radTypeInfoArg*)(&m_value), 1);
    }
}

// 0x801EC728
float radSoundKnob::GetValue() {
    return m_value;
}

// 0x801EC730
radSoundKnob::~radSoundKnob() {
}

// @rename 0x801EC7E8 @4@__dt__12radSoundKnobFv
