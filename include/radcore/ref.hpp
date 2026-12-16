#ifndef RADCORE_REF_HPP
#define RADCORE_REF_HPP

// radcore ref<T>: the intrusive smart pointer over IRefCount objects (AddRef / Release).

#include "radcore/IRefCount.h"

// Old TODO(header) copies used these guards; set them so any copy left over is skipped. A copy
// that came first (still unswitched) wins instead.
#if !defined(RADCORE_REF_DEFINED) && !defined(TODO_HEADER_RADCORE_REF) && \
    !defined(RADCORE_REF_ONLY_TODO_DECLARED)
#define RADCORE_REF_DEFINED
#define TODO_HEADER_RADCORE_REF
#define RADCORE_REF_ONLY_TODO_DECLARED
template <class T>
class ref {
public:
    ref() : m_p(0) {}
    ref(T* p) : m_p(p) {
        if (m_p) {
            m_p->AddRef();
        }
    }
    ref(const ref& r) : m_p(r.m_p) {
        if (m_p) {
            m_p->AddRef();
        }
    }
    ~ref() {
        if (m_p) {
            T* p = m_p;
            m_p = 0;
            p->Release();
        }
    }
    // Returns T* (out-of-line instantiations 0x8000947C / 0x80009568 in CUserController).
    T* operator=(T* p) {
        if (m_p != p) {
            T* old = m_p;
            m_p = p;
            if (m_p) {
                m_p->AddRef();
            }
            if (old) {
                old->Release();
            }
        }
        return m_p;
    }
    ref& operator=(const ref& r) {
        if (r.m_p != m_p) {
            if (m_p) {
                m_p->Release();
            }
            m_p = r.m_p;
            if (m_p) {
                m_p->AddRef();
            }
        }
        return *this;
    }
    // The local costs the caller a stack slot, which most call sites need (e.g.
    // RemoteCommandTarget 0x801D55D8, radControllerGcn, radSoundFade).
    T** operator&() {
        T** pp = &m_p;
        return pp;
    }
    // operator& without that slot: the radTypeInfo* constructors (radObjectListCreate(&member))
    // need exactly this. The real source construct is unknown.
    T** Address() { return &m_p; }
    operator T*() const { return m_p; }
    T* operator->() const { return m_p; }
    // Same as operator->, but the inlined local costs the caller a stack slot; the original
    // frames need exactly one such slot per call site written with Get() here. The real source
    // construct is unknown.
    T* Get() const {
        T* p = m_p;
        return p;
    }

    T* m_p; // 0x0
};
#endif

#endif
