#ifndef GAME_PASSENGERDIALOG_H
#define GAME_PASSENGERDIALOG_H

// The passengerDialog TU: .text 0x800739BC-0x800744C4, .data 0x8020F860-0x8020FBF8 (the
// passenger name table and its long names, RTTI, the passengerDialog / IPassengerDialog vtables,
// then the linker-zeroed duplicates of the IVoiceDialog / IRefCount / GlobalSoundCallback
// vtables). Size 0x90 (voiceDialogManager news it).

#include "game/driverDialog.h"

class IPassengerDialog : public IVoiceDialog {
public:
    virtual void vf38(int base, IDriverDialog* driver) = 0;            // 0x38
    virtual bool vf3C(IDriverDialog* driver, int event) = 0;          // 0x3C
    virtual void vf40() = 0;                                          // 0x40
    virtual void vf44() = 0;                                          // 0x44
    virtual void vf48() = 0;                                          // 0x48
    virtual void vf4C() = 0;                                          // 0x4C
    virtual bool vf50(int event) = 0;                                 // 0x50
    virtual void vf54() = 0;                                          // 0x54
    virtual void vf58(float x, float y, float z) = 0;                 // 0x58 (DialogQueue::fn_80072E40)
    virtual void vf5C(float x, float y, float z) = 0;                 // 0x5C (DialogQueue::fn_80072ED8)
    virtual void vf60(float x, float y, float z) = 0;                 // 0x60 (DialogQueue::fn_80072F70)
    virtual void vf64(float x, float y, float z) = 0;                 // 0x64 (DialogQueue::fn_80073008)
};

class passengerDialog : public GlobalSoundCallback, public IPassengerDialog {
public:
    passengerDialog(const char* name, DialogCallback* callback, IVoiceDialog** slot, radMemoryAllocator allocator);
    virtual ~passengerDialog();
    virtual void AddRef();
    virtual void Release();
    virtual bool vf10(int event);
    virtual void vf14(int event);
    virtual void vf38(int base, IDriverDialog* driver);
    virtual bool vf3C(IDriverDialog* driver, int event);
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual bool vf50(int event);
    virtual void vf54();
    virtual void GetCallback(DialogCallback** out);
    virtual void vf18();
    virtual const char* GetName();
    virtual int GetType();
    virtual void SetCallback(DialogCallback* callback);
    virtual void ClearCallback();
    virtual void OnFileLoaded();
    virtual void GetLookUp(DialogLookUp** out);
    virtual void vf58(float x, float y, float z);
    virtual void vf5C(float x, float y, float z);
    virtual void vf60(float x, float y, float z);
    virtual void vf64(float x, float y, float z);

    virtual void fn_slot0();

    bool NameEquals(const char* a, const char* b); // case-insensitive
    inline bool Play(int event, int mode, unsigned int id);
    inline int LookupFirst();
    inline int LookupSecond(int base);

    int m_event;                  // 0x8
    int m_unkC;                   // 0xC
    int m_unk10;                  // 0x10
    unsigned int m_fileSize;      // 0x14
    int m_loadState;              // 0x18
    void* m_buffer;               // 0x1C (the .dlg file)
    DialogCallback* m_callback;   // 0x20
    DialogLookUp* m_lookUp;       // 0x24
    DialogQueue* m_queue;         // 0x28
    driverDialog* m_driver;       // 0x2C
    GlobalSound* m_globalSound;   // 0x30
    bool m_unk34;                 // 0x34
    IVoiceDialog** m_slot;        // 0x38 (voiceDialogManager::m_dialogs entry)
    IRadFile* m_file;             // 0x3C
    int m_unk40;                  // 0x40
    voiceDialogManager* m_manager; // 0x44
    unsigned int m_refCount;      // 0x48
    bool m_loaded;                // 0x4C
    char m_name[64];              // 0x4D
};

#endif
