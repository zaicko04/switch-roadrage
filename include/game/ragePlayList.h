#ifndef GAME_RAGEPLAYLIST_H
#define GAME_RAGEPLAYLIST_H

// The ragePlayList TU: .text 0x8006B9D8-0x8006C500 (factory and ctor sit at the end of the
// provisional unit game/PlayList.cpp), .data 0x8020E7B8-0x8020E938.

#include "game/duckInfo.h" // IRefCount, radObject, radRefCount, radMemoryAllocator

#include "radcore/ref.hpp"        // ref<T>
#include "radcore/radstring.h"     // IRadString, fn_801E29A8 (radStringCreate)
#include "radcore/radobjectlist.h" // IRadObjectList, radObjectListCreate

// TODO(header): the object the play list reports the current song's volume to (slot 0x18 takes
// a float; PlayList.cpp casts its volume object to it).
class IRagePlayListVolume : public IRefCount {
public:
    virtual void vf10() = 0;
    virtual void vf14() = 0;
    virtual void SetVolume(float volume) = 0; // 0x18
};
// end TODO(header)

class IRagePlayList : public IRefCount {
public:
    virtual void SetName(const char* name) = 0;                                      // 0x10
    virtual const char* GetName() = 0;                                               // 0x14
    virtual const char* GetCurrentName() = 0;                                        // 0x18
    virtual void AddSong(const char* file, const char* name, unsigned int volume) = 0; // 0x1C
    virtual void Shuffle() = 0;                                                      // 0x20
    virtual const char* Next() = 0;                                                  // 0x24
    virtual const char* Prev() = 0;                                                  // 0x28
    virtual const char* Select(unsigned int index) = 0;                              // 0x2C
    virtual void SetVolumeTarget(IRagePlayListVolume* target) = 0;                   // 0x30
};

class ragePlayList : public IRagePlayList, public radRefCount {
public:
    class RagePlayListNode : public IRefCount, public radRefCount {
    public:
        IMPLEMENT_REFCOUNTED(RagePlayListNode)

        RagePlayListNode(const char* file, const char* name, unsigned int volume,
                         radMemoryAllocator allocator);
        virtual ~RagePlayListNode();

        ref<IRadString> m_file; // 0x10
        ref<IRadString> m_name; // 0x14
        unsigned int m_volume;  // 0x18
        bool m_unk1C;           // 0x1C
    };

    ragePlayList(radMemoryAllocator allocator);
    virtual void AddRef();
    virtual void Release();
    virtual void SetName(const char* name);
    virtual const char* GetName();
    virtual const char* GetCurrentName();
    virtual void AddSong(const char* file, const char* name, unsigned int volume);
    virtual void Shuffle();
    virtual const char* Next();
    virtual const char* Prev();
    virtual const char* Select(unsigned int index);
    virtual void SetVolumeTarget(IRagePlayListVolume* target);
    virtual ~ragePlayList();

    RagePlayListNode* GetNode(unsigned int index) {
        return static_cast<RagePlayListNode*>(m_list->GetAt(index));
    }

    IRagePlayListVolume* m_volumeTarget; // 0x10
    radMemoryAllocator m_allocator;      // 0x14
    unsigned int m_current;              // 0x18
    ref<IRadObjectList> m_list;          // 0x1C
    ref<IRadString> m_name;              // 0x20
};

extern "C" IRefCount* fn_8006B9D8(radMemoryAllocator allocator);

#endif
