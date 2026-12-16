// UNIT-NOTE: the tEntityTable TU (the open-addressing hash table behind tInventory sections, with
// its two iterators): .text 0x80146FA4-0x80147B10; .data 0x8024E248-0x8024E290 ("tEntityTable",
// RTTI records, vtable 0x8024E284).
#include "pure3d/tEntity.h"

extern "C" void* memset(void* dst, int c, unsigned long n);

// vtable 0x8024E284, size 0x2C
class tEntityTable : public tEntity {
public:
    // Probes the table for one UID (double hashing: start uid & (size-1), step bits 9-16 | 1).
    class RawIterator {
    public:
        RawIterator(tEntityTable* table);
        ~RawIterator();
        tEntity* First(tUID uid);
        tEntity* Next();
        int GetIndex() { return m_index; }

        tEntityTable* m_table; // 0x0
        tUID m_uid;            // 0x8
        int m_index;           // 0x10
        int m_step;            // 0x14
        int m_probes;          // 0x18
    };

    // Walks every live entry.
    class Iterator {
    public:
        Iterator(tEntityTable* table);
        ~Iterator();
        tEntity* First();
        tEntity* Next();

        tEntityTable* m_table; // 0x0
        int m_index;           // 0x4
    };

    tEntityTable();
    virtual ~tEntityTable();
    void RemoveAll();
    int Remove(int count);
    void Grow();
    void Shrink();
    void Rehash(tEntity** entries, int count);
    void Store(tEntity* entity);
    void Remove(tEntity* entity);

    int GetSize() { return m_size; }
    tEntity* GetEntry(int i) { return m_table[i]; }

    bool IsLive(int i) {
        return m_table[i] != 0 && m_table[i] != m_deleted;
    }
    void SetThresholds() {
        m_growAt = m_size / 100 * 80;
        m_shrinkAt = m_size / 100 * 60;
    }
    void Allocate() {
        m_table = new tEntity*[m_size];
        memset(m_table, 0, m_size * sizeof(tEntity*));
    }

    int m_size;          // 0x10: power of two, at least 0x800
    tEntity** m_table;   // 0x14
    int m_count;         // 0x18
    int m_growAt;        // 0x1C
    int m_numDeleted;    // 0x20
    int m_shrinkAt;      // 0x24
    tEntity* m_deleted;  // 0x28: marker left in removed slots
};

// 0x80146FA4
tEntityTable::RawIterator::RawIterator(tEntityTable* table) {
    m_table = table;
    m_uid = 0;
    m_index = 0;
    m_step = 0;
    m_table->AddRef();
}

// 0x80146FD0
tEntityTable::RawIterator::~RawIterator() {
    m_table->Release();
}

#pragma auto_inline off
// 0x80147024
tEntity* tEntityTable::RawIterator::First(tUID uid) {
    m_uid = uid;
    m_index = m_uid & (m_table->GetSize() - 1);
    m_step = ((m_uid >> 9) & 0xFF) | 1;
    m_probes = 0;
    while (m_probes < m_table->m_size) {
        if (m_table->GetEntry(m_index) == 0) {
            return 0;
        }
        if (m_table->GetEntry(m_index)->GetUID() == m_uid) {
            return m_table->m_table[m_index];
        }
        m_index += m_step;
        m_index &= m_table->m_size - 1;
        m_probes++;
    }
    return 0;
}

// 0x80147128
tEntity* tEntityTable::RawIterator::Next() {
    while (m_probes < m_table->m_size) {
        m_index += m_step;
        m_index &= m_table->m_size - 1;
        m_probes++;
        if (m_table->m_table[m_index] == 0) {
            return 0;
        }
        if (m_table->m_table[m_index]->GetUID() == m_uid) {
            return m_table->m_table[m_index];
        }
    }
    return 0;
}

#pragma auto_inline reset
// 0x801471C8
tEntityTable::Iterator::Iterator(tEntityTable* table) {
    m_table = table;
    m_index = 0;
    m_table->AddRef();
}

// 0x801471E8
tEntityTable::Iterator::~Iterator() {
    m_table->Release();
}

// 0x8014723C
tEntity* tEntityTable::Iterator::First() {
    m_index = -1;
    return Next();
}

// 0x80147264
tEntity* tEntityTable::Iterator::Next() {
    m_index++;
    while (m_index < m_table->m_size && !m_table->IsLive(m_index)) {
        m_index++;
    }
    if (m_index < m_table->m_size) {
        return m_table->m_table[m_index];
    }
    return 0;
}

// 0x801472E4
tEntityTable::tEntityTable() {
    m_size = 0x800;
    m_table = 0;
    m_count = 0;
    m_growAt = 0;
    m_numDeleted = 0;
    m_shrinkAt = 0;
    m_deleted = new tEntity;
    m_deleted->SetUID((tUID)-1);
    m_deleted->AddRef();
    Grow();
}

// 0x80147398
tEntityTable::~tEntityTable() {
    RemoveAll();
    delete[] m_table;
    m_deleted->Release();
}

// 0x80147414
void tEntityTable::RemoveAll() {
    if (m_table) {
        for (int i = 0; i < m_size; i++) {
            if (m_table[i] && m_table[i] != m_deleted) {
                m_table[i]->Release();
            }
            m_table[i] = 0;
        }
    }
    m_count = 0;
    m_numDeleted = 0;
    Shrink();
}

// 0x801474C0
// NONMATCHING: register allocation (the original keeps `this` in r27 and the offset in r31);
// instructions are otherwise identical.
int tEntityTable::Remove(int count) {
    int removed = 0;
    if (m_table) {
        for (int i = 0; i < m_size && removed < count; i++) {
            if (m_table[i] && m_table[i] != m_deleted) {
                m_table[i]->Release();
                removed++;
                m_table[i] = m_deleted;
                m_count--;
                m_numDeleted++;
            }
        }
    }
    if (m_count == 0) {
        m_numDeleted = 0;
    }
    Shrink();
    return removed;
}

#pragma auto_inline off
// 0x8014758C
void tEntityTable::Grow() {
    if (m_table) {
        tEntity** old = m_table;
        int oldSize = m_size;
        m_size = oldSize * 2;
        m_numDeleted = 0;
        Allocate();
        Rehash(old, oldSize);
        delete[] old;
    } else {
        delete[] m_table;
        Allocate();
    }
    SetThresholds();
}

#pragma auto_inline reset
// 0x80147690
void tEntityTable::Shrink() {
    if (m_table) {
        m_size = 0x800;
        while (m_size < m_count) {
            m_size *= 2;
        }
        SetThresholds();
        m_numDeleted = 0;
        tEntity** old = m_table;
        Allocate();
        Rehash(old, m_size);
        delete[] old;
    }
}

// 0x80147778
void tEntityTable::Rehash(tEntity** entries, int count) {
    m_count = 0;
    RawIterator it(this);
    for (int i = 0; i < count; i++) {
        if (entries[i] && entries[i] != m_deleted) {
            tUID uid = entries[i]->GetUID();
            for (tEntity* e = it.First(uid); e; e = it.Next()) {
            }
            int index = it.m_index;
            m_table[index] = entries[i];
            m_count++;
        }
    }
}

// 0x80147868
void tEntityTable::Store(tEntity* entity) {
    if (entity) {
        if (m_count >= m_growAt) {
            Grow();
        }
        tUID uid = entity->GetUID();
        RawIterator it(this);
        for (tEntity* e = it.First(uid); e; e = it.Next()) {
        }
        int index = it.GetIndex();
        if (m_table[index] == m_deleted) {
            m_numDeleted--;
        }
        m_table[index] = entity;
        entity->AddRef();
        m_count++;
    }
}

// 0x80147954
void tEntityTable::Remove(tEntity* entity) {
    RawIterator it(this);
    tUID uid = entity->GetUID();
    int index = it.First(uid) ? it.GetIndex() : -1;
    while (index >= 0) {
        if (GetEntry(index) == entity) {
            m_table[index]->Release();
            m_table[index] = m_deleted;
            m_count--;
            if (++m_numDeleted > m_shrinkAt) {
                Shrink();
            }
            break;
        }
        index = it.Next() ? it.GetIndex() : -1;
    }
}
