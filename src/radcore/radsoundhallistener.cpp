// UNIT-NOTE: radcore/radsoundhallistener.cpp: .text 0x801EE7C0-0x801EF478, .data 0x802675D0-0x802677B0,
// .sdata2 0x802ABF30-0x802ABF70, .sbss 0x802A9B30.
#include "radcore/radsoundhallistener.h"

#include "msl/math.h" // fn_80102EF4 (acosf), fn_80103708 (powf)

extern "C" float sqrtf(float x);

// TODO(header): MSL math.h sqrtf body (inlined once below; the other square roots in this TU
// are calls to the out-of-line sqrtf).
inline float radSoundSqrt(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}
// end TODO(header)

inline float radSoundVector::GetLength() const {
    return sqrtf(x * x + y * y + z * z);
}

// @data 0x802A9B30 s_pInstance__19radSoundHalListener
radSoundHalListener* radSoundHalListener::s_pInstance;

extern "C" {

// 0x801EE7C0
void fn_801EE7C0(radMemoryAllocator allocator) {
    new (allocator) radSoundHalListener(allocator);
}

}

// 0x801EE804
radSoundHalListener::radSoundHalListener(radMemoryAllocator allocator) : radRefCount(1) {
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_velocity.x = 0.0f;
    m_velocity.y = 0.0f;
    m_velocity.z = 0.0f;
    m_front.x = 0.0f;
    m_front.y = 0.0f;
    m_front.z = 1.0f;
    m_top.x = 0.0f;
    m_top.y = 1.0f;
    m_top.z = 0.0f;
    m_distanceFactor = 1.0f;
    m_dopplerFactor = 1.0f;
    m_rolloffFactor = 1.0f;
    s_pInstance = this;
    radObjectListCreate((IRadObjectList**)&m_xSources, allocator);
}

extern "C" {

// 0x801EE8EC
void fn_801EE8EC() {
    radSoundHalListener::s_pInstance->Release();
}

}

// 0x801EE91C
void radSoundHalListener::Release() {
    radRefCount::Release();
}

extern "C" {

// 0x801EE978
IRadSoundSoftwareListener* fn_801EE978() {
    return radSoundHalListener::s_pInstance;
}

// 0x801EE980
IRadSoundHalListener* fn_801EE980() {
    return radSoundHalListener::s_pInstance;
}

}

// 0x801EE988
void radSoundHalListener::AddRef() {
    radRefCount::AddRef();
}

// 0x801EE998
void radSoundHalListener::SetPosition(const radSoundVector& position) {
    m_position = position;
}

// 0x801EE9B4
void radSoundHalListener::GetPosition(radSoundVector* position) {
    *position = m_position;
}

// 0x801EE9D0
void radSoundHalListener::SetVelocity(const radSoundVector& velocity) {
    m_velocity = velocity;
}

// 0x801EE9EC
void radSoundHalListener::GetVelocity(radSoundVector* velocity) {
    *velocity = m_velocity;
}

// 0x801EEA08
void radSoundHalListener::SetOrientation(const radSoundVector* front, const radSoundVector* top) {
    if (front != 0) {
        m_front = *front;
    }
    if (top != 0) {
        m_top = *top;
    }
}

// 0x801EEA4C
void radSoundHalListener::GetOrientation(radSoundVector* front, radSoundVector* top) {
    if (front != 0) {
        *front = m_front;
    }
    if (top != 0) {
        *top = m_top;
    }
}

// 0x801EEA90
void radSoundHalListener::SetDistanceFactor(float factor) {
    m_distanceFactor = factor;
}

// 0x801EEA98
float radSoundHalListener::GetDistanceFactor() {
    return m_distanceFactor;
}

// 0x801EEAA0
void radSoundHalListener::SetDopplerFactor(float factor) {
    m_dopplerFactor = factor;
}

// 0x801EEAA8
float radSoundHalListener::GetDopplerFactor() {
    return m_dopplerFactor;
}

// 0x801EEAB0
void radSoundHalListener::SetRolloffFactor(float factor) {
    m_rolloffFactor = factor;
}

// 0x801EEAB8
float radSoundHalListener::GetRolloffFactor() {
    return m_rolloffFactor;
}

// 0x801EEAC0
void radSoundHalListener::AddPositionalSource(IRadSoundSoftwarePositional* source) {
    ref<IRadWeakInterfaceWrapper> xWrapper;
    radMemoryAllocator allocator = m_thisAllocator;
    radWeakInterfaceWrapperCreate(&xWrapper, allocator);
    xWrapper->SetWeakInterface(source);
    m_xSources->AddObject(xWrapper);
}

// 0x801EEB54
void radSoundHalListener::RemovePositionalSource(IRadSoundSoftwarePositional* source) {
    m_xSources.Get()->Reset();
    IRadWeakInterfaceWrapper* wrapper;
    while ((wrapper = (IRadWeakInterfaceWrapper*)m_xSources.Get()->GetNext()) != 0) {
        if (wrapper->GetWeakInterface() == source) {
            m_xSources->RemoveObject(wrapper);
            break;
        }
    }
}

// 0x801EEBEC
void radSoundHalListener::UpdatePositionalSources() {
    if (m_xSources != 0) {
        m_xSources.Get()->Reset();
        IRadWeakInterfaceWrapper* wrapper;
        while ((wrapper = (IRadWeakInterfaceWrapper*)m_xSources->GetNext()) != 0) {
            IRadSoundSoftwarePositional* source =
                (IRadSoundSoftwarePositional*)wrapper->GetWeakInterface();
            radSoundPositionalInfo* info = source->GetPositionalInfo();
            if (info != 0) {
                CalculatePositionalInfo(info);
                source->OnPositionalInfoChanged();
            }
        }
    }
}

// 0x801EECA4
// NONMATCHING: GC backend, regalloc/scheduling only (stack slot layout of the vector temporaries)
void radSoundHalListener::CalculatePositionalInfo(radSoundPositionalInfo* info) {
    // Cone: angle between the source direction and the source -> listener vector.
    float angle;
    if (!(m_position == info->m_position)) {
        float dx = m_position.x - info->m_position.x;
        float dy = m_position.y - info->m_position.y;
        float dz = m_position.z - info->m_position.z;
        float length = sqrtf(dx * dx + dy * dy + dz * dz);
        float directionLength = info->m_direction.GetLength();
        angle = 57.295776f * fn_80102EF4((info->m_direction.x * dx + info->m_direction.y * dy +
                                          info->m_direction.z * dz) /
                                         (directionLength * length));
    } else {
        angle = 0.0f;
    }
    float volume;
    if (angle <= info->m_coneInsideAngle) {
        volume = 1.0f;
    } else if (angle > info->m_coneInsideAngle && angle < info->m_coneOutsideAngle) {
        volume = ((angle - info->m_coneInsideAngle) /
                  (info->m_coneOutsideAngle - info->m_coneInsideAngle)) *
                 (1.0f - info->m_coneOutsideVolume);
    } else {
        volume = info->m_coneOutsideVolume;
    }

    // Distance rolloff.
    float distance = (info->m_position - m_position).GetLength();
    if (distance >= info->m_maxDistance) {
        distance = info->m_maxDistance;
    }
    float rolloff;
    if (distance < info->m_minDistance) {
        rolloff = 1.0f;
    } else {
        rolloff = fn_80103708(1.0f + m_rolloffFactor * (distance - info->m_minDistance) /
                                         info->m_minDistance,
                              -2.0530837f);
    }
    volume = rolloff * volume;

    // Sources behind the listener are quieter.
    {
        radSoundVector toListener = m_position - info->m_position;
        float frontLength = m_front.GetLength();
        float behind = -toListener.Dot(m_front) / (toListener.GetLength() * frontLength);
        if (0.0f != distance && !(behind > 0.0f)) {
            if (behind > -0.58f) {
                volume *= 1.0f - 0.5f * behind / -0.58f;
            } else {
                volume *= 0.5f;
            }
        }
    }
    info->m_volume = volume;

    // Pan: angle to the listener's right vector.
    float pan;
    if (!(m_position == info->m_position)) {
        radSoundVector toListener = m_position - info->m_position;
        radSoundVector right(m_front.y * m_top.z - m_front.z * m_top.y,
                             m_front.z * m_top.x - m_front.x * m_top.z,
                             m_front.x * m_top.y - m_front.y * m_top.x);
        float rightLength = right.GetLength();
        pan = 1.0f - 2.0f * fn_80102EF4(toListener.Dot(right) /
                                        (toListener.GetLength() * rightLength)) /
                         3.1415927f;
    } else {
        pan = 0.0f;
    }
    info->m_pan = pan;

    // Front / back: angle to the listener's front vector.
    float frontBack;
    if (!(m_position == info->m_position)) {
        radSoundVector toListener = m_position - info->m_position;
        float frontLength = m_front.GetLength();
        frontBack = 1.0f - 2.0f * fn_80102EF4(-toListener.Dot(m_front) /
                                              (toListener.GetLength() * frontLength)) /
                               3.1415927f;
    } else {
        frontBack = 0.0f;
    }
    info->m_frontBack = frontBack;

    // Doppler.
    float speed;
    if (!(m_position == info->m_position)) {
        float dx = m_position.x - info->m_position.x;
        float dy = m_position.y - info->m_position.y;
        float dz = m_position.z - info->m_position.z;
        float vx = m_velocity.x - info->m_velocity.x;
        float vy = m_velocity.y - info->m_velocity.y;
        float vz = m_velocity.z - info->m_velocity.z;
        float length = radSoundSqrt(dx * dx + dy * dy + dz * dz);
        speed = -((vx * dx + vy * dy + vz * dz) / length);
    } else {
        speed = 0.0f;
    }
    speed = speed * m_distanceFactor * m_dopplerFactor;
    float pitch;
    if (speed > 0.0f) {
        if (speed >= 345.0f) {
            speed = 344.99f;
        }
        pitch = 345.0f / (345.0f - speed);
    } else if (speed < 0.0f) {
        if (speed <= -345.0f) {
            speed = -344.99f;
        }
        pitch = 1.0f / (345.0f / (345.0f + speed));
    } else {
        pitch = 1.0f;
    }
    info->m_pitch = pitch;
}

// 0x801EF3A4
radSoundVector::radSoundVector(float x, float y, float z) {
    this->x = x;
    this->y = y;
    this->z = z;
}

// 0x801EF3B4
radSoundHalListener::~radSoundHalListener() {
    s_pInstance = 0;
}

// @rename 0x801EF470 @4@__dt__19radSoundHalListenerFv
