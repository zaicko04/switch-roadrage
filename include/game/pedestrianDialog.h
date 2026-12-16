#ifndef GAME_PEDESTRIANDIALOG_H
#define GAME_PEDESTRIANDIALOG_H

// The pedestrianDialog TU: .text 0x800744C4-0x800749F4, .data 0x8020FBF8-0x8020FDC8 (RTTI, the
// pedestrianDialog / IPedestrianDialog vtables, then the linker-zeroed duplicates of the IVoiceDialog /
// IRefCount / GlobalSoundCallback vtables). Size 0x7C (voiceDialogManager news it).

#include "game/GlobalSound.h"
#include "game/voiceDialogManager.h" // voiceDialogManager, IVoiceDialog, DialogQueue, DialogLookUp

class IPedestrianDialog : public IVoiceDialog {
public:
    virtual void vf38(float x, float y, float z) = 0; // 0x38 (DialogQueue::fn_80072E40)
    virtual void vf3C(float x, float y, float z) = 0; // 0x3C (DialogQueue::fn_80072ED8)
    virtual void vf40(float x, float y, float z) = 0; // 0x40 (DialogQueue::fn_80072F70)
    virtual void vf44(float x, float y, float z) = 0; // 0x44 (DialogQueue::fn_80073008)
};

class pedestrianDialog : public GlobalSoundCallback, public IPedestrianDialog {
public:
    pedestrianDialog(const char* name, DialogCallback* callback, IVoiceDialog** slot, radMemoryAllocator allocator);
    virtual ~pedestrianDialog();
    virtual void AddRef();
    virtual void Release();
    virtual bool vf10(int event);
    virtual void vf14(int event);
    virtual void GetCallback(DialogCallback** out);
    virtual void vf18();
    virtual const char* GetName();
    virtual int GetType();
    virtual void SetCallback(DialogCallback* callback);
    virtual void ClearCallback();
    virtual void OnFileLoaded();
    virtual void GetLookUp(DialogLookUp** out);
    virtual void vf38(float x, float y, float z);
    virtual void vf3C(float x, float y, float z);
    virtual void vf40(float x, float y, float z);
    virtual void vf44(float x, float y, float z);

    virtual void fn_slot0();

    unsigned int m_fileSize;      // 0x8
    int m_loadState;              // 0xC
    void* m_buffer;               // 0x10 (the .dlg file)
    DialogCallback* m_callback;   // 0x14
    DialogLookUp* m_lookUp;       // 0x18
    DialogQueue* m_queue;         // 0x1C
    GlobalSound* m_globalSound;   // 0x20
    IVoiceDialog** m_slot;        // 0x24 (voiceDialogManager::m_dialogs entry)
    IRadFile* m_file;             // 0x28
    int m_unk2C;                  // 0x2C
    voiceDialogManager* m_manager; // 0x30
    unsigned int m_refCount;      // 0x34
    bool m_loaded;                // 0x38
    char m_name[64];              // 0x39
};

#endif
