#ifndef GAME_CMAPPER_H
#define GAME_CMAPPER_H

#include "game/IButtonMapper.h"
#include "game/IButtonedObject.h"

class CMappable;

struct CMapperEntry {
    int from; // 0x0
    int to;   // 0x4
};

// size >= 0x1AC
class CMapper : public IButtonMapper, public IButtonedObject {
public:
    virtual int fn_80006FFC(int unk);
    virtual int SetTarget(CMappable* target);
    virtual int AddMapping(int from, int to);
    virtual int fn_800070AC(int to);
    virtual int fn_80007058(int from);
    virtual int Reset() {
        m_count = 0;
        return m_count;
    }
    virtual ~CMapper();
    virtual int OnButton(int controllerId, int buttonId, float value);

    void fn_80007194();
    void fn_800071C4();

    // 0x00 IButtonMapper vptr, 0x04 IButtonedObject vptr
    int m_unk8;               // 0x08
    CMappable* m_target;      // 0x0C
    CMapperEntry m_map[50];   // 0x10
    int m_count;              // 0x1A0
    int m_unk1A4;             // 0x1A4
    int m_unk1A8;             // 0x1A8
};

#endif
