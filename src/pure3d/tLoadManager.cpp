// UNIT-NOTE: the pure3d load manager TU: .text 0x80151BF0-0x80153368, .ctors 0x801FC554,
// .data 0x8024F428-0x8024F660, .sdata 0x802A5A28-0x802A5AB8, .bss 0x8029B888, .sbss 0x802A9930.

// TODO(header): tPlatform's thread / yield members (the stand-in in pure3d/tEntityStore.h only
// has Get; pure3d/tPlatform.h cannot be included next to the new pure3d headers). Its tThread
// is tTask here.
#define PURE3D_TPLATFORM_GET_TODO
class tContext;
class tThread;
class tPlatform {
public:
    static tPlatform* Get();           // 0x801402F0
    void StartThread(tThread* thread); // 0x801402F8
    void StopThread(tThread* thread);  // 0x801403CC
    void Yield();                      // 0x80140468
    tContext* m_context;               // 0x0
};
// end TODO(header)

#include "pure3d/tLoadManager.h"
#include "pure3d/tChunkFile.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" unsigned long strlen(const char* s);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int fn_800653D8(const char* a, const char* b); // stricmp
extern "C" void fn_801DA94C();                            // services the file system while waiting

// TODO(header): pure3d tEntityTable and its two iterators, copied from the class in
// src/pure3d/tEntityTable.cpp (no header yet; the tail fields are padding here).
class tEntityTable : public tEntity {
public:
    class RawIterator {
    public:
        RawIterator(tEntityTable* table); // 0x80146FA4
        ~RawIterator();                   // 0x80146FD0
        tEntity* First(tUID uid);         // 0x80147024
        tEntity* Next();                  // 0x80147128

        tEntityTable* m_table; // 0x0
        tUID m_uid;            // 0x8
        int m_index;           // 0x10
        int m_step;            // 0x14
        int m_probes;          // 0x18
    };
    class Iterator {
    public:
        Iterator(tEntityTable* table); // 0x801471C8
        ~Iterator();                   // 0x801471E8
        tEntity* First();              // 0x8014723C
        tEntity* Next();               // 0x80147264

        tEntityTable* m_table; // 0x0
        int m_index;           // 0x4
    };

    tEntityTable(); // 0x801472E4
    virtual ~tEntityTable();
    void RemoveAll();               // 0x80147414
    void Store(tEntity* entity);    // 0x80147868
    unsigned char m_pad10[0x1C];
};
// end TODO(header)


// TODO(header): the p3d:: accessors (p3d::platform, p3d::context, p3d::inventory,
// p3d::loadManager). Each is an inline with a named local, which is what gives the callers their
// frame slots; the tPlatform-level variant (P3DContextViaPlatform) adds one more slot.
inline tPlatform* P3DPlatform() {
    tPlatform* p = tPlatform::Get();
    return p;
}
inline tContext* P3DContext() {
    tContext* c = tPlatform::Get()->m_context;
    return c;
}
inline tContext* P3DContextViaPlatform() {
    tContext* c = P3DPlatform()->m_context;
    return c;
}
inline tInventory* P3DInventory() {
    tInventory* i = P3DContext()->m_inventory;
    return i;
}
inline tInventory* P3DInventoryViaPlatform() {
    tInventory* i = P3DContextViaPlatform()->m_inventory;
    return i;
}
inline tLoadManager* P3DLoadManager() {
    tLoadManager* m = P3DContext()->m_loadManager;
    return m;
}
// end TODO(header)

// The store an asynchronous load fills before its entities move into the inventory.
class tBufferStore : public tEntityStore {
public:
    tBufferStore() {
        m_table = new tEntityTable;
        m_table->AddRef();
    }
    virtual ~tBufferStore();
    virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid);
    virtual void Store(tEntity* entity);

    tEntityTable* m_table; // 0x8
};

// Progress callback: called with 1 before and 0 after a chunk handler runs.
void (*lbl_802A9930)(int begin, unsigned int chunkID);

// 0x80151BF0
tP3DFileHandler::tP3DFileHandler(int maxHandlers) {
    m_handlers = new tChunkHandler*[maxHandlers];
    m_maxHandlers = maxHandlers;
    m_numHandlers = 0;
    for (int i = 0; i < maxHandlers; i++) {
        m_handlers[i] = 0;
    }
    m_numExtensions = 1;
    strcpy(m_extensions[0], ".p3d");
}

// 0x80151D58
tP3DFileHandler::~tP3DFileHandler() {
    RemoveAllHandlers();
    delete[] m_handlers;
}

// 0x80151DE0
bool tP3DFileHandler::CheckExtension(const char* filename) {
    for (int i = 0; i < m_numExtensions; i++) {
        int len = strlen(filename);
        int extLen = strlen(m_extensions[i]);
        if (len >= extLen && fn_800653D8(m_extensions[i], &filename[len - extLen]) == 0) {
            return true;
        }
        if (len == extLen - 1) {
            const char* name = &filename[len - extLen + 1];
            if (strcmp(m_extensions[i] + 1, name) == 0) {
                return true;
            }
            if (fn_800653D8(m_extensions[i] + 1, name) == 0) {
                return true;
            }
        }
    }
    return false;
}

// 0x80151EC4
// NONMATCHING: the target frame is 8 bytes larger and this/store/handler/status/i use other callee-saved registers.
int tP3DFileHandler::Load(tFile* file, tEntityStore* store) {
    tChunkFile chunkFile(file);
    int status = 0;
    while (chunkFile.ChunksRemaining()) {
        chunkFile.BeginChunk();
        for (int i = 0; m_handlers[i] != 0; i++) {
            tChunkHandler* handler = m_handlers[i];
            if (handler->CheckChunkID(chunkFile.GetCurrentID())) {
                if (lbl_802A9930) {
                    lbl_802A9930(1, chunkFile.GetCurrentID());
                }
                int result = handler->Load(&chunkFile, store);
                if (lbl_802A9930) {
                    lbl_802A9930(0, chunkFile.GetCurrentID());
                }
                if (status == 1) {
                    status = result;
                }
                break;
            }
        }
        chunkFile.EndChunk();
    }
    return status;
}

// 0x80151FF8
tChunkHandler* tP3DFileHandler::AddHandler(tChunkHandler* handler) {
    handler->AddRef();
    for (int i = 0; i < m_numHandlers; i++) {
        if (m_handlers[i] == 0) {
            m_handlers[i] = handler;
            return handler;
        }
    }
    m_handlers[m_numHandlers++] = handler;
    return handler;
}

// 0x80152068
tChunkHandler* tP3DFileHandler::GetHandler(unsigned int chunkID) {
    for (int i = 0; i < m_numHandlers; i++) {
        if (m_handlers[i] && m_handlers[i]->CheckChunkID(chunkID)) {
            return m_handlers[i];
        }
    }
    return 0;
}

// 0x8015210C
void tP3DFileHandler::RemoveAllHandlers() {
    for (int i = 0; i < m_numHandlers; i++) {
        tChunkHandler*& handler = m_handlers[i];
        if (handler) {
            handler->Release();
            handler = 0;
        }
    }
}

inline tLoadManager::LoadTask::LoadTask(tLoadManager* manager) {
    m_tail = 0;
    m_head = 0;
    m_manager = manager;
    m_store = new tBufferStore;
    m_store->AddRef();
    m_quit = false;
    m_numDone = 0;
}

inline void tLoadManager::LoadTask::WaitIdle() {
    while (m_head != m_tail) {
        tPlatform::Get()->Yield();
        fn_801DA94C();
    }
}

// 0x80152174
// NONMATCHING: the tBufferStore temporary sits 4 bytes lower in the target frame.
tLoadManager::tLoadManager(int maxHandlers) {
    m_handlers = new tFileHandler*[maxHandlers];
    m_maxHandlers = maxHandlers;
    m_numHandlers = 0;
    m_lock = 0;
    for (int i = 0; i < maxHandlers; i++) {
        m_handlers[i] = 0;
    }
    m_defaultStore = 0;
    m_task = new LoadTask(this);
    m_task->AddRef();
    m_task->m_running = true;
    P3DPlatform()->StartThread((tThread*)m_task);
}

// 0x80152430
tLoadManager::~tLoadManager() {
    m_task->WaitIdle();
    m_task->m_quit = true;
    P3DPlatform()->Yield();
    tPlatform::Get()->StopThread((tThread*)m_task);
    m_task->Release();
    RemoveAllHandlers();
    delete[] m_handlers;
}

// 0x801524F8
void tLoadManager::SwitchTask() {
    if (m_lock) {
        m_lock->vf0C(true);
        m_lock->vf10(false);
    }
    P3DPlatform()->Yield();
    if (m_lock) {
        m_lock->vf0C(false);
        m_lock->vf10(true);
    }
}

// 0x80152598
int tLoadManager::Load(tFile* file, tEntityStore* store) {
    if (!m_task->IsIdle()) {
        m_task->WaitIdle();
    }
    return LoadNow(file, store);
}

#ifdef PORT
// The port's prewarm (port/src/pddi/PortGX.h): what a load makes is complete once it returns.
extern "C" void PortPrewarmLoadBegin(void);
extern "C" void PortPrewarmLoadEnd(void);
struct PortPrewarmLoadScope {
    PortPrewarmLoadScope() { PortPrewarmLoadBegin(); }
    ~PortPrewarmLoadScope() { PortPrewarmLoadEnd(); }
};
#endif

// 0x80152624
int tLoadManager::LoadNow(tFile* file, tEntityStore* store) {
#ifdef PORT
    PortPrewarmLoadScope portPrewarm;
#endif
    if (!store) {
        store = m_defaultStore;
    }
    if (!file) {
        return 1;
    }
    file->AddRef();
    for (int i = 0; i < m_numHandlers; i++) {
        if (m_handlers[i] && m_handlers[i]->CheckExtension(file->m_name)) {
            int status = m_handlers[i]->Load(file, store);
            file->Release();
            return status;
        }
    }
    file->Release();
    return 0;
}

static unsigned int s_nextID = 1; // 0x802A5A28

// 0x80152708
// NONMATCHING: register allocation (section/callback and task/next swapped).
unsigned int tLoadManager::AsyncLoad(tFile* file, const char* section, AsyncDone* callback,
                                     void* user, int unk) {
    LoadTask* task = m_task;
    int head = task->m_head;
    unsigned int next = (head + 1) % 32;
    while (next == task->m_tail) {
        tPlatform::Get()->Yield();
    }
    file->AddRef();
    task->m_queue[task->m_head].m_file = file;
    task->m_queue[task->m_head].m_callback = callback;
    task->m_queue[task->m_head].m_user = user;
    task->m_queue[task->m_head].m_id = s_nextID++;
    unsigned long long uid;
    if (section) {
        uid = tName::MakeUID(section);
    } else {
        uid = tName::MakeUID("default");
    }
    task->m_queue[task->m_head].m_section = uid;
    task->m_queue[task->m_head].m_unk18 = unk;
    task->m_running = false;
    task->m_head = next;
    return task->m_queue[head].m_id;
}

// 0x80152824
int tLoadManager::WaitAsync() {
    m_task->WaitIdle();
    return 0;
}

// 0x80152870
// NONMATCHING: register allocation (i in r3, task in r5 in the original) and the target keeps two
// dead branches (b end; b loop-test) after its final return false (93%).
bool tLoadManager::CancelAsync(unsigned int id, bool skipCurrent) {
    LoadTask* task = m_task;
    int i;
    if (skipCurrent) {
        i = (task->m_tail + 1) % 32;
    } else {
        i = task->m_tail;
    }
    if (i == task->m_head) {
        return false;
    }
    while (i != task->m_head) {
        if (task->m_queue[i].m_id == id) {
            if (task->m_queue[i].m_file) {
                task->m_queue[i].m_file->Release();
                task->m_queue[i].m_file = 0;
            }
            return true;
        }
        i = (i + 1) % 32;
    }
    return false;
}

// 0x80152938
// NONMATCHING: register allocation (index / task / cursor in other registers).
void tLoadManager::ProcessAsyncCallbacks() {
    int i = 0;
    LoadTask* task = m_task;
    for (; i < task->m_numDone; i++) {
        task->m_done[i].m_callback->Done(task->m_done[i].m_status, task->m_done[i].m_id,
                                         task->m_done[i].m_user);
    }
    task->m_numDone = 0;
}

// 0x801529BC
tFileHandler* tLoadManager::AddHandler(tFileHandler* handler) {
    for (int i = 0; i < m_numHandlers; i++) {
        if (m_handlers[i] == 0) {
            m_handlers[i] = handler;
            return handler;
        }
    }
    m_handlers[m_numHandlers++] = handler;
    return handler;
}

// 0x80152A20
tFileHandler* tLoadManager::GetHandler(const char* filename) {
    for (int i = 0; i < m_numHandlers; i++) {
        if (m_handlers[i] && m_handlers[i]->CheckExtension(filename)) {
            return m_handlers[i];
        }
    }
    return 0;
}

// 0x80152AC4
void tLoadManager::RemoveAllHandlers() {
    for (int i = 0; i < m_numHandlers; i++) {
        if (m_handlers[i]) {
            m_handlers[i]->Release();
            m_handlers[i] = 0;
        }
    }
}

// 0x80152B44
tP3DFileHandler* tLoadManager::GetP3DHandler() {
    return dynamic_cast<tP3DFileHandler*>(GetHandler(".p3d"));
}

// 0x80152BF0
int tSimpleChunkHandler::Load(tChunkFile* file, tEntityStore* store) {
    m_status = 0;
    if (m_chunkID != file->GetCurrentID()) {
        return 1;
    }
    tEntity* object = LoadObject(file, store);
    if (object == 0) {
        if (m_status == 0) {
            return 1;
        }
    } else {
        store->Store(object);
        return 0;
    }
    return m_status;
}

// 0x80152CA4
void tSimpleChunkHandler::ReleaseObject(tEntity* object) {
    object->Release();
}

// 0x80152CC8
bool tSimpleChunkHandler::CheckChunkID(unsigned int id) {
    return id == m_chunkID;
}

// 0x80152CDC
tBufferStore::~tBufferStore() {
    m_table->Release();
}

// 0x80152D5C
// NONMATCHING: stack layout only (frame 0x68 vs 0x60; the 8-aligned iterator sits at 0x38 vs 0x30).
void* tBufferStore::Find(tSafeEntityCasterBase* caster, unsigned long long uid) {
    tEntityTable::RawIterator it(m_table);
    tEntity* entity = it.First(uid);
    while (entity) {
        if (caster->Cast(entity)) {
            return entity;
        }
        entity = it.Next();
    }
    return P3DInventoryViaPlatform()->Find(caster, uid);
}

// 0x80152E4C
void tBufferStore::Store(tEntity* entity) {
    m_table->Store(entity);
}

// 0x80152E70
tLoadManager::LoadTask::~LoadTask() {
    m_store->Release();
}

// 0x80152EF0
// NONMATCHING: frame 0x10 smaller than the target and register allocation (uid/store/entity/status).
void tLoadManager::LoadTask::Run() {
    while (!m_quit) {
        while (m_head == m_tail) {
            m_running = true;
            P3DLoadManager()->SwitchTask();
            if (m_quit) {
                return;
            }
        }
        Request& request = m_queue[m_tail];
        if (m_queue[m_tail].m_file) {
            if (P3DLoadManager()->m_lock) {
                P3DLoadManager()->m_lock->vf08(m_queue[m_tail].m_unk18);
            }
            int status = m_manager->LoadNow(m_queue[m_tail].m_file, m_store);
            if (!m_queue[m_tail].m_file) {
                m_store->m_table->RemoveAll();
            } else {
                unsigned long long section = P3DInventory()->GetCurrentSectionUID();
                P3DInventory()->SelectSection(m_queue[m_tail].m_section);
                tBufferStore* store = m_store;
                {
                    tEntityTable::Iterator it(store->m_table);
                    tEntity* entity = it.First();
                    while (entity) {
                        P3DInventory()->Store(entity);
                        entity = it.Next();
                    }
                    store->m_table->RemoveAll();
                }
                P3DInventory()->SelectSection(section);
                if (m_queue[m_tail].m_callback) {
                    m_done[m_numDone].m_status = status;
                    m_done[m_numDone].m_id = m_queue[m_tail].m_id;
                    m_done[m_numDone].m_user = m_queue[m_tail].m_user;
                    m_done[m_numDone].m_callback = m_queue[m_tail].m_callback;
                    m_numDone++;
                }
                m_queue[m_tail].m_file->Release();
                m_queue[m_tail].m_file = 0;
            }
        }
        m_tail = (m_tail + 1) % 32;
        P3DLoadManager()->SwitchTask();
    }
}

// Forwards an async load completion to a listener object.
class CallbackAdapter : public tLoadManager::AsyncDone {
public:
    CallbackAdapter() {
        m_listener = 0;
        m_busy = false;
    }
    virtual void Done(int status, unsigned int id, void* user) {
        if (m_listener) {
            m_listener->vf10(user);
        }
        m_busy = false;
        m_listener->vf0C();
        m_listener = 0;
    }

    // TODO(header): the listener's class (slots 0xC / 0x10)
    class Listener {
    public:
        virtual void vf08();
        virtual void vf0C();
        virtual void vf10(void* user);
    };

    bool m_busy;           // 0x4
    Listener* m_listener;  // 0x8
};

CallbackAdapter s_callbackAdapters[16]; // 0x8029B888

// @rename 0x801523CC __dt__5tTaskFv
// @rename 0x80153294 __sinit_tLoadManager_cpp
// @rename 0x801532D0 __ct__15CallbackAdapterFv
// @rename 0x801532F8 Done__15CallbackAdapterFiUiPv
// @data 0x8029B888 s_callbackAdapters
// @data 0x802A5A28 s_nextID
// @rename 0x80152E70 __dt__Q212tLoadManager8LoadTaskFv
// @rename 0x80152EF0 Run__Q212tLoadManager8LoadTaskFv
// @data 0x80204AD0 __vt__Q212tLoadManager9AsyncDone
