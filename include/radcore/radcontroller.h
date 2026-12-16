#ifndef RADCORE_RADCONTROLLER_H
#define RADCORE_RADCONTROLLER_H

// radcore controller interfaces (radcontroller.hpp): the controller system, its controllers, and their
// input / output points.

#include "radcore/radobject.hpp" // radMemoryAllocator, IRefCount

class IRadControllerInputPoint;
class IRadControllerOutputPoint;

// Weak (not ref-counted) callback for input point value changes; RegisterControllerInputPointCallback
// stores it in a radWeakCallbackWrapper together with the user data.
class IRadControllerInputPointCallback {
public:
    virtual void OnControllerInputPointChange(void* userData, float value) = 0; // 0x8
};

class IRadControllerInputPoint : public IRefCount {
public:
    virtual const char* GetName() = 0;                                                   // 0x10
    virtual const char* GetType() = 0;                                                   // 0x14
    virtual void SetTolerance(float tolerance) = 0;                                      // 0x18
    virtual float GetTolerance() = 0;                                                    // 0x1C
    virtual void RegisterControllerInputPointCallback(IRadControllerInputPointCallback* callback,
                                                      void* userData) = 0;               // 0x20
    virtual void UnRegisterControllerInputPointCallback(
        IRadControllerInputPointCallback* callback) = 0;                                 // 0x24
    virtual float GetCurrentValue(unsigned int* time) = 0;                               // 0x28
    virtual void SetRange(float min, float max) = 0;                                     // 0x2C
    virtual void GetRange(float* min, float* max) = 0;                                   // 0x30
};

class IRadControllerOutputPoint : public IRefCount {
public:
    virtual const char* GetName() = 0;  // 0x10
    virtual const char* GetType() = 0;  // 0x14
    virtual float GetGain() = 0;        // 0x18
    virtual void SetGain(float gain) = 0; // 0x1C
};

class IRadController : public IRefCount {
public:
    virtual bool IsConnected() = 0;                                                       // 0x10
    virtual const char* GetType() = 0;                                                    // 0x14
    virtual const char* GetClassification() = 0;                                         // 0x18
    virtual unsigned int GetNumberOfInputPointsOfType(const char* type) = 0;              // 0x1C
    virtual unsigned int GetNumberOfOutputPointsOfType(const char* type) = 0;             // 0x20
    virtual IRadControllerInputPoint* GetInputPointByTypeAndIndex(const char* type,
                                                                  unsigned int index) = 0; // 0x24
    virtual IRadControllerOutputPoint* GetOutputPointByTypeAndIndex(const char* type,
                                                                    unsigned int index) = 0; // 0x28
    virtual IRadControllerInputPoint* GetInputPointByName(const char* name) = 0;          // 0x2C
    virtual IRadControllerOutputPoint* GetOutputPointByName(const char* name) = 0;        // 0x30
    virtual const char* GetLocation() = 0;                                                // 0x34
    virtual unsigned int GetNumberOfInputPoints() = 0;                                    // 0x38
    virtual IRadControllerInputPoint* GetInputPointByIndex(unsigned int index) = 0;       // 0x3C
    virtual unsigned int GetNumberOfOutputPoints() = 0;                                   // 0x40
    virtual IRadControllerOutputPoint* GetOutputPointByIndex(unsigned int index) = 0;     // 0x44
};

// Weak (not ref-counted) callback; RegisterConnectionChangeCallback stores it in a
// radWeakInterfaceWrapper.
class IRadControllerConnectionChangeCallback {
public:
    virtual void OnControllerConnectionStatusChange(IRadController* controller) = 0; // 0x8
};

class IRadControllerSystem : public IRefCount {
public:
    virtual unsigned int GetNumberOfControllers() = 0;                                   // 0x10
    virtual IRadController* GetControllerAtIndex(unsigned int index) = 0;                // 0x14
    virtual IRadController* GetControllerByLocation(const char* location) = 0;           // 0x18
    virtual void SetBufferTime(unsigned int bufferTime) = 0;                             // 0x1C
    virtual void SetVirtualTime(unsigned int realTime, unsigned int virtualTime) = 0;    // 0x20
    virtual void ProcessBufferedInput(unsigned int virtualTime) = 0;                     // 0x24
    virtual void SetPollRate(unsigned int pollRate) = 0;                                 // 0x28
    virtual void RegisterConnectionChangeCallback(
        IRadControllerConnectionChangeCallback* callback) = 0;                           // 0x2C
    virtual void UnRegisterConnectionChangeCallback(
        IRadControllerConnectionChangeCallback* callback) = 0;                           // 0x30
};

void radControllerSystemInitialize(IRadControllerConnectionChangeCallback* callback,
                                   radMemoryAllocator allocator); // 0x801D5AEC
void radControllerSystemTerminate();                              // 0x801D689C
IRadControllerSystem* radControllerSystemGet();                   // 0x801D68CC
void radControllerSystemService();                                // 0x801D68D4

#endif
