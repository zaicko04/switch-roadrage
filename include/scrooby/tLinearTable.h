#ifndef SCROOBY_TLINEARTABLE_H
#define SCROOBY_TLINEARTABLE_H

// tLinearTable: reference-counted open hash table of FeEntity (keyed by uid), used for the
// children of FeParent and the resource lists of FeResourceUser/FeProject. tLinearTableIterator
// walks it (First/Next) or finds a uid (First(key)).
// TU src/scrooby/tLinearTable.cpp: .text 0x8011492C-0x8011513C (iterator, then the table),
// .data 0x8024A2C8-0x8024A318 (vtable __vt__12tLinearTable 0x8024A30C), .sdata 0x802A49E8-0x802A4A00.

#include "scrooby/FeEntity.h"

class tLinearTable : public FeAllocatesMemory, public tRefCounted {
public:
    tLinearTable();          // 0x80114B10
    virtual ~tLinearTable(); // 0x80114BC0

    void RemoveAll();                                   // 0x80114C34
    void Grow();                                        // 0x80114CC0 (doubles the size and rehashes)
    void Insert(FeEntity** items, int count);           // 0x80114DA8
    FeEntity* Find(tUID uid);                           // 0x80114E14
    void InsertNoAddRef(FeEntity* entity);              // 0x80114E80
    inline void DoInsert(FeEntity* entity);
    void Add(FeEntity* entity);                         // 0x80114F68
    void Replace(FeEntity* old, FeEntity* replacement); // 0x8011505C

    int GetSize() const { return m_size; }
    FeEntity* GetItem(int index) const { return m_items[index]; }
    FeEntity* GetDeleted() const { return m_deleted; }
    int GetCount() const { return m_count; }
    bool IsFull() const { return m_count >= m_growAt; }

    int m_size;          // 0x8 (slots)
    FeEntity** m_items;  // 0xC
    int m_count;         // 0x10
    int m_growAt;        // 0x14 (80% of m_size)
    int m_deletedCount;  // 0x18
    int m_shrinkAt;      // 0x1C (60% of m_size)
    FeEntity* m_deleted; // 0x20 (marker for a deleted slot)
};

struct tLinearTableIterator : public FeAllocatesMemory {
    tLinearTableIterator(tLinearTable* table); // 0x8011492C (AddRef)
    ~tLinearTableIterator();                   // 0x8011494C (Release)
    FeEntity* First();                         // 0x80114998
    FeEntity* First(tUID key);                 // 0x801149CC (first entry with that uid)
    FeEntity* Next();                          // 0x801149FC
    FeEntity* Current();                       // 0x80114AD8
    int GetIndex() const { return m_index; }

    tLinearTable* m_table; // 0x0
    int m_index;           // 0x4
    tUID m_key;            // 0x8
};

#endif
