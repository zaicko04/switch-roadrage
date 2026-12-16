#ifndef GAME_DIALOGQUEUE_H
#define GAME_DIALOGQUEUE_H

// The DialogQueue TU: .text 0x80071214-0x80073470, .data 0x8020F5E8-0x8020F6C8,
// .sbss lbl_802A9078 (DialogQueue::s_instance).
// DialogLookUp wraps a loaded .dlg file (the table of dialog events of one character);
// DialogQueue schedules the dialog lines (QueueItem) of every character.

#include "game/GlobalSound.h"   // GlobalSound, GlobalSoundCallback, IRadSoundStreamPlayer
#include "game/PlayerManager.h" // PlayerManager, DuckVolumeCallback

class IVoiceDialog;
class QueueItem;

// One line of a dialog event (12 bytes).
struct DialogLine {
    unsigned int m_used;   // 0x0
    unsigned int m_file;   // 0x4 (offset into the .dlg file, relocated on load)
    unsigned int m_volume; // 0x8 (0..127)
};

// One dialog event: the lines that can be played for it (20 bytes).
struct DialogEvent {
    int m_id;               // 0x0
    DialogLine* m_lines;    // 0x4 (relocated on load)
    unsigned int m_count;   // 0x8
    unsigned int m_left;    // 0xC lines not played yet
    int m_last;             // 0x10 last line played (-1 = none)
};

// Header of a .dlg file.
struct DialogFile {
    unsigned int m_count;    // 0x0
    DialogEvent* m_events;   // 0x4 (relocated on load)
};

// Size 0x1C.
class DialogLookUp : public IRefCount {
public:
    DialogLookUp(DialogFile* file, int type);
    virtual void AddRef();
    virtual void Release();
    virtual ~DialogLookUp();

    int GetPriority(int id);
    bool PickLine(int id, unsigned int* file, unsigned int* volume, DialogLine** line);
    bool GetLine(int id, unsigned int* file, unsigned int* volume, unsigned int index, DialogLine** line);
    bool PickLinePair(int id, unsigned int* file1, unsigned int* file2, unsigned int* volume1,
                      unsigned int* volume2, DialogLine** line1, DialogLine** line2);
    void Relocate(DialogFile* file);
    bool fn_800718D0(int id, unsigned int* file, int* priority, unsigned int* volume, DialogLine** line);
    bool fn_80071944(int id, unsigned int* file, int* priority, unsigned int* volume, unsigned int index,
                     DialogLine** line);
    bool fn_800719BC(int id, unsigned int* file1, unsigned int* file2, int* priority, unsigned int* volume1,
                     unsigned int* volume2, DialogLine** line1, DialogLine** line2);
    void SetVolume(int id, unsigned int index, unsigned int volume);

    int m_type;              // 0x04
    unsigned int m_count;    // 0x08
    DialogFile* m_file;      // 0x0C
    DialogEvent* m_events;   // 0x10
    unsigned int m_base;     // 0x14
    unsigned int m_refCount; // 0x18
};

struct DuckEntry {
    DuckVolumeCallback* m_callback; // 0x0
    unsigned int m_count;           // 0x4
};

// Size 0x38.
class DialogQueue : public IRefCount, public GlobalSoundCallback {
public:
    DialogQueue(radMemoryAllocator allocator);
    virtual ~DialogQueue();
    virtual void AddRef();
    virtual void Release();
    virtual void fn_slot0(); // GlobalSoundCallback

    void Add(IVoiceDialog* owner, int id, unsigned int file, unsigned int priority, unsigned int unk,
             unsigned int volume, DialogLine* line, unsigned int serial);
    void Append(QueueItem** list, QueueItem* item);
    void Stop(IVoiceDialog* owner, int id);
    void StopAll(IVoiceDialog* owner);
    void Clear();
    void Pause();
    void Unpause();
    void Service();
    void DuckVolume();
    QueueItem* FindNext(IVoiceDialog* owner, QueueItem* after);
    QueueItem* fn_80072310(unsigned int priority, unsigned int unk);
    QueueItem* fn_8007240C(unsigned int priority, unsigned int unk);
    void Init();
    QueueItem* Find(IVoiceDialog* owner);
    QueueItem* FindIn(QueueItem* list, IVoiceDialog* owner);
    void LoadPending();
    void fn_80072784();
    void PauseActive();
    void Update();
    void AddDuckCallback(DuckVolumeCallback* callback);
    void RemovePending(QueueItem* item);
    void RemoveActive(QueueItem* item);
    void Remove(QueueItem** list, QueueItem* item);
    void UnduckVolume();
    void fn_80072E40(IVoiceDialog* owner, float x, float y, float z);
    void fn_80072ED8(IVoiceDialog* owner, float x, float y, float z);
    void fn_80072F70(IVoiceDialog* owner, float x, float y, float z);
    void fn_80073008(IVoiceDialog* owner, float x, float y, float z);
    bool MakeRoom(unsigned int priority);
    void ResumeActive();
    void RemoveDuckCallback(DuckVolumeCallback* callback);
    void OnLoaded(IVoiceDialog* owner, int id);
    bool GetStreamPlayer(IRadSoundStreamPlayer** out);
    void ReleaseStreamPlayer(IRadSoundStreamPlayer* player);
    static void GetInstance(DialogQueue** out, radMemoryAllocator allocator);

    inline bool CanPlay(QueueItem* item);
    inline bool IsPlayingPriority2();
    inline bool HasActive(IVoiceDialog* owner);
    inline bool IsLoading(IVoiceDialog* owner);
    inline void RemoveIfActive(QueueItem* item);

    radMemoryAllocator m_allocator; // 0x08
    unsigned int m_pauseCount;      // 0x0C
    unsigned int m_unk10;           // 0x10
    unsigned int m_numDuckers;      // 0x14
    bool m_globalSoundReady;        // 0x18
    DuckEntry* m_duckers;           // 0x1C
    GlobalSound* m_globalSound;     // 0x20
    QueueItem* m_pending;           // 0x24
    QueueItem* m_active;            // 0x28
    PlayerManager* m_playerManager; // 0x2C
    DialogLine* m_lastLine;         // 0x30
    unsigned int m_refCount;        // 0x34

    static DialogQueue* s_instance;
};

#endif
