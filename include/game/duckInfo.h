#ifndef GAME_DUCKINFO_H
#define GAME_DUCKINFO_H

#include "radcore/radobject.hpp" // radMemoryAllocator, radObject, radRefCount, IRefCount

// TODO(header): IDuckInfo (only duckInfo implements it)
class IDuckInfo : public IRefCount {
public:
    virtual void fn_80063650(unsigned int value) = 0;
    virtual unsigned int fn_80063648() = 0;
};

class duckInfo : public IDuckInfo, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(duckInfo)

    duckInfo(radMemoryAllocator allocator);
    virtual ~duckInfo();
    virtual void fn_80063650(unsigned int value);
    virtual unsigned int fn_80063648();

    radMemoryAllocator m_unk10; // 0x10
    unsigned int m_unk14;       // 0x14 (0..127)
};

IDuckInfo* fn_80063664(radMemoryAllocator allocator);

#endif
