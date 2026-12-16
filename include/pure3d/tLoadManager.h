#ifndef PURE3D_TLOADMANAGER_H
#define PURE3D_TLOADMANAGER_H

// pure3d load manager: tFileHandler, tP3DFileHandler, tLoadManager (+ LoadTask, AsyncDone),
// tBufferStore and tTask. TU .text 0x80151BF0-0x80153368 (provisional units
// pure3d/tP3DFileHandler.cpp, pure3d/tLoadManager_LoadTask.cpp, game/unk_80153294.cpp and
// game/CallbackAdapter.cpp), .data 0x8024F428-0x8024F660, .sdata 0x802A5A28-0x802A5AB8,
// .bss 0x8029B888 (the CallbackAdapter pool). The same TU also holds the out-of-line
// tSimpleChunkHandler members (see pure3d/tChunkHandler.h).
//   tP3DFileHandler  vtable 0x8024F5EC, size >= 0x20
//   tLoadManager     vtable 0x8024F520, size 0x20
//   tLoadManager::LoadTask vtable 0x8024F5CC, size 0x468
//   tTask            vtable 0x8024F5DC (pure Run), size 0xC
//   tBufferStore     vtable 0x8024F56C, size 0xC
#include "pure3d/tRefCounted.h"
#include "pure3d/tFile.h"
#include "pure3d/tChunkHandler.h"
#include "pure3d/tEntityStore.h"

#include "pure3d/tFileHandler.h"

class tP3DFileHandler : public tFileHandler {
public:
    tP3DFileHandler(int maxHandlers);
    virtual ~tP3DFileHandler();
    virtual bool CheckExtension(const char* filename);
    virtual int Load(tFile* file, tEntityStore* store);

    tChunkHandler* AddHandler(tChunkHandler* handler);
    tChunkHandler* GetHandler(unsigned int chunkID);
    void RemoveAllHandlers();

    int m_maxHandlers;           // 0x8
    int m_numHandlers;           // 0xC
    tChunkHandler** m_handlers;  // 0x10
    int m_numExtensions;         // 0x14
    char m_extensions[1][8];     // 0x18
};

// The thread object tPlatform::StartThread runs (pure3d/tPlatform.h calls it tThread).
class tTask : public tRefCounted {
public:
    tTask() { m_running = false; }
    virtual ~tTask() {}
    virtual void Run() = 0; // 0xC

    bool m_running; // 0x8
#ifdef PORT
    // 0x9-0xC is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail9[3];
#endif
};

// Something the load manager locks while the loader thread runs (slots unknown).
class tLoadLock {
public:
    virtual void vf08(int unk);   // 0x8
    virtual void vf0C(bool lock); // 0xC
    virtual void vf10(bool lock); // 0x10
};

class tBufferStore;

class tLoadManager : public tRefCounted {
public:
    class AsyncDone {
    public:
        virtual void Done(int status, unsigned int id, void* user) = 0; // 0x8
    };

    // One queued asynchronous load. size 0x20
    struct Request {
        tFile* m_file;           // 0x0 (0x10 in LoadTask)
        AsyncDone* m_callback;   // 0x4
        void* m_user;            // 0x8
        unsigned int m_id;       // 0xC
        unsigned long long m_section; // 0x10 inventory section UID
        int m_unk18;             // 0x18
        int m_pad1C;
    };

    // One finished asynchronous load waiting for its callback. size 0x10
    struct Done {
        int m_status;          // 0x0 (0x424 in LoadTask)
        AsyncDone* m_callback; // 0x4
        void* m_user;          // 0x8
        unsigned int m_id;     // 0xC
    };

    class LoadTask : public tTask {
    public:
        LoadTask(tLoadManager* manager);
        virtual ~LoadTask();
        virtual void Run();

        bool IsIdle() { return m_head == m_tail; }
        void WaitIdle();

        int m_unkC;              // 0xC
        Request m_queue[32];     // 0x10
        int m_head;              // 0x410
        int m_tail;              // 0x414
        tLoadManager* m_manager; // 0x418
        tBufferStore* m_store;   // 0x41C
        int m_numDone;           // 0x420
        Done m_done[4];          // 0x424
        bool m_quit;             // 0x464
    };

    tLoadManager(int maxHandlers);
    virtual ~tLoadManager();

    void SwitchTask();
    int Load(tFile* file, tEntityStore* store);
    int LoadNow(tFile* file, tEntityStore* store);
    unsigned int AsyncLoad(tFile* file, const char* section, AsyncDone* callback, void* user,
                           int unk);
    int WaitAsync();
    bool CancelAsync(unsigned int id, bool skipCurrent);
    void ProcessAsyncCallbacks();
    tFileHandler* AddHandler(tFileHandler* handler);
    tFileHandler* GetHandler(const char* filename);
    void RemoveAllHandlers();
    tP3DFileHandler* GetP3DHandler();

    tEntityStore* m_defaultStore; // 0x8
    int m_maxHandlers;            // 0xC
    int m_numHandlers;            // 0x10
    tFileHandler** m_handlers;    // 0x14
    tLoadLock* m_lock;            // 0x18
    LoadTask* m_task;             // 0x1C
};

#endif
