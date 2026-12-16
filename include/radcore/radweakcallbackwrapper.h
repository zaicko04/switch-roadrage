#ifndef RADCORE_RADWEAKCALLBACKWRAPPER_H
#define RADCORE_RADWEAKCALLBACKWRAPPER_H

// radcore radWeakCallbackWrapper: a ref-counted holder for a non-ref-counted (weak) callback
// pointer plus its user data.

#include "radcore/radobject.hpp" // radObject, radRefCount, radMemoryAllocator, IRefCount

class IRadWeakCallbackWrapper : public IRefCount {
public:
    virtual void SetWeakCallback(void* callback) = 0; // 0x10
    virtual void* GetWeakCallback() = 0;              // 0x14
    virtual void SetUserData(void* userData) = 0;     // 0x18
    virtual void* GetUserData() = 0;                  // 0x1C
};

class radWeakCallbackWrapper : public IRadWeakCallbackWrapper, public radRefCount {
public:
    radWeakCallbackWrapper();
    virtual ~radWeakCallbackWrapper();

    virtual void AddRef();
    virtual void Release();
    virtual void SetWeakCallback(void* callback);
    virtual void* GetWeakCallback();
    virtual void SetUserData(void* userData);
    virtual void* GetUserData();

    void* m_pCallback; // 0x10
    void* m_pUserData; // 0x14
};

void radWeakCallbackWrapperCreate(IRadWeakCallbackWrapper** wrapper, radMemoryAllocator allocator);

#endif
