// UNIT-NOTE: radcore/radsoundhalsystemgcn.cpp (real name unknown: the radsound GameCube HAL system):
// .text 0x801F6EE4-0x801F7A7C, .sdata2 0x802ABF98, .sbss 0x802A9B70.
// GameCube-only backend: done at the GC bar (regalloc / scheduling only).
#pragma auto_inline off
#include "radcore/radsoundvoicegcn.h"
#include "radcore/radobjectlist.h" // radObjectListCreate
#include "radcore/radtimer.h"      // fn_801E397C (radTimerListCreate)

extern "C" {
void* memset(void* dst, int value, unsigned long n);
}

#include "sdk/ai.h" // fn_800DCC9C (AIInit)
#include "sdk/ar.h" // fn_800DD27C / fn_800DD2E4 (ARAlloc / ARFree)
#include "sdk/os.h" // fn_800D0DE4 / fn_800D0E64 (OSGet/SetSoundMode)

radSoundHalSystem* radSoundHalSystem::s_pInstance;

static void radSoundHalSystemAxCallback();

// 0x801F6EE4
// NONMATCHING: GC backend, regalloc/scheduling only
radSoundHalSystem::radSoundHalSystem()
    : radRefCount(1), m_loadsInProgress(0), m_allocator(0), m_aramBase(0),
      m_outputMode(radSoundOutputMode_Stereo) {
    s_pInstance = this;

    fn_801EFD84();
    fn_800DCC9C(0);
    fn_800D27B4();
    fn_800ED5CC();

    radObjectListCreate(&m_xLoadQueue, m_thisAllocator);
    fn_801E397C(&m_xTimerList, 100, m_thisAllocator);
    fn_801EE7C0(m_thisAllocator);

    fn_800D3B50(radSoundHalSystemAxCallback);

    for (int i = 0; i < 2; i++) {
        m_auxGain[i] = 0.0f;
    }

    fn_800D300C(radSoundEffectGcn::NullAuxCallback, 0);
    fn_800D3018(radSoundEffectGcn::NullAuxCallback, 0);
}

// 0x801F70A0
static void radSoundHalSystemAxCallback() {
    fn_800ED6D0();
}

// 0x801F70C0
// NONMATCHING: GC backend, regalloc/scheduling only
radSoundHalSystem::~radSoundHalSystem() {
    fn_801F7B54();
    fn_801EFE0C();
    fn_800DD2E4(&m_aramBase);
    radSoundBufferAsyncRequestGcn::Terminate();
    fn_801EE8EC();
    fn_800ED6CC();
    fn_800D27E8();
}

// 0x801F7208
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundHalSystem::Initialize(unsigned int soundMemorySize, radMemoryAllocator allocator) {
    m_allocator = allocator;
    m_aramBase = fn_800DD27C(soundMemorySize + 0x20);
    radMemoryAllocator thisAllocator = m_thisAllocator;
    fn_801EFD88(fn_801D1638(m_aramBase, 0x20), soundMemorySize, 0x20, thisAllocator);

    fn_801F7A8C();
    radSoundBufferAsyncRequestGcn::Initialize(0x20000, m_thisAllocator);

    if (fn_800D0DE4() == 0) {
        SetOutputMode(radSoundOutputMode_Mono, false);
    } else if (fn_800D0DE4() == 1) {
        SetOutputMode(radSoundOutputMode_Stereo, false);
    }
}

// 0x801F72B0
IRadSoundHalMemoryRegion* radSoundHalSystem::GetRootMemoryRegion() {
    return fn_801EFEA0();
}

// 0x801F72D0
radMemoryAllocator radSoundHalSystem::GetAllocator() {
    return m_allocator;
}

// 0x801F72D8
void radSoundHalSystem::SetOutputMode(radSoundOutputMode mode) {
    SetOutputMode(mode, true);
}

// 0x801F72FC
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundHalSystem::SetOutputMode(radSoundOutputMode mode, bool setHardware) {
    m_outputMode = mode;
    if (setHardware) {
        if (mode == radSoundOutputMode_Mono) {
            fn_800D0E64(0);
        } else if (mode == radSoundOutputMode_Stereo) {
            fn_800D0E64(1);
        }
    }

    radSoundVoiceGcn* voice = radLinkedClass<radSoundVoiceGcn>::s_pLinkedClassHead;
    while (voice != 0) {
        voice->UpdateMix();
        voice = voice->m_pLinkedClassNext;
    }
}

// 0x801F736C
radSoundOutputMode radSoundHalSystem::GetOutputMode() {
    return m_outputMode;
}

// 0x801F7374
void radSoundHalSystem::Service() {
    m_xTimerList->Service();
    ServiceLoadQueue();
}

// 0x801F73C4
void radSoundHalSystem::ServiceOncePerFrame() {
    fn_801EE980()->UpdatePositionalSources();
    UpdateAuxEffects();
}

// 0x801F7408
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundHalSystem::UpdateAuxEffects() {
    for (unsigned int i = 0; i < 2; i++) {
        radSoundEffectGcn* effect = m_xAuxEffects[i];
        if (effect != 0 && effect->m_dirty != 0) {
            if (effect->m_dirty & 1) {
                radSoundVoiceGcn::SetEffectAuxGain(effect->m_auxIndex,
                                                   effect->m_gain * effect->m_auxGain);
            }
            if (effect->m_dirty & 2) {
                effect->Update();
            }
            effect->m_dirty = 0;
        }
    }
}

// 0x801F74A8
IRadTimerList* radSoundHalSystem::GetRootTimerList() {
    return m_xTimerList;
}

// 0x801F74B0
void radSoundHalSystem::AddToLoadQueue(IRadSoundHalLoadQueueCallback* callback) {
    m_xLoadQueue->AddObject(callback);
}

// 0x801F74E0
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundHalSystem::ServiceLoadQueue() {
    if (m_loadsInProgress == 0 && m_xLoadQueue->GetSize() != 0) {
        m_loadsInProgress++;
        static_cast<IRadSoundHalLoadQueueCallback*>(m_xLoadQueue->GetAt(0))->OnLoadQueueComplete();
    }
}

// 0x801F7564
void radSoundHalSystem::RemoveFromLoadQueue(IRadSoundHalLoadQueueCallback* callback) {
    m_xLoadQueue->RemoveObject(callback);
    m_loadsInProgress--;
}

// 0x801F75AC
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundHalSystem::SetAuxEffect(unsigned int aux, IRadSoundHalEffect* pEffect) {
    radSoundEffectGcn* effect = dynamic_cast<radSoundEffectGcn*>(pEffect);
    radSoundEffectGcn* old = m_xAuxEffects[aux];
    if (effect != old) {
        if (old != 0) {
            if (old->m_enabled == true) {
                old->UnregisterAuxCallback();
            }
            old->Detach();
            old->m_auxIndex = (unsigned int)-1;
        }

        m_xAuxEffects[aux] = effect;

        if (m_xAuxEffects[aux] != 0) {
            m_xAuxEffects[aux]->SetAuxGain(m_auxGain[aux]);
            radSoundEffectGcn* attached = m_xAuxEffects[aux];
            attached->m_auxIndex = aux;
            attached->Attach();
            if (attached->m_enabled == true) {
                attached->RegisterAuxCallback();
            }
        } else if (aux == 0) {
            fn_800D300C(radSoundEffectGcn::NullAuxCallback, 0);
        } else if (aux == 1) {
            fn_800D3018(radSoundEffectGcn::NullAuxCallback, 0);
        }
    }
}

// 0x801F772C
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundEffectGcn::RegisterAuxCallback() {
    radSoundAuxCallback callback = 0;
    void* context = 0;
    GetCallback(&callback, &context);
    if (m_auxIndex == 0) {
        fn_800D300C(callback, context);
    } else if (m_auxIndex == 1) {
        fn_800D3018(callback, context);
    }
}

// 0x801F77A8
void radSoundEffectGcn::UnregisterAuxCallback() {
    if (m_auxIndex == 0) {
        fn_800D300C(radSoundEffectGcn::NullAuxCallback, 0);
    } else if (m_auxIndex == 1) {
        fn_800D3018(radSoundEffectGcn::NullAuxCallback, 0);
    }
}

// 0x801F77FC
IRadSoundHalEffect* radSoundHalSystem::GetAuxEffect(unsigned int aux) {
    return m_xAuxEffects[aux];
}

// 0x801F780C
void radSoundHalSystem::SetAuxGain(unsigned int aux, float gain) {
    if (m_auxGain[aux] != gain) {
        m_auxGain[aux] = gain;
        if (m_xAuxEffects[aux] != 0) {
            m_xAuxEffects[aux]->SetAuxGain(m_auxGain[aux]);
        }
    }
}

// 0x801F7858
float radSoundHalSystem::GetAuxGain(unsigned int aux) {
    return m_auxGain[aux];
}

// 0x801F7868
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundHalSystem::GetStats(radSoundHalSystemStats* stats) {
    memset(stats, 0, sizeof(radSoundHalSystemStats));

    radSoundVoiceGcn* voice = radLinkedClass<radSoundVoiceGcn>::s_pLinkedClassHead;
    while (voice != 0) {
        if (voice->GetPositional()) {
            stats->m_numPositionalVoices++;
            if (voice->IsHardwarePlaying()) {
                stats->m_numPositionalVoicesPlaying++;
            }
        } else {
            stats->m_numVoices++;
            if (voice->IsHardwarePlaying()) {
                stats->m_numVoicesPlaying++;
            }
        }
        voice = voice->m_pLinkedClassNext;
    }

    radSoundBufferGcn* buffer = radLinkedClass<radSoundBufferGcn>::s_pLinkedClassHead;
    while (buffer != 0) {
        stats->m_numBuffers++;
        stats->m_bufferMemory += buffer->GetSizeInBytes();
        buffer = buffer->m_pLinkedClassNext;
    }

    stats->m_unk18 = 0;
    fn_801EFEA0()->GetStats(&stats->m_memoryFree, 0, 0, true);
}

extern "C" {

// 0x801F799C
IRadSoundHalSystem* fn_801F799C() {
    return radSoundHalSystem::s_pInstance;
}

// 0x801F79A4
void fn_801F79A4(radMemoryAllocator allocator) {
    new (allocator) radSoundHalSystem;
}

// 0x801F79D8
void fn_801F79D8() {
    radSoundHalSystem::s_pInstance->Release();
}

} // extern "C"

// @rename 0x801F702C __dt__24ref<17radSoundEffectGcn>Fv
// @rename 0x801F7094 __ct__24ref<17radSoundEffectGcn>Fv
// @rename 0x801F7A08 Release__17radSoundHalSystemFv
// @rename 0x801F7A64 AddRef__17radSoundHalSystemFv
// @rename 0x801F7A74 @4@__dt__17radSoundHalSystemFv
// @rename 0x801D2C80 radObjectListCreate__FPP14IRadObjectListi
// @data 0x80205F64 __vt__9IRefCount
// @data 0x80268F20 __vt__18IRadSoundHalSystem
// @data 0x802A9B70 s_pInstance__17radSoundHalSystem
