// CGuiUserInputHandler: OnButton / LoadMappings, 0x8001BB08-0x8001BF0C (.sdata2 0x802A9CA8-0x802A9CB8).
// UNIT-NOTE: this is its own small TU (no header statics, no __sinit; its .sdata2 constants are
// padded to 8 bytes before CGuiHudCtf's). The rest of the class (ctor/dtor, the per-direction
// handlers fn_8004B9B4.. and the static per-controller state arrays) is in
// CGuiUserInputHandler_2.cpp (0x8004B920-0x8004BFA8).
#include "game/CMappable.h"

// TODO(header): CGuiUserInputHandler (implemented mainly in CGuiUserInputHandler_2.cpp)
class CGuiUserInputHandler : public CMappable {
public:
    virtual ~CGuiUserInputHandler();
    virtual int OnButton(int controllerId, int buttonId, float value);
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C();
    virtual void fn_80006E88();
    virtual void fn_80006E8C();
};
// end TODO(header)

extern "C" void fn_8004B9B4(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004B9F8(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BA3C(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BA80(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BAC4(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BB08(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BB4C(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BB90(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BBD4(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BC18(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BC5C(CGuiUserInputHandler* self, int controllerId);
extern "C" void fn_8004BCA0(CGuiUserInputHandler* self, int controllerId);

extern "C" bool lbl_8027B770[];
extern "C" bool lbl_8027B77C[];
extern "C" bool lbl_8027B788[];
extern "C" bool lbl_8027B794[];
extern "C" bool lbl_8027B7A0[];
extern "C" bool lbl_8027B7AC[];
extern "C" float lbl_8027B7B8[];
extern "C" float lbl_8027B7E8[];

// 0x8001BB08
int CGuiUserInputHandler::OnButton(int controllerId, int buttonId, float value) {
    if (this == 0) {
        return 1;
    }
    switch (buttonId) {
    case 0:
        if (value >= 0.5f && !(lbl_8027B7B8[controllerId] >= 0.5f)) {
            fn_8004B9F8(this, controllerId);
        }
        if (value <= -0.5f && !(lbl_8027B7B8[controllerId] <= -0.5f)) {
            fn_8004B9B4(this, controllerId);
        }
        lbl_8027B7B8[controllerId] = value;
        break;
    case 1:
        if (value >= 0.5f && !(lbl_8027B7E8[controllerId] >= 0.5f)) {
            fn_8004BA3C(this, controllerId);
        }
        if (value <= -0.5f && !(lbl_8027B7E8[controllerId] <= -0.5f)) {
            fn_8004BA80(this, controllerId);
        }
        lbl_8027B7E8[controllerId] = value;
        break;
    case 2:
        if (value) {
            fn_8004B9B4(this, controllerId);
        }
        break;
    case 3:
        if (value) {
            fn_8004B9F8(this, controllerId);
        }
        break;
    case 5:
        if (value) {
            fn_8004BA80(this, controllerId);
        }
        break;
    case 4:
        if (value) {
            fn_8004BA3C(this, controllerId);
        }
        break;
    case 13:
        if (value) {
            fn_8004BAC4(this, controllerId);
        }
        break;
    case 12:
        if (value) {
            fn_8004BB08(this, controllerId);
        }
        break;
    case 8:
        if (value) {
            fn_8004BB4C(this, controllerId);
            lbl_8027B794[controllerId] = true;
        } else {
            lbl_8027B794[controllerId] = false;
        }
        break;
    case 10:
        if (value) {
            fn_8004BB90(this, controllerId);
            lbl_8027B7AC[controllerId] = true;
        } else {
            lbl_8027B7AC[controllerId] = false;
        }
        break;
    case 9:
        if (value) {
            fn_8004BBD4(this, controllerId);
            lbl_8027B7A0[controllerId] = true;
        } else {
            lbl_8027B7A0[controllerId] = false;
        }
        break;
    case 11:
        if (value) {
            fn_8004BC18(this, controllerId);
            lbl_8027B788[controllerId] = true;
        } else {
            lbl_8027B788[controllerId] = false;
        }
        break;
    case 14:
        if (value) {
            fn_8004BC5C(this, controllerId);
            lbl_8027B770[controllerId] = true;
        } else {
            lbl_8027B770[controllerId] = false;
        }
        break;
    case 15:
        if (value) {
            fn_8004BCA0(this, controllerId);
            lbl_8027B77C[controllerId] = true;
        } else {
            lbl_8027B77C[controllerId] = false;
        }
        break;
    }
    return 0;
}

// 0x8001BEEC
void CGuiUserInputHandler::LoadMappings(CUserController* controller, IButtonMapper* mapper) {
    CMappable::LoadMappings(controller, mapper);
}
