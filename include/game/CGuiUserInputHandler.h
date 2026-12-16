#ifndef GAME_CGUIUSERINPUTHANDLER_H
#define GAME_CGUIUSERINPUTHANDLER_H

#include "game/CMappable.h"

// Turns controller input into GUI messages for the global CGuiSystem (lbl_8026A1E4).
// Implemented in two TUs: OnButton / LoadMappings in src/game/CGuiUserInputHandler.cpp
// (0x8001BB08), everything else in src/game/CMappable_2.cpp (0x8004B7F8-0x8004BFA8).
// vtable 0x8020B2F0. size 0x38
class CGuiUserInputHandler : public CMappable {
public:
    CGuiUserInputHandler();
    virtual ~CGuiUserInputHandler();
    virtual int OnButton(int controllerId, int buttonId, float value);
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C() { return 0x104C; }
    // TODO(header): CMappable declares fn_80006E88/fn_80006E8C without parameters, but this
    // class's overrides (the slots at vtable +0x24/+0x28) use the controller id in r4. Until
    // CMappable.h (and its definitions in the CGameControllerWatcher TU) take an int, these are
    // declared here as new virtuals, which only affects this class's vtable layout.
    virtual void fn_80006E88(int controllerId); // sends GUI message 0xF
    virtual void fn_80006E8C(int controllerId); // sends GUI message 0xE

    void OnLeft(int controllerId);     // 0x8004B9B4, message 5
    void OnRight(int controllerId);    // 0x8004B9F8, message 3
    void OnUp(int controllerId);       // 0x8004BA3C, message 2
    void OnDown(int controllerId);     // 0x8004BA80, message 4
    void OnMenu(int controllerId);     // 0x8004BAC4, message 6
    void OnTriggerZ(int controllerId); // 0x8004BB08, message 7
    void OnB(int controllerId);        // 0x8004BB4C, message 8
    void OnX(int controllerId);        // 0x8004BB90, message 9
    void OnY(int controllerId);        // 0x8004BBD4, message 10
    void OnA(int controllerId);        // 0x8004BC18, message 11
    void OnTriggerL(int controllerId); // 0x8004BC5C, message 12
    void OnTriggerR(int controllerId); // 0x8004BCA0, message 13
    bool AreTriggersHeld(int controllerId); // 0x8004BCE4: both L and R held

    static void ResetControllerState(); // 0x8004BD20, also called by CGameControllerSystem

    // Per-controller input state (bss 0x8027B770..0x8027B818)
    static bool s_triggerLHeld[12]; // 0x8027B770
    static bool s_triggerRHeld[12]; // 0x8027B77C
    static bool s_aHeld[12];        // 0x8027B788
    static bool s_bHeld[12];        // 0x8027B794
    static bool s_yHeld[12];        // 0x8027B7A0
    static bool s_xHeld[12];        // 0x8027B7AC
    static float s_stickX[12];      // 0x8027B7B8
    static float s_stickY[12];      // 0x8027B7E8
};

#endif
