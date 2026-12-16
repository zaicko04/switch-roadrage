#ifndef GAME_CCARENGINECONTROLLER_H
#define GAME_CCARENGINECONTROLLER_H

#include "game/CMappable.h"

class UnkCarEngine;

// Maps a player's controller buttons onto a car (steering, accelerate/brake, horn, ...).
// The TU is 0x80076E80-0x8007760C (.data 0x8020FFE0-0x80210240, .sdata 0x802A2518-0x802A2570).
// vtable 0x802101E8. size 0x3C
class CCarEngineController : public CMappable {
public:
    CCarEngineController(UnkCarEngine* engine);
    virtual ~CCarEngineController();
    virtual int OnButton(int controllerId, int buttonId, float value);
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C() { return -1; }
    // TODO(header): CMappable declares fn_80006E84 without parameters, but this class's override
    // (vtable +0x20) takes the mapping-table index in r4. Declared here as a new virtual until
    // CMappable.h takes an int; this only affects this class's vtable layout.
    virtual void fn_80006E84(int mappingIndex); // selects one of the two button layouts
    virtual void fn_80006E88();
    virtual void fn_80006E8C();

    void fn_8007755C();

    UnkCarEngine* m_engine; // 0x38
};

#endif
