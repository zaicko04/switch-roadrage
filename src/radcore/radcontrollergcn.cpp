// UNIT-NOTE: radcore radcontrollergcn.cpp TU: .text 0x801D5AEC-0x801D7F08 (__sinit 0x801D7E74, MI thunks
// 0x801D7EE0-0x801D7F08). .data 0x802639E0-0x802640C0, .sdata 0x802A7F78-0x802A8018 (strings,
// type_info), .sbss 0x802A9A28-0x802A9A30, .bss 0x8029FF08-0x8029FF38 (PADStatus array).
// GameCube-only backend: done at the GC bar (regalloc / scheduling only).
#include "radcore/radcontrollergcn.h"
#include "sdk/vi.h"

extern "C" int strcmp(const char* a, const char* b);
extern "C" int sprintf(char* buffer, const char* format, ...);

// @data 0x8029FF08 s_padStatus
static PADStatus s_padStatus[PAD_MAX_CONTROLLERS];
// @data 0x802A9A28 s_theSystem
static radControllerSystemGcn* s_theSystem;
// @data 0x802A9A2C s_allocator
static radMemoryAllocator s_allocator;

static const char* s_typeNames[] = {"Button", "XAxis", "YAxis", "AnalogButton", "AnalogButton"};

struct radControllerInputPointDesc {
    const char* m_type;
    const char* m_name;
    unsigned int m_mask;
};

static radControllerInputPointDesc s_inputPoints[] = {
    {s_typeNames[0], "DPadLeft", 0x1},
    {s_typeNames[0], "DPadRight", 0x2},
    {s_typeNames[0], "DPadDown", 0x4},
    {s_typeNames[0], "DPadUp", 0x8},
    {s_typeNames[0], "TriggerZ", 0x10},
    {s_typeNames[0], "TriggerR", 0x20},
    {s_typeNames[0], "TriggerL", 0x40},
    {s_typeNames[0], "A", 0x100},
    {s_typeNames[0], "B", 0x200},
    {s_typeNames[0], "X", 0x400},
    {s_typeNames[0], "Y", 0x800},
    {s_typeNames[0], "Menu", 0x1000},
    {s_typeNames[1], "LeftStickX", 3},
    {s_typeNames[2], "LeftStickY", 4},
    {s_typeNames[1], "RightStickX", 5},
    {s_typeNames[2], "RightStickY", 6},
    {s_typeNames[3], "AnalogTriggerL", 7},
    {s_typeNames[3], "AnalogTriggerR", 8},
    {s_typeNames[3], "AnalogA", 9},
    {s_typeNames[3], "AnalogB", 10},
};

static inline float radFabs(float x) {
    *(unsigned int*)&x &= 0x7FFFFFFF;
    return x;
}

inline void radControllerSystemGcn::UpdateConnections() {
    unsigned int connected = 0;
    if (GetConnectedControllers(&connected) && connected != m_connected) {
        unsigned int changed = connected ^ m_connected;
        m_connected = connected;
        for (unsigned int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
            unsigned int bit = 1 << i;
            if (changed & bit) {
                ref<IRadController> xController;
                ref<IRadControllerGcn> xControllerGcn;
                char location[256];
                sprintf(location, "Channel%d", i);
                xController = GetControllerByLocation(location);
                if (xController != 0) {
                    xControllerGcn = (IRadControllerGcn*)(IRadController*)xController;
                }
                if (connected & bit) {
                    if (xControllerGcn != 0) {
                        xControllerGcn->SetChannel(i);
                    } else {
                        unsigned int time;
                        unsigned int pollRate = 10;
                        time = m_virtualTimeOffset + fn_801E389C();
                        if (m_xTimer != 0) {
                            pollRate = m_xTimer->GetTimeout();
                        }
                        xController = new (s_allocator)
                            radControllerGcn(s_allocator, i, time, m_bufferTime, pollRate);
                        m_xControllers->AddObject(xController);
                    }
                } else if (xControllerGcn != 0) {
                    xControllerGcn->SetChannel(-1);
                }
                AddRef();
                m_xCallbacks.Get()->Reset();
                IRadWeakInterfaceWrapper* wrapper;
                while ((wrapper = (IRadWeakInterfaceWrapper*)m_xCallbacks->GetNext()) != 0) {
                    ((IRadControllerConnectionChangeCallback*)wrapper->GetWeakInterface())
                        ->OnControllerConnectionStatusChange(xController);
                }
                Release();
            }
        }
    }
}

// 0x801D5AEC
void radControllerSystemInitialize(IRadControllerConnectionChangeCallback* callback,
                                   radMemoryAllocator allocator) {
    new (allocator) radControllerSystemGcn(callback, allocator);
}

// 0x801D5B3C
// NONMATCHING: GC backend, regalloc/scheduling only
radControllerSystemGcn::radControllerSystemGcn(IRadControllerConnectionChangeCallback* callback,
                                               radMemoryAllocator allocator)
    : radRefCount(1), m_buffered(false), m_virtualTimeOffset(0), m_bufferTime(0), m_connected(0),
      m_pCallback(0) {
    s_theSystem = this;
    s_allocator = allocator;
    fn_800D972C();
    fn_800DB824();
    fn_801E3854();
    fn_801E397C(&m_xTimerList, 1, s_allocator);
    m_xTimerList->CreateTimer(&m_xTimer, 10, this, 0, true, 0);
    radObjectListCreate(&m_xControllers, s_allocator);
    radObjectListCreate(&m_xCallbacks, s_allocator);
    m_pCallback = callback;
    if (callback != 0) {
        m_pCallback = callback;
        RegisterConnectionChangeCallback(callback);
    }
    if (callback == 0) {
        while (m_xControllers->GetSize() == 0) {
            UpdateConnections();
        }
    }
    SetPollRate(10);
    SetVirtualTime(0, 0);
    SetBufferTime(0);
}

// 0x801D5F8C
void radControllerSystemGcn::SetBufferTime(unsigned int bufferTime) {
    if (bufferTime == 0) {
        m_buffered = false;
        SetVirtualTime(0, 0);
        bufferTime = 8;
    } else {
        m_buffered = true;
    }
    m_bufferTime = bufferTime;
    unsigned int pollRate = 16;
    if (m_xTimer != 0) {
        pollRate = m_xTimer->GetTimeout();
    }
    if (m_xControllers != 0) {
        m_xControllers.Get()->Reset();
        IRadControllerGcn* controller;
        while ((controller = (IRadControllerGcn*)m_xControllers->GetNext()) != 0) {
            controller->SetBufferTime(bufferTime, pollRate);
        }
    }
}

// 0x801D606C
void radControllerSystemGcn::SetVirtualTime(unsigned int realTime, unsigned int virtualTime) {
    m_virtualTimeOffset = virtualTime - realTime;
    m_xControllers.Get()->Reset();
    IRadControllerGcn* controller;
    while ((controller = (IRadControllerGcn*)m_xControllers->GetNext()) != 0) {
        controller->Reset(fn_801E389C() + m_virtualTimeOffset);
    }
}

// 0x801D60F4
void radControllerSystemGcn::SetPollRate(unsigned int pollRate) {
    m_xTimer.Get()->SetTimeout(pollRate);
    SetBufferTime(m_bufferTime);
}

// 0x801D6148
void radControllerSystemGcn::Release() {
    radRefCount::Release();
}

// 0x801D61A4
void radControllerSystemGcn::AddRef() {
    radRefCount::AddRef();
}

// 0x801D61B4
radControllerGcn::radControllerGcn(radMemoryAllocator allocator, int channel, unsigned int time,
                                   unsigned int bufferTime, unsigned int pollRate)
    : radRefCount(0), m_channel(channel) {
    radControllerBufferCreate(&m_xBuffer, s_allocator);
    radObjectListCreate(&m_xInputPoints, s_allocator);
    radObjectListCreate(&m_xOutputPoints, s_allocator);
    fn_801E29A8(&m_xLocation, s_allocator);
    m_xBuffer->Initialize(1, sizeof(PADStatus));
    m_xLocation->Append("Channel");
    m_xLocation->Append((unsigned int)m_channel);
    for (unsigned int i = 0; i < sizeof(s_inputPoints) / sizeof(s_inputPoints[0]); i++) {
        m_xInputPoints->AddObject(new (s_allocator) radControllerInputPointGcn(
            s_inputPoints[i].m_type, s_inputPoints[i].m_name, s_inputPoints[i].m_mask));
    }
    if (m_xOutputPoints != 0) {
        m_xOutputPoints->AddObject(new (s_allocator) radControllerOutputPointGcn("Motor"));
    }
    SetBufferTime(bufferTime, pollRate);
    Reset(time);
}

// 0x801D63C0
void radControllerGcn::Reset(unsigned int time) {
    m_xBuffer.Get()->Flush();
    m_xInputPoints.Get()->Reset();
    IRadControllerInputPointGcn* inputPoint;
    while ((inputPoint = (IRadControllerInputPointGcn*)m_xInputPoints->GetNext()) != 0) {
        inputPoint->Reset(time);
    }
}

// 0x801D6448
void radControllerGcn::SetBufferTime(unsigned int bufferTime, unsigned int pollRate) {
    m_xBuffer->SetNumEntries(bufferTime / pollRate + 2);
}

// 0x801D6480
radControllerOutputPointGcn::radControllerOutputPointGcn(const char* name)
    : radRefCount(0), m_name(name), m_gain(0.0f) {}

// 0x801D64E4
radControllerInputPointGcn::radControllerInputPointGcn(const char* type, const char* name,
                                                       unsigned int mask)
    : radRefCount(0), m_value(0.0f), m_min(0.0f), m_max(1.0f), m_tolerance(0.0f), m_timeInState(0),
      m_stateTime(0), m_type(type), m_name(name), m_mask(mask) {
    radObjectListCreate(&m_xCallbacks, s_allocator);
}

// @rename 0x801D65B0 __as__24ref<17IRadControllerGcn>FP17IRadControllerGcn
// @rename 0x801D6624 __as__21ref<14IRadController>FP14IRadController

// 0x801D6698
IRadController* radControllerSystemGcn::GetControllerByLocation(const char* location) {
    m_xControllers.Get()->Reset();
    IRadController* controller;
    while ((controller = (IRadController*)m_xControllers->GetNext()) != 0) {
        if (strcmp(controller->GetLocation(), location) == 0) {
            return controller;
        }
    }
    return 0;
}

// 0x801D6728
bool radControllerSystemGcn::GetConnectedControllers(unsigned int* connected) {
    *connected = 0;
    unsigned int resetMask = 0;
    for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        switch (s_padStatus[i].err) {
        case PAD_ERR_NONE:
            *connected |= 1 << i;
            break;
        case PAD_ERR_NOT_READY:
        case PAD_ERR_TRANSFER:
            return false;
        case PAD_ERR_NO_CONTROLLER:
            if (i == 0) {
                resetMask |= 0x80000000;
            } else if (i == 1) {
                resetMask |= 0x40000000;
            } else if (i == 2) {
                resetMask |= 0x20000000;
            } else if (i == 3) {
                resetMask |= 0x10000000;
            }
            break;
        }
    }
    if (resetMask != 0) {
        fn_800DB720(resetMask);
    }
    return true;
}

// 0x801D6808
void radControllerSystemGcn::RegisterConnectionChangeCallback(
    IRadControllerConnectionChangeCallback* callback) {
    ref<IRadWeakInterfaceWrapper> xWrapper;
    radWeakInterfaceWrapperCreate(&xWrapper, s_allocator);
    xWrapper->SetWeakInterface(callback);
    m_xCallbacks->AddObject(xWrapper);
}

// 0x801D689C
void radControllerSystemTerminate() {
    s_theSystem->Release();
}

// 0x801D68CC
IRadControllerSystem* radControllerSystemGet() {
    return s_theSystem;
}

// 0x801D68D4
void radControllerSystemService() {
    if (s_theSystem != 0) {
        s_theSystem->m_xTimerList->Service();
    }
}

//
// radControllerInputPointGcn
//

// 0x801D6910
void radControllerInputPointGcn::AddRef() {
    radRefCount::AddRef();
}

// 0x801D6920
void radControllerInputPointGcn::Release() {
    radRefCount::Release();
}

// 0x801D697C
void radControllerInputPointGcn::Reset(unsigned int time) {
    m_timeInState = 0;
    m_stateTime = time;
}

// 0x801D698C
// NONMATCHING: GC backend, regalloc/scheduling only
void radControllerInputPointGcn::Update(unsigned int time, PADStatus* status) {
    float value = 0.0f;
    if (status != 0) {
        if (m_type == s_typeNames[0]) {
            value = (status->button & m_mask) ? 1.0f : 0.0f;
        } else if (m_type == s_typeNames[1] || m_type == s_typeNames[2]) {
            signed char raw = 0;
            switch (m_mask) {
            case 3:
                raw = status->stickX;
                break;
            case 4:
                raw = status->stickY;
                break;
            case 5:
                raw = status->substickX;
                break;
            case 6:
                raw = status->substickY;
                break;
            }
            value = ((float)raw + 74.0f) / 148.0f;
        } else if (m_type == s_typeNames[3]) {
            unsigned char raw = 0;
            if (m_mask == 7) {
                raw = status->triggerLeft;
            } else if (m_mask == 8) {
                raw = status->triggerRight;
            }
            value = raw;
            value = value / 170.0;
        } else if (m_type == s_typeNames[4]) {
            unsigned char raw = 0;
            if (m_mask == 7) {
                raw = status->analogA;
            } else if (m_mask == 8) {
                raw = status->analogB;
            }
            value = raw;
            value = value / 15.0;
        }
    }
    if (value != m_value && radFabs(value - m_value) >= m_tolerance) {
        m_value = value;
        m_stateTime = time;
        m_timeInState = 0;
        AddRef();
        m_xCallbacks.Get()->Reset();
        IRadWeakCallbackWrapper* wrapper = (IRadWeakCallbackWrapper*)m_xCallbacks->GetNext();
        if (wrapper != 0) {
            IRadControllerInputPointCallback* callback =
                (IRadControllerInputPointCallback*)wrapper->GetWeakCallback();
            callback->OnControllerInputPointChange(wrapper->GetUserData(), m_value);
        }
        Release();
    } else {
        m_timeInState = time - m_stateTime;
    }
}

// 0x801D6C44
const char* radControllerInputPointGcn::GetName() {
    return m_name;
}

// 0x801D6C4C
const char* radControllerInputPointGcn::GetType() {
    return m_type;
}

// 0x801D6C54
void radControllerInputPointGcn::SetTolerance(float tolerance) {
    if (tolerance < 0.0f) {
        tolerance = 0.0f;
    } else if (tolerance > 1.0f) {
        tolerance = 1.0f;
    }
    m_tolerance = tolerance;
}

// 0x801D6C80
float radControllerInputPointGcn::GetTolerance() {
    return m_tolerance;
}

// 0x801D6C88
void radControllerInputPointGcn::RegisterControllerInputPointCallback(
    IRadControllerInputPointCallback* callback, void* userData) {
    ref<IRadWeakCallbackWrapper> xWrapper;
    radWeakCallbackWrapperCreate(&xWrapper, s_allocator);
    if (xWrapper != 0) {
        xWrapper->SetWeakCallback(callback);
        xWrapper->SetUserData(userData);
    }
    m_xCallbacks->AddObject(xWrapper);
}

// 0x801D6D44
void radControllerInputPointGcn::UnRegisterControllerInputPointCallback(
    IRadControllerInputPointCallback* callback) {
    m_xCallbacks.Get()->Reset();
    IRadWeakCallbackWrapper* wrapper = (IRadWeakCallbackWrapper*)m_xCallbacks->GetNext();
    if (wrapper != 0 && wrapper->GetWeakCallback() == callback) {
        m_xCallbacks.Get()->RemoveObject(wrapper);
    }
}

// 0x801D6DD4
float radControllerInputPointGcn::GetCurrentValue(unsigned int* time) {
    if (time != 0) {
        *time = m_timeInState;
    }
    float offset = m_value * (m_max - m_min);
    return m_min + offset;
}

// 0x801D6E00
void radControllerInputPointGcn::SetRange(float min, float max) {
    m_min = min;
    m_max = max;
}

// 0x801D6E0C
void radControllerInputPointGcn::GetRange(float* min, float* max) {
    if (min != 0) {
        *min = m_min;
    }
    if (max != 0) {
        *max = m_max;
    }
}

// 0x801D6E30
radControllerInputPointGcn::~radControllerInputPointGcn() {}

//
// radControllerOutputPointGcn
//

// 0x801D6EE8
void radControllerOutputPointGcn::AddRef() {
    radRefCount::AddRef();
}

// 0x801D6EF8
void radControllerOutputPointGcn::Release() {
    radRefCount::Release();
}

// 0x801D6F54
const char* radControllerOutputPointGcn::GetName() {
    return m_name;
}

// 0x801D6F5C
const char* radControllerOutputPointGcn::GetType() {
    return "Analog";
}

// 0x801D6F64
float radControllerOutputPointGcn::GetGain() {
    return m_gain;
}

// 0x801D6F6C
void radControllerOutputPointGcn::SetGain(float gain) {
    if (gain < 0.0f) {
        gain = 0.0f;
    } else if (gain > 1.0f) {
        gain = 1.0f;
    }
    m_gain = gain;
}

// 0x801D6F98
radControllerOutputPointGcn::~radControllerOutputPointGcn() {}

//
// radControllerGcn
//

// 0x801D7020
void radControllerGcn::AddRef() {
    radRefCount::AddRef();
}

// 0x801D7030
void radControllerGcn::Release() {
    radRefCount::Release();
}

// 0x801D708C
// NONMATCHING: GC backend, regalloc/scheduling only
void radControllerGcn::Poll(unsigned int time) {
    if (m_refCount > 1 && m_channel != -1) {
        ControllerBufferEntry entry;
        entry.m_time = time;
        entry.m_status = s_padStatus[m_channel];
        m_xBuffer.Get()->AddEntry(&entry);
        IRadControllerOutputPoint* motor = (IRadControllerOutputPoint*)m_xOutputPoints.Get()->GetAt(0);
        float gain = motor->GetGain();
        unsigned int command;
        if (gain > 0.0f) {
            command = PAD_MOTOR_RUMBLE;
        } else if (0.0f == gain) {
            command = PAD_MOTOR_STOP;
        } else if (gain < 0.0f) {
            command = PAD_MOTOR_STOP_HARD;
        }
        fn_800DBDE0(m_channel, command);
    }
}

// 0x801D7178
// NONMATCHING: GC backend, regalloc/scheduling only
void radControllerGcn::ProcessBufferedInput(unsigned int virtualTime) {
    if (m_refCount > 1) {
        unsigned int entryTime = 0;
        while (m_xBuffer.Get()->PeekEntry(&entryTime, sizeof(entryTime))) {
            if (virtualTime - entryTime >= 0x7FFFFFFF) {
                break;
            }
            ControllerBufferEntry entry;
            bool ok = m_xBuffer.Get()->GetEntry(&entry);
            PADStatus status = entry.m_status;
            if (ok != true) {
                break;
            }
            m_xInputPoints.Get()->Reset();
            IRadControllerInputPointGcn* inputPoint;
            while ((inputPoint = (IRadControllerInputPointGcn*)m_xInputPoints->GetNext()) != 0) {
                inputPoint->Update(entryTime, &status);
            }
        }
    }
}

// 0x801D7280
void radControllerGcn::SetChannel(int channel) {
    m_channel = channel;
}

// 0x801D7288
bool radControllerGcn::IsConnected() {
    return m_channel != -1;
}

// 0x801D729C
const char* radControllerGcn::GetType() {
    return "GcnStandard";
}

// 0x801D72A8
const char* radControllerGcn::GetClassification() {
    return "Joystick";
}

// 0x801D72B4
unsigned int radControllerGcn::GetNumberOfInputPointsOfType(const char* type) {
    unsigned int count = 0;
    m_xInputPoints.Get()->Reset();
    IRadControllerInputPoint* inputPoint;
    while ((inputPoint = (IRadControllerInputPoint*)m_xInputPoints->GetNext()) != 0) {
        if (strcmp(inputPoint->GetType(), type) == 0) {
            count++;
        }
    }
    return count;
}

// 0x801D7340
unsigned int radControllerGcn::GetNumberOfOutputPointsOfType(const char* type) {
    unsigned int count = 0;
    m_xOutputPoints.Get()->Reset();
    IRadControllerOutputPoint* outputPoint;
    while ((outputPoint = (IRadControllerOutputPoint*)m_xOutputPoints->GetNext()) != 0) {
        if (strcmp(outputPoint->GetType(), type) == 0) {
            count++;
        }
    }
    return count;
}

// 0x801D73CC
IRadControllerInputPoint* radControllerGcn::GetInputPointByTypeAndIndex(const char* type,
                                                                        unsigned int index) {
    unsigned int count = 0;
    m_xInputPoints.Get()->Reset();
    IRadControllerInputPoint* inputPoint;
    while ((inputPoint = (IRadControllerInputPoint*)m_xInputPoints->GetNext()) != 0) {
        if (strcmp(inputPoint->GetType(), type) == 0) {
            if (count == index) {
                return inputPoint;
            }
            count++;
        }
    }
    return 0;
}

// 0x801D7470
IRadControllerOutputPoint* radControllerGcn::GetOutputPointByTypeAndIndex(const char* type,
                                                                          unsigned int index) {
    unsigned int count = 0;
    m_xOutputPoints.Get()->Reset();
    IRadControllerOutputPoint* outputPoint;
    while ((outputPoint = (IRadControllerOutputPoint*)m_xOutputPoints->GetNext()) != 0) {
        if (strcmp(outputPoint->GetType(), type) == 0) {
            if (count == index) {
                return outputPoint;
            }
            count++;
        }
    }
    return 0;
}

// 0x801D7514
IRadControllerInputPoint* radControllerGcn::GetInputPointByName(const char* name) {
    m_xInputPoints.Get()->Reset();
    IRadControllerInputPoint* inputPoint;
    while ((inputPoint = (IRadControllerInputPoint*)m_xInputPoints->GetNext()) != 0) {
        if (strcmp(name, inputPoint->GetName()) == 0) {
            return inputPoint;
        }
    }
    return 0;
}

// 0x801D75A8
IRadControllerOutputPoint* radControllerGcn::GetOutputPointByName(const char* name) {
    m_xOutputPoints.Get()->Reset();
    IRadControllerOutputPoint* outputPoint;
    while ((outputPoint = (IRadControllerOutputPoint*)m_xOutputPoints->GetNext()) != 0) {
        if (strcmp(name, outputPoint->GetName()) == 0) {
            return outputPoint;
        }
    }
    return 0;
}

// 0x801D763C
const char* radControllerGcn::GetLocation() {
    return m_xLocation->GetChars();
}

// 0x801D766C
unsigned int radControllerGcn::GetNumberOfInputPoints() {
    return m_xInputPoints->GetSize();
}

// 0x801D769C
IRadControllerInputPoint* radControllerGcn::GetInputPointByIndex(unsigned int index) {
    return (IRadControllerInputPoint*)m_xInputPoints->GetAt(index);
}

// 0x801D76CC
unsigned int radControllerGcn::GetNumberOfOutputPoints() {
    return m_xOutputPoints->GetSize();
}

// 0x801D76FC
IRadControllerOutputPoint* radControllerGcn::GetOutputPointByIndex(unsigned int index) {
    return (IRadControllerOutputPoint*)m_xOutputPoints->GetAt(index);
}

// 0x801D772C
radControllerGcn::~radControllerGcn() {
    if (m_channel != -1) {
        m_channel = -1;
    }
}

//
// radControllerSystemGcn
//

// 0x801D787C
unsigned int radControllerSystemGcn::GetNumberOfControllers() {
    return m_xControllers->GetSize();
}

// 0x801D78AC
IRadController* radControllerSystemGcn::GetControllerAtIndex(unsigned int index) {
    return (IRadController*)m_xControllers->GetAt(index);
}

// 0x801D78DC
void radControllerSystemGcn::ProcessBufferedInput(unsigned int virtualTime) {
    m_xControllers.Get()->Reset();
    IRadControllerGcn* controller;
    while ((controller = (IRadControllerGcn*)m_xControllers->GetNext()) != 0) {
        controller->ProcessBufferedInput(virtualTime);
    }
}

// 0x801D7950
void radControllerSystemGcn::UnRegisterConnectionChangeCallback(
    IRadControllerConnectionChangeCallback* callback) {
    m_xCallbacks.Get()->Reset();
    IRadWeakInterfaceWrapper* wrapper;
    while ((wrapper = (IRadWeakInterfaceWrapper*)m_xCallbacks->GetNext()) != 0) {
        if (wrapper->GetWeakInterface() == callback) {
            m_xCallbacks.Get()->RemoveObject(wrapper);
            return;
        }
    }
}

// 0x801D79E8
// NONMATCHING: GC backend, regalloc/scheduling only
void radControllerSystemGcn::OnTimerDone(unsigned int elapsedTime, void* userData) {
    unsigned int time = fn_801E389C();
    fn_800DBA34(s_padStatus);
    fn_800DACB8(s_padStatus);
    UpdateConnections();
    m_xControllers.Get()->Reset();
    IRadControllerGcn* controller;
    while ((controller = (IRadControllerGcn*)m_xControllers->GetNext()) != 0) {
        controller->Poll(time + m_virtualTimeOffset);
    }
    if (!m_buffered) {
        ProcessBufferedInput(time);
    }
}

// 0x801D7D00
radControllerSystemGcn::~radControllerSystemGcn() {
    if (m_pCallback != 0) {
        UnRegisterConnectionChangeCallback(m_pCallback);
        m_pCallback = 0;
    }
    s_allocator = 0;
    s_theSystem = 0;
}

// @rename 0x801D7E74 __sinit_radcontrollergcn_cpp

// @rename 0x801D7EE0 @4@OnTimerDone__22radControllerSystemGcnFUiPv
// @rename 0x801D7EE8 @8@__dt__22radControllerSystemGcnFv
// @rename 0x801D7EF0 @4@__dt__16radControllerGcnFv
// @rename 0x801D7EF8 @4@__dt__27radControllerOutputPointGcnFv
// @rename 0x801D7F00 @4@__dt__26radControllerInputPointGcnFv
