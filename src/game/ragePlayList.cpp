// UNIT-NOTE: real TU .text 0x8006B9D8-0x8006C500: the factory (0x8006B9D8) and ctor
// (0x8006BA1C) sit at the end of the provisional unit game/PlayList.cpp; this unit, all of
// game/ragePlayList_RagePlayListNode.cpp and the first two functions of game/soundInfo.cpp
// (0x8006C488 dtor thunk, 0x8006C490 weak ref<T> dtor) belong to it.
// .data 0x8020E7B8-0x8020E938 (class name strings, type_info base lists, vtables),
// .sdata2 0x802AA338-0x802AA348.
#include "game/ragePlayList.h"
extern "C" int strcmp(const char* a, const char* b);

extern "C" int fn_800FF94C(); // rand

// @data 0x80205F64 __vt__9IRefCount
// @data 0x8020E8F0 __vt__13IRagePlayList

// 0x8006B9D8
extern "C" IRefCount* fn_8006B9D8(radMemoryAllocator allocator) {
    return new (allocator) ragePlayList(allocator);
}

// 0x8006BA1C
ragePlayList::ragePlayList(radMemoryAllocator allocator)
    : radRefCount(0), m_volumeTarget(0), m_allocator(allocator), m_current(0) {
    radObjectListCreate(&m_list, allocator);
}

// 0x8006BABC
void ragePlayList::AddRef() {
    radRefCount::AddRef();
}

// 0x8006BACC
void ragePlayList::Release() {
    radRefCount::Release();
}

// 0x8006BB28
void ragePlayList::SetName(const char* name) {
    if (name && *name) {
        fn_801E29A8(&m_name, m_allocator);
        m_name->Copy(name);
    }
}

// 0x8006BB90
const char* ragePlayList::GetName() {
    return m_name->GetChars();
}

// 0x8006BBC0
const char* ragePlayList::GetCurrentName() {
    if (m_list->GetSize()) {
        if (m_current >= m_list->GetSize()) {
            m_current = 0;
        }
        return GetNode(m_current)->m_name.Get()->GetChars();
    }
    return 0;
}

// 0x8006BC60
void ragePlayList::AddSong(const char* file, const char* name, unsigned int volume) {
    if (volume > 127) {
        volume = 127;
    }
    unsigned int count = m_list.Get()->GetSize();
    for (unsigned int i = 0; i < count; i++) {
        RagePlayListNode* node = GetNode(i);
        if (strcmp(name, node->m_name->GetChars()) == 0) {
            node->m_volume = volume;
            if (i == m_current && m_volumeTarget) {
                m_volumeTarget->SetVolume(volume / 127.0f);
            }
            return;
        }
    }
    m_list.Get()->AddObject(new (m_allocator) RagePlayListNode(file, name, volume, m_allocator));
}

// 0x8006BDA8
ragePlayList::RagePlayListNode::RagePlayListNode(const char* file, const char* name,
                                                 unsigned int volume, radMemoryAllocator allocator)
    : radRefCount(0) {
    m_volume = volume;
    m_unk1C = false;
    fn_801E29A8(&m_file, allocator);
    m_file->Copy(file);
    fn_801E29A8(&m_name, allocator);
    m_name->Copy(name);
}

// 0x8006BE9C
void ragePlayList::Shuffle() {
    unsigned int count = m_list->GetSize();
    if (count) {
        count = fn_800FF94C() % count;
        RagePlayListNode* node;
        for (unsigned int i = 0; i < count; i++) {
            node = GetNode(0);
            node->AddRef();
            m_list.Get()->RemoveObject(node);
            m_list.Get()->AddObject(node);
            node->Release();
        }
    }
}

// 0x8006BF8C
const char* ragePlayList::Next() {
    if (m_list.Get()->GetSize()) {
        m_current++;
        if (m_current >= m_list->GetSize()) {
            m_current = 0;
        }
        return Select(m_current);
    }
    return 0;
}

// 0x8006C024
const char* ragePlayList::Prev() {
    if (m_list.Get()->GetSize()) {
        if (m_current == 0) {
            m_current = m_list->GetSize() - 1;
        } else {
            m_current = m_current - 1;
        }
        return Select(m_current);
    }
    return 0;
}

// 0x8006C0BC
const char* ragePlayList::Select(unsigned int index) {
    if (m_list.Get()->GetSize() && m_list->GetSize() > index) {
        m_current = index;
        RagePlayListNode* node = GetNode(m_current);
        if (m_volumeTarget) {
            m_volumeTarget->SetVolume(node->m_volume / 127.0f);
        }
        return node->m_file->GetChars();
    }
    return 0;
}

// 0x8006C1A8
void ragePlayList::SetVolumeTarget(IRagePlayListVolume* target) {
    if (m_volumeTarget) {
        m_volumeTarget->Release();
    }
    m_volumeTarget = target;
    if (target) {
        m_volumeTarget->AddRef();
    }
}

// 0x8006C218
ragePlayList::~ragePlayList() {
    if (m_volumeTarget) {
        m_volumeTarget->Release();
        m_volumeTarget = 0;
    }
}

// 0x8006C328
ragePlayList::RagePlayListNode::~RagePlayListNode() {}

// @rename 0x8006C414 AddRef__Q212ragePlayList16RagePlayListNodeFv
// @rename 0x8006C424 Release__Q212ragePlayList16RagePlayListNodeFv
// @rename 0x8006C480 @4@__dt__Q212ragePlayList16RagePlayListNodeFv
// @rename 0x8006C488 @4@__dt__12ragePlayListFv
// @rename 0x8006C490 __dt__21ref<14IRadObjectList>Fv

// (merged from game/ragePlayList_RagePlayListNode.cpp)
// @rename 0x8006C328 __dt__Q212ragePlayList16RagePlayListNodeFv
// @rename 0x8006C414 AddRef__Q212ragePlayList16RagePlayListNodeFv
// @rename 0x8006C424 Release__Q212ragePlayList16RagePlayListNodeFv
// @rename 0x8006C480 @4@__dt__Q212ragePlayList16RagePlayListNodeFv
