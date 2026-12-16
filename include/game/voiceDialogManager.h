#ifndef GAME_VOICEDIALOGMANAGER_H
#define GAME_VOICEDIALOGMANAGER_H

// The voiceDialogManager TU: .text 0x80070364-0x80071214, .data 0x8020F420-0x8020F5E8,
// .sbss lbl_802A9070 (voiceDialogManager::s_instance).
// Owns the voice dialogs of the drivers, passengers and pedestrians (up to 40), loads their
// .dlg files and feeds their lines to the DialogQueue.

#include "game/DialogQueue.h" // DialogQueue, DialogLookUp, GlobalSound

#include "radcore/radfile.h" // IRadFile, IRadFileCompletionCallback

#include "game/IVoiceDialog.h"

class IVoiceDialogManager : public IRefCount {
public:
    virtual void GetDriverDialog(const char* name, IVoiceDialog** out, DialogCallback* callback) = 0;     // 0x10
    virtual void GetPassengerDialog(const char* name, IVoiceDialog** out, DialogCallback* callback) = 0;  // 0x14
    virtual void GetPedestrianDialog(const char* name, IVoiceDialog** out, DialogCallback* callback) = 0; // 0x18
    virtual void PauseDialog() = 0;                                  // 0x1C
    virtual void ResumeDialog() = 0;                                 // 0x20
    virtual void StopDialog(IVoiceDialog* owner, int id) = 0;        // 0x24
    virtual void SetVolume(unsigned int volume) = 0;                 // 0x28
    virtual void ClearDialog() = 0;                                  // 0x2C
    virtual void PlayLine(int type, const char* name, int id, unsigned int index) = 0;                // 0x30
    virtual void SetLineVolume(int type, const char* name, int id, unsigned int index, unsigned int volume) = 0; // 0x34
};

// Size 0xCC.
class voiceDialogManager : public IVoiceDialogManager,
                           public IRadFileCompletionCallback,
                           public GlobalSoundCallback {
public:
    voiceDialogManager(radMemoryAllocator allocator);
    virtual ~voiceDialogManager();
    virtual void AddRef();
    virtual void Release();
    virtual void StopDialog(IVoiceDialog* owner, int id);
    virtual void ClearDialog();
    virtual void GetDriverDialog(const char* name, IVoiceDialog** out, DialogCallback* callback);
    virtual void GetPassengerDialog(const char* name, IVoiceDialog** out, DialogCallback* callback);
    virtual void GetPedestrianDialog(const char* name, IVoiceDialog** out, DialogCallback* callback);
    virtual void fn_slot0();                               // GlobalSoundCallback
    virtual void OnFileOperationsComplete(void* userData); // IRadFileCompletionCallback
    virtual void PlayLine(int type, const char* name, int id, unsigned int index);
    virtual void ResumeDialog();
    virtual void SetVolume(unsigned int volume);
    virtual void PauseDialog();
    virtual void SetLineVolume(int type, const char* name, int id, unsigned int index, unsigned int volume);

    unsigned int NextSerial();
    void GetDialog(const char* name, IVoiceDialog** out, DialogCallback* callback, int type);
    IVoiceDialog* Find(const char* name, int type);
    void ReleaseDialog(void** buffer, IRefCount** a, IRefCount** b, IRefCount** c, IVoiceDialog** slot);
    void LoadDialogFile(int* state, unsigned int* size, IRadFile** file, void* userData, int type,
                        const char* name);
    void LoadLibrary();
    void OnFileStep(int* state, unsigned int* size, IRadFile** file, void* userData, void** buffer, bool* loaded,
                    DialogLookUp** lookUp, int type, DialogQueue** queue, IRefCount* owner);
    bool QueueLine(IVoiceDialog* owner, int id, bool loaded, DialogLookUp* lookUp, DialogQueue* queue,
                   unsigned int unk, unsigned int serial);
    static voiceDialogManager* GetInstance(radMemoryAllocator allocator);

    radMemoryAllocator m_allocator;      // 0x0C
    IVoiceDialog* m_dialogs[40];         // 0x10
    DialogQueue* m_queue;                // 0xB0
    bool m_globalSoundReady;             // 0xB4
    IRadCementLibrary* m_library;        // 0xB8
    GlobalSound* m_globalSound;          // 0xBC
    unsigned int m_refCount;             // 0xC0
    unsigned int m_serial;               // 0xC4
    bool m_useLibrary;                   // 0xC8

    static voiceDialogManager* s_instance;
};

#endif
