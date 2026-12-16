// UNIT-NOTE: the cGridCell code is .text 0x8005479C-0x80054B5C (cGridCell ctor/dtor, Add,
// AddObject, AddEntry, ForEach, then the weak implicit CellObject dtor at 0x80054AF8); the
// provisional unit CellObject.cpp (0x80054870-0x80054B5C) is the same code and #includes this
// file. The first 0xA8 bytes of this provisional unit (0x800546F4 std::list<unsigned int>::clear,
// 0x8005476C the std::list<unsigned int> ctor) are the GeoSorter TU's weak list instantiations (see
// GeoSorter.cpp); they show as missing here. There is no __sinit before 0x80054B5C, and the
// vtables of CellObject / cGridCell (.data 0x8020CCCC-0x8020CD08) sit right after the
// cGridCellLoader vtable and cGridLoader's tSafeEntityCaster tables, so this code is most likely
// the head of the cGridLoader TU (game/cGridLoader.cpp, from 0x80054B5C: cGridCellLoader, ...,
// its __sinit at 0x8005788C).
#include "game/cGridCell.h"

// 0x8005479C
cGridCell::cGridCell() {
    m_objects = 0;
    m_entries = 0;
    m_unk4 = false;
    m_flags = 0;
#ifdef PORT
    m_portDirty = 1;
#endif
}

// 0x800547C0
cGridCell::~cGridCell() {
    CellObject* object = m_objects;
    while (object) {
        CellObject* cur = object;
        object = object->m_next;
        cur->m_cell = 0;
        cur->m_next = 0;
        cur->m_prev = 0;
        fn_8015A4C0(cur);
    }
    cGridCellEntry* entry = m_entries;
    while (entry) {
        cGridCellEntry* cur = entry;
        entry = entry->m_next;
        delete cur;
    }
}

// Registers `object` in the cell: as a light cGridCellEntry when its flags intersect 0x3ECAB670
// or `asEntry` is set (returns 0), otherwise as a new CellObject (returned).
// 0x80054870
CellObject* cGridCell::fn_80054870(void* object, unsigned int flags, bool asEntry) {
    m_flags |= flags;
    if ((flags & 0x3ECAB670) || asEntry) {
        cGridCellEntry* entry = new cGridCellEntry(object, flags);
        AddEntry(entry);
        return 0;
    } else {
        CellObject* cellObject = new CellObject(object, flags);
        AddObject(cellObject);
        return cellObject;
    }
}

// 0x8005495C
void cGridCell::AddObject(CellObject* object) {
#ifdef PORT
    m_portDirty = 1;
#endif
    m_flags |= object->m_flags;
    if (object->m_cell) {
        return;
    }
    if (!m_objects) {
        m_objects = object;
        m_objects->m_next = 0;
        m_objects->m_prev = 0;
    } else {
        object->m_next = m_objects;
        m_objects->m_prev = object;
        m_objects = object;
        m_objects->m_prev = 0;
    }
    object->m_cell = this;
    object->AddRef();
}

// 0x800549D0
void cGridCell::AddEntry(cGridCellEntry* entry) {
#ifdef PORT
    m_portDirty = 1;
#endif
    m_flags |= entry->m_flags;
    if (!m_entries) {
        m_entries = entry;
        m_entries->m_next = 0;
    } else {
        entry->m_next = m_entries;
        m_entries = entry;
    }
}

// 0x80054A0C
#ifdef PORT
// TEMP perf probe (PORT_GRIDSTATS=1): objects walked / matched per callback, logged every 2 s.
#include "port/platform.h"
#include "port/mark.h"
#include <stdlib.h>
#include <string.h>
static int s_gsOn = -1;
static struct { void* cb; unsigned calls, walked, matched; } s_gs[64];
static unsigned long long s_gsNext;
static void GridStats(cGridCellCallback cb, unsigned walked, unsigned matched) {
    int i = 0;
    while (i < 64 && s_gs[i].cb && s_gs[i].cb != (void*)cb) {
        i++;
    }
    if (i < 64) {
        s_gs[i].cb = (void*)cb;
        s_gs[i].calls++;
        s_gs[i].walked += walked;
        s_gs[i].matched += matched;
    }
    unsigned long long now = port_time_us();
    if (now >= s_gsNext) {
        if (s_gsNext) {
            port_log("[grid] per 2 s (ForEach at %p):", (void*)&cGridCell::ForEach);
            for (int k = 0; k < 64 && s_gs[k].cb; k++) {
                port_log("[grid]   cb %p: %u cells, %u walked, %u matched", s_gs[k].cb, s_gs[k].calls,
                         s_gs[k].walked, s_gs[k].matched);
            }
        }
        memset(s_gs, 0, sizeof(s_gs));
        s_gsNext = now + 2000000;
    }
}
#endif
void cGridCell::ForEach(unsigned int mask, cGridCellCallback callback, void* context) {
#ifdef PORT
    if (s_gsOn < 0) {
        s_gsOn = getenv("PORT_GRIDSTATS") != 0;
    }
    if (s_gsOn) {
        unsigned walked = 0, matched = 0;
        if (m_flags & mask) {
            for (CellObject* o = m_objects; o; o = o->m_next) {
                walked++;
                matched += (o->m_flags & mask) != 0;
            }
            for (cGridCellEntry* e = m_entries; e; e = e->m_next) {
                walked++;
                matched += (e->m_flags & mask) != 0;
            }
        }
        GridStats(callback, walked, matched);
    }
    PortMark mk(2);
#endif
    if (m_flags & mask) {
        for (CellObject* object = m_objects; object; object = object->m_next) {
            if (object->m_flags & mask) {
                callback(context, object);
            }
        }
        for (cGridCellEntry* entry = m_entries; entry; entry = entry->m_next) {
            if (entry->m_flags & mask) {
                CellObject temp(entry->m_object, entry->m_flags);
                callback(context, &temp);
            }
        }
    }
}

// 0x80054AF8: the weak implicit CellObject dtor
// @rename 0x80054AF8 __dt__10CellObjectFv
// @rename 0x8015A45C __ct__11tRefCountedFv
// @rename 0x8015A474 __dt__11tRefCountedFv

// (merged from game/CellObject.cpp)
// @rename 0x80054870 fn_80054870__9cGridCellFPvUib
// @rename 0x8005495C AddObject__9cGridCellFP10CellObject
// @rename 0x800549D0 AddEntry__9cGridCellFP14cGridCellEntry
// @rename 0x80054A0C ForEach__9cGridCellFUiPFPvP10CellObject_vPv
// @rename 0x80054AF8 __dt__10CellObjectFv
// @rename 0x8015A45C __ct__11tRefCountedFv
// @rename 0x8015A474 __dt__11tRefCountedFv
