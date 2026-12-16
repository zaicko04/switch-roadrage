#ifndef GAME_IVOICEDIALOG_H
#define GAME_IVOICEDIALOG_H

// The voice dialog interfaces implemented by driverDialog, passengerDialog and pedestrianDialog
// (all pure, no code of their own). The slots are named by their offset in the IVoiceDialog
// vtable where the behaviour is not evident.

#include "game/duckInfo.h" // IRefCount, radMemoryAllocator

class DialogLookUp; // game/DialogQueue.h

// TODO(header): DialogCallback (no code of its own; DriverDialogCallback and
// PassengerDialogCallback implement it). Notified when a dialog line starts / finishes.
#ifndef GAME_DIALOGCALLBACK_TODO_DECLARED
#define GAME_DIALOGCALLBACK_TODO_DECLARED
class DialogCallback {
public:
#ifdef PORT
    // Slot 0x8 is a callback, not a destructor (Player / AiPlayer / *DialogCallback vtables);
    // a destructor here takes two GCC slots and sends vf0C to the implementers' vf10.
    virtual void vf08() = 0;
#else
    virtual ~DialogCallback() {}
#endif
    virtual void vf0C(int event) = 0; // 0xC: the line started
    virtual void vf10(int event) = 0; // 0x10: the line finished
};
#endif
// end TODO(header)

class IVoiceDialog : public IRefCount {
public:
    virtual bool vf10(int event) = 0;            // 0x10: play the dialog for an event (false: nothing queued)
    virtual void vf14(int event) = 0;            // 0x14: queue the dialog for an event
    virtual void vf18() = 0;                     // 0x18
    virtual void SetCallback(DialogCallback* callback) = 0; // 0x1C
    virtual void ClearCallback() = 0;                       // 0x20
    virtual const char* GetName() = 0;           // 0x24
    virtual int GetType() = 0;                   // 0x28: 1 driver, 2 passenger, 3 pedestrian
    virtual void GetCallback(DialogCallback** out) = 0;     // 0x2C
    virtual void OnFileLoaded() = 0;             // 0x30: the next step of loading the .dlg file
    virtual void GetLookUp(DialogLookUp** out) = 0; // 0x34 (AddRefs the look-up table)
};

class IDriverDialog : public IVoiceDialog {};


#endif
