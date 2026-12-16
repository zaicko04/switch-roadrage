#ifndef GAME_CGRIDCELL_H
#define GAME_CGRIDCELL_H

#include "game/CellObject.h"

// A lightweight (not reference-counted) registration in a cGridCell, used for the flags in
// the mask 0x3ECAB670 (see cGridCell::fn_80054870). size 0xC
struct cGridCellEntry {
    cGridCellEntry(void* object, unsigned int flags) : m_object(object), m_flags(flags), m_next(0) {}

    void* m_object;          // 0x0
    unsigned int m_flags;    // 0x4
    cGridCellEntry* m_next;  // 0x8
};

typedef void (*cGridCellCallback)(void* context, CellObject* object);

// One cell of the world grid built by cGridLoader (allocated as an array, 0x14 bytes each).
// vtable 0x8020CCFC. size 0x14
class cGridCell {
public:
    cGridCell();
    virtual ~cGridCell();

    CellObject* fn_80054870(void* object, unsigned int flags, bool asEntry);
    void AddObject(CellObject* object);
    void AddEntry(cGridCellEntry* entry);
    void ForEach(unsigned int mask, cGridCellCallback callback, void* context);

    bool m_unk4;              // 0x4
#ifdef PORT
    unsigned char m_portDirty; // 0x5 (in the padding) the lists changed since cGridRenderable.cpp's
                               // cache read them
#endif
    CellObject* m_objects;    // 0x8
    cGridCellEntry* m_entries; // 0xC
    unsigned int m_flags;     // 0x10 union of the flags of everything in the cell
};

#endif
