// The second CGuiUserInputHandler TU: .text 0x8004B7F8-0x8004BFA8, .data 0x8020B168-0x8020B348
// (.sdata 0x802A1608-0x802A162D: the short button names; .sdata2 0x802A9FF0; .bss
// 0x8027B770-0x8027B818). No header statics, no __sinit.
// UNIT-NOTE: the provisional units CMappable_2.cpp (this file, 0x8004B7F8, the ctor) and
// CGuiUserInputHandler_2.cpp (0x8004B920-0x8004BFA8: dtor, handlers, MI thunks and the weak
// fn_80006E7C) are this one TU; CGuiUserInputHandler_2.cpp includes this file. OnButton /
// LoadMappings live in a separate TU (src/game/CGuiUserInputHandler.cpp, 0x8001BB08).
#include "game/CGuiUserInputHandler.h"
#include "game/CGuiSystem.h"

extern "C" CGuiSystem lbl_8026A1E4;

static CMappableEntry s_guiMapping[] = {
    { "LeftStickX", 0 },
    { "LeftStickY", 1 },
    { "DPadLeft", 2 },
    { "DPadRight", 3 },
    { "DPadUp", 4 },
    { "DPadDown", 5 },
    { "Menu", 13 },
    { "TriggerZ", 12 },
    { "A", 11 },
    { "B", 8 },
    { "Y", 9 },
    { "X", 10 },
    { "TriggerL", 14 },
    { "TriggerR", 15 },
    { "Done", -1 },
};

bool CGuiUserInputHandler::s_triggerLHeld[12];
bool CGuiUserInputHandler::s_triggerRHeld[12];
bool CGuiUserInputHandler::s_aHeld[12];
bool CGuiUserInputHandler::s_bHeld[12];
bool CGuiUserInputHandler::s_yHeld[12];
bool CGuiUserInputHandler::s_xHeld[12];
float CGuiUserInputHandler::s_stickX[12];
float CGuiUserInputHandler::s_stickY[12];
#ifdef PORT
// CGuiUserInputHandler.cpp (OnButton/OnAxis) writes these through their GameCube names
// (extern "C" lbl_8027B770...lbl_8027B7E8).
PORT_ALIAS("lbl_8027B770", "_ZN20CGuiUserInputHandler14s_triggerLHeldE");
PORT_ALIAS("lbl_8027B77C", "_ZN20CGuiUserInputHandler14s_triggerRHeldE");
PORT_ALIAS("lbl_8027B788", "_ZN20CGuiUserInputHandler7s_aHeldE");
PORT_ALIAS("lbl_8027B794", "_ZN20CGuiUserInputHandler7s_bHeldE");
PORT_ALIAS("lbl_8027B7A0", "_ZN20CGuiUserInputHandler7s_yHeldE");
PORT_ALIAS("lbl_8027B7AC", "_ZN20CGuiUserInputHandler7s_xHeldE");
PORT_ALIAS("lbl_8027B7B8", "_ZN20CGuiUserInputHandler8s_stickXE");
PORT_ALIAS("lbl_8027B7E8", "_ZN20CGuiUserInputHandler8s_stickYE");
#endif

// 0x8004B7F8
CGuiUserInputHandler::CGuiUserInputHandler() {
    ResetControllerState();
    m_mapping = s_guiMapping;
}

// 0x8004B920
CGuiUserInputHandler::~CGuiUserInputHandler() {}

// 0x8004B9B4
void CGuiUserInputHandler::OnLeft(int controllerId) {
    lbl_8026A1E4.HandleMessage(5, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004B9F8
void CGuiUserInputHandler::OnRight(int controllerId) {
    lbl_8026A1E4.HandleMessage(3, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BA3C
void CGuiUserInputHandler::OnUp(int controllerId) {
    lbl_8026A1E4.HandleMessage(2, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BA80
void CGuiUserInputHandler::OnDown(int controllerId) {
    lbl_8026A1E4.HandleMessage(4, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BAC4
void CGuiUserInputHandler::OnMenu(int controllerId) {
    lbl_8026A1E4.HandleMessage(6, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BB08
void CGuiUserInputHandler::OnTriggerZ(int controllerId) {
    lbl_8026A1E4.HandleMessage(7, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BB4C
void CGuiUserInputHandler::OnB(int controllerId) {
    lbl_8026A1E4.HandleMessage(8, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BB90
void CGuiUserInputHandler::OnX(int controllerId) {
    lbl_8026A1E4.HandleMessage(9, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BBD4
void CGuiUserInputHandler::OnY(int controllerId) {
    lbl_8026A1E4.HandleMessage(10, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BC18
void CGuiUserInputHandler::OnA(int controllerId) {
    lbl_8026A1E4.HandleMessage(11, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BC5C
void CGuiUserInputHandler::OnTriggerL(int controllerId) {
    lbl_8026A1E4.HandleMessage(12, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BCA0
void CGuiUserInputHandler::OnTriggerR(int controllerId) {
    lbl_8026A1E4.HandleMessage(13, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BCE4
bool CGuiUserInputHandler::AreTriggersHeld(int controllerId) {
    return s_triggerLHeld[controllerId] && s_triggerRHeld[controllerId];
}

// 0x8004BD20
void CGuiUserInputHandler::ResetControllerState() {
    for (int i = 0; i < 12; i++) {
        s_triggerLHeld[i] = false;
        s_triggerRHeld[i] = false;
        s_aHeld[i] = false;
        s_bHeld[i] = false;
        s_yHeld[i] = false;
        s_xHeld[i] = false;
        s_stickX[i] = 0.0f;
        s_stickY[i] = 0.0f;
    }
}

// 0x8004BEB8
void CGuiUserInputHandler::fn_80006E88(int controllerId) {
    lbl_8026A1E4.HandleMessage(0xF, controllerId, AreTriggersHeld(controllerId));
}

// 0x8004BF24
void CGuiUserInputHandler::fn_80006E8C(int controllerId) {
    lbl_8026A1E4.HandleMessage(0xE, controllerId, AreTriggersHeld(controllerId));
}

// @rename 0x8004BF90 @16@OnButton__20CGuiUserInputHandlerFiif
// @rename 0x8004BF98 @20@LoadMappings__20CGuiUserInputHandlerFP15CUserControllerP13IButtonMapper
// @rename 0x8004BFA0 fn_80006E7C__20CGuiUserInputHandlerFv

// (merged from game/CGuiUserInputHandler_2.cpp)
// @rename 0x8004B920 __dt__20CGuiUserInputHandlerFv
// @rename 0x8004B9B4 OnLeft__20CGuiUserInputHandlerFi
// @rename 0x8004B9F8 OnRight__20CGuiUserInputHandlerFi
// @rename 0x8004BA3C OnUp__20CGuiUserInputHandlerFi
// @rename 0x8004BA80 OnDown__20CGuiUserInputHandlerFi
// @rename 0x8004BAC4 OnMenu__20CGuiUserInputHandlerFi
// @rename 0x8004BB08 OnTriggerZ__20CGuiUserInputHandlerFi
// @rename 0x8004BB4C OnB__20CGuiUserInputHandlerFi
// @rename 0x8004BB90 OnX__20CGuiUserInputHandlerFi
// @rename 0x8004BBD4 OnY__20CGuiUserInputHandlerFi
// @rename 0x8004BC18 OnA__20CGuiUserInputHandlerFi
// @rename 0x8004BC5C OnTriggerL__20CGuiUserInputHandlerFi
// @rename 0x8004BCA0 OnTriggerR__20CGuiUserInputHandlerFi
// @rename 0x8004BCE4 AreTriggersHeld__20CGuiUserInputHandlerFi
// @rename 0x8004BD20 ResetControllerState__20CGuiUserInputHandlerFv
// @rename 0x8004BEB8 fn_80006E88__20CGuiUserInputHandlerFi
// @rename 0x8004BF24 fn_80006E8C__20CGuiUserInputHandlerFi
// @rename 0x8004BF90 @16@OnButton__20CGuiUserInputHandlerFiif
// @rename 0x8004BF98 @20@LoadMappings__20CGuiUserInputHandlerFP15CUserControllerP13IButtonMapper
// @rename 0x8004BFA0 fn_80006E7C__20CGuiUserInputHandlerFv
