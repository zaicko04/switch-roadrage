#ifndef GAME_CARSOUND_H
#define GAME_CARSOUND_H

// The CarSound TU: .text 0x800786F0-0x80078EF0.
#include "game/GlobalSound.h" // IRefCount, IRadSoundHalLoadQueueCallback

#include "radcore/radfile.h" // IRadFile, IRadFileCompletionCallback

class fCarPlayer;

// Told when a CarSound has finished loading.
class CarSoundCallback {
public:
    virtual void OnCarSoundLoaded() = 0;
};

// Loads a car's "sound\soundfx\car\<name>.car" file and drives the fCarPlayer built from it.
// vtable 0x802104EC, size 0x68
class CarSound : public IRadFileCompletionCallback, public IRadSoundHalLoadQueueCallback {
public:
    CarSound(const char* name, CarSoundCallback* callback, int unk);
    virtual ~CarSound();
    virtual void AddRef();
    virtual void Release();
    virtual void OnFileOperationsComplete(void* userData);
    virtual void OnLoadQueueComplete();

    void fn_800788FC();               // fCarPlayer::Start
    void fn_8007892C();               // fCarPlayer::Stop
    void Unload();                    // 0x8007895C
    void OnFileLoaded();              // 0x800789BC
    void Relocate(void** p);          // 0x80078C00
    void fn_80078C1C();
    void fn_80078C4C();
    void fn_80078C7C();
    void fn_80078CD0(int frame);
    void fn_80078D00(int value);
    void fn_80078D30(float value);
    void fn_80078D88(float value);
    void fn_80078DB8(float x, float y, float z);
    void fn_80078DE8(int value);
    void fn_80078E18(float value);
    void fn_80078E48(float value);
    void fn_80078E78(int value);
    void fn_80078EA8(float x, float y, float z);

    // 0x0 IRadFileCompletionCallback, 0x4 IRadSoundHalLoadQueueCallback
    unsigned int m_fileSize;      // 0x8
    int m_loadState;              // 0xC
    bool m_loaded;                // 0x10
    fCarPlayer* m_player;         // 0x14
    char* m_data;                 // 0x18 the file contents while loading
    CarSoundCallback* m_callback; // 0x1C
    IRadFile* m_file;             // 0x20
    unsigned int m_refCount;      // 0x24
    char m_fileName[0x40];        // 0x28
};

#endif
