#ifndef GAME_DRIVERDIALOG_H
#define GAME_DRIVERDIALOG_H

// The driverDialog TU: .text 0x80073470-0x800739BC, .data 0x8020F6C8-0x8020F860 (RTTI, the
// driverDialog / IDriverDialog / IVoiceDialog vtables). Size 0x7C (voiceDialogManager news it).

#include "game/GlobalSound.h"
#include "game/voiceDialogManager.h" // voiceDialogManager, IVoiceDialog, DialogQueue, DialogLookUp

class driverDialog : public GlobalSoundCallback, public IDriverDialog {
public:
    driverDialog(const char* name, DialogCallback* callback, IVoiceDialog** slot, radMemoryAllocator allocator);
    virtual ~driverDialog();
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

    virtual void fn_slot0();

    bool fn_800737D0(int event, int mode, unsigned int id);
    bool fn_80073820(int event, IVoiceDialog* first, IVoiceDialog* second, unsigned int id);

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
