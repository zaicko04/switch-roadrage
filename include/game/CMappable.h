#ifndef GAME_CMAPPABLE_H
#define GAME_CMAPPABLE_H

#include "game/IButtonedObject.h"
#include "game/IControllerLoader.h"
#include "game/CMapper.h"

// TODO(header): tRefCounted, tEntity (pure3d; only what CMappable needs)
class tRefCounted {
public:
    virtual ~tRefCounted();
    int m_refCount; // 0x4
};

class tEntity : public tRefCounted {
public:
    tEntity();          // fn_80146E40
    virtual ~tEntity(); // fn_80146E88
    unsigned int m_unk8; // 0x8
    unsigned int m_unkC; // 0xC
};
// end TODO(header)

// TODO(header): CUserController (stand-in: only the vtable slot used here is real; the
// slot sits at vtable offset 0x44 in the real class)
class CUserController {
public:
    virtual void vf08();
#ifndef PORT // CodeWarrior's embedded secondary vtable groups (not in GCC's layout)
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
#endif
    virtual void vf1C();
#ifdef PORT
    virtual void port_dtor_slot_vf1C(); // GCC's second destructor slot
#endif
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual int fn_80009328(const char* name, int id, IButtonMapper* mapper);
};
// end TODO(header)

struct CMappableEntry {
    const char* name; // 0x0
    int id;           // 0x4
};

// Entity whose controller buttons can be (re)mapped. The ctor/dtor are inline; the
// virtuals are defined in the CMappable TU (0x80006E84-0x80006FA8, see
// src/game/CGameControllerWatcher_3.cpp).
// size 0x38
class CMappable : public tEntity, public IButtonedObject, public IControllerLoader {
public:
    CMappable() : m_mapping(0) {
        for (int i = 0; i < 26; i++) {
            m_buttons[i] = 0;
        }
    }
    virtual ~CMappable() {}

    virtual int OnButton(int controllerId, int buttonId, float value) = 0;
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
    virtual int fn_80006E7C() = 0;
    virtual void fn_80006E84();
    virtual void fn_80006E88();
    virtual void fn_80006E8C();

    // 0x00 tEntity, 0x10 IButtonedObject vptr, 0x14 IControllerLoader vptr
    unsigned char m_buttons[26];  // 0x18
    CMappableEntry* m_mapping;    // 0x34
};

#endif
