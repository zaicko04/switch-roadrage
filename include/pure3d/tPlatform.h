// pure3d/tPlatform.h: the GameCube tPlatform (TU .text 0x801400C0-0x8014057C, src/pure3d/tPlatform.cpp)
// and the Dolphin OS declarations its layout needs.
//
// Files that still carry a local tPlatform stand-in define PURE3D_TPLATFORM_A_TODO or
// PURE3D_TPLATFORM_GET_TODO before including this header; the class below is skipped then.
// GetContext() is inline: CW inlines it three levels deep; deeper callers get a weak out-of-line
// copy (0x8018CC58 in the emitter TU).
#ifndef PURE3D_TPLATFORM_H
#define PURE3D_TPLATFORM_H
#include "pure3d/tRefCounted.h"
#include "pure3d/tContext.h"

// TODO(header): Dolphin OS
#ifndef DOLPHIN_OSTHREAD_TODO
#define DOLPHIN_OSTHREAD_TODO
struct OSThread {
    unsigned long long m_data[0x62]; // 0x310 bytes (8-byte aligned: the context holds the FPRs)
};
struct OSMutex {
    unsigned int m_data[6];
};
#endif
extern "C" void OSInit();
extern "C" void fn_800D68F8();
extern "C" void fn_800DB824();
extern "C" void fn_800CFAE8(OSMutex* mutex);   // OSInitMutex
extern "C" void fn_800CFB20(OSMutex* mutex);   // OSLockMutex
extern "C" void fn_800CFBFC(OSMutex* mutex);   // OSUnlockMutex
extern "C" OSThread* fn_800D1360();            // OSGetCurrentThread
extern "C" void fn_800D18D0();                 // OSYieldThread
extern "C" int fn_800D190C(OSThread* thread, void* (*func)(void*), void* param, void* stack,
                           unsigned int stackSize, int priority, unsigned short attr); // OSCreateThread
extern "C" int fn_800D1CCC(OSThread* thread);  // OSResumeThread
// end TODO(header)

class tContext;
class tTask; // pure3d/tLoadManager.h (vtable 0x8024F5DC, pure Run at 0xC)

// size 0x18
class tContextInitData {
public:
    tContextInitData(); // 0x801400C0
    int xres;     // 0x0
    int yres;     // 0x4
    int bpp;      // 0x8
    int m_unkC;   // 0xC
    int m_unk10;  // 0x10
    bool m_unk14; // 0x14
};

// size 0x328
struct tThreadSlot {
    tTask* m_thread;          // 0x0
    OSThread m_osThread;      // 0x8
    char* m_stack;            // 0x318
    unsigned int m_stackSize; // 0x31C
    bool m_used;              // 0x320
};

#if !defined(PURE3D_TPLATFORM_A_TODO) && !defined(PURE3D_TPLATFORM_GET_TODO)
#define PURE3D_TPLATFORM_A_TODO
#define PURE3D_TPLATFORM_GET_TODO
// size 0xCC0
class tPlatform {
public:
    static tPlatform* Create();                      // 0x801400F4
    tPlatform();                                     // 0x80140144
    tContext* CreateContext(tContextInitData* init); // 0x8014020C
    static tPlatform* Get();                         // 0x801402F0
    void StartThread(tTask* thread);                 // 0x801402F8
    void StopThread(tTask* thread);                  // 0x801403CC
    void Yield();                                    // 0x80140468

    tContext* GetContext() { return m_context; }

    tContext* m_context;    // 0x0
    int m_unk4;             // 0x4
    tThreadSlot m_slots[4]; // 0x8
    OSMutex m_mutex;        // 0xCA8
};
#endif

#endif
