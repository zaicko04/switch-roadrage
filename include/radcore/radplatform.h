#ifndef RADCORE_RADPLATFORM_H
#define RADCORE_RADPLATFORM_H

// radcore radPlatform (GameCube): one static instance that initializes the OS / ARAM and holds
// the memory card banner information.
// TU radplatform.cpp: .text 0x801E33B0-0x801E3854, .data 0x802656B8-0x80265870,
// .bss 0x802A0118-0x802A0188 (also holds radGcnMemcardInformation).

#include "radcore/radgcnmemcard.h"

class IRadPlatform : public IRefCount {
public:
    virtual void SetMemcardInformation(IRadGcnMemcardInformation* information) = 0;  // 0x10
    virtual void GetMemcardInformation(IRadGcnMemcardInformation** information) = 0; // 0x14
};

class radPlatform : public IRadPlatform {
public:
    virtual void AddRef() { m_refCount++; }
    virtual void Release() { m_refCount--; }
    virtual void SetMemcardInformation(IRadGcnMemcardInformation* information) {
        if (m_pMemcardInformation != 0) {
            m_pMemcardInformation->Release();
        }
        m_pMemcardInformation = information;
        if (m_pMemcardInformation != 0) {
            m_pMemcardInformation->AddRef();
        }
    }
    virtual void GetMemcardInformation(IRadGcnMemcardInformation** information) {
        *information = m_pMemcardInformation;
        if (m_pMemcardInformation != 0) {
            m_pMemcardInformation->AddRef();
        }
    }

    ~radPlatform() {}

    unsigned int m_aramStack[20];                      // 0x4 (ARInit allocation stack)
    IRadGcnMemcardInformation* m_pMemcardInformation; // 0x54
    int m_refCount;                                    // 0x58
    bool m_initialized;                                // 0x5C
};

// Kept on their fn_ names: done units call them that way.
extern "C" {
void fn_801E33B0();              // radPlatformInitialize
void fn_801E3408();              // radPlatformTerminate
IRadPlatform* fn_801E3460();     // radPlatformGet
}

#endif
