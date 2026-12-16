#ifndef GAME_GCNMANAGER_H
#define GAME_GCNMANAGER_H

#include "game/Task.h"
#include "game/CMemoryCard.h"

#include "sdk/os.h" // OSStopwatch

// The GameCube platform task: disc-drive error handling (DVDGetDriveStatus polling plus a
// radcore drive error handler), the reset button (OSResetSystem) and waiting for a controller.
// While the disc or a controller is missing it draws a full-screen message with
// fn_800C78CC (the error-screen TU that follows this one). The global instance is lbl_8027ACC0
// (PedestrianManager TU). vtable __vt__10GCNManager 0x80217EB8. size 0x68
class GCNManager : public Task, public IRadDriveErrorCallback {
public:
    GCNManager();
    void fn_800C6ECC();
    void InstallResetCallback(); // fn_800C6F04
    virtual ~GCNManager();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    void OpenDrive(); // fn_800C7070
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    void HandleDiscError();            // fn_800C70EC
    void PauseGame(bool resetting);    // fn_800C726C
    void ResumeGame();                 // fn_800C730C
    void UpdateDiscStatus();           // fn_800C7370
    bool IsResetPressed();             // fn_800C73EC
    void CheckReset();                 // fn_800C742C
    virtual bool OnDriveError(int error, const char* driveName, const char* fileName, void* userData);
    void InitStopwatch();              // fn_800C7558
    void Sleep(int ms);                // fn_800C7584
    void WaitForController();          // fn_800C766C
    void Update();                     // fn_800C77BC
    bool fn_800C7874();
    void fn_800C787C();

    // 0x0 Task vptr, 0x4 IRadDriveErrorCallback vptr
    OSStopwatch m_stopwatch;   // 0x8
    bool m_driveOpen;          // 0x40
    bool m_discError;          // 0x41
    bool m_resetPressed;       // 0x42
    IRadDrive* m_drive;        // 0x44
    unsigned char m_unk48[0x18]; // 0x48
    int m_discStatus;          // 0x60 DVD drive status while in error (-1, 4, 5, 6, 11), else 0
    bool m_unk64;              // 0x64
    bool m_unk65;              // 0x65
};

#endif
