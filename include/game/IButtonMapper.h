#ifndef GAME_IBUTTONMAPPER_H
#define GAME_IBUTTONMAPPER_H

class CMappable;

// Interface translating physical button ids into logical ones.
// vtable (6 pure slots, see lbl_8020344C).
class IButtonMapper {
public:
    virtual int fn_80006FFC(int unk) = 0;
    virtual int SetTarget(CMappable* target) = 0;
    virtual int AddMapping(int from, int to) = 0;
    virtual int fn_800070AC(int to) = 0;
    virtual int fn_80007058(int from) = 0;
    virtual int Reset() = 0;
};

#endif
