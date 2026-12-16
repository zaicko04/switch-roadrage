// The tLinearTable TU (iterator, then the table): .text 0x8011492C-0x8011513C,
// .data 0x8024A2C8-0x8024A318 (vtable 0x8024A30C), .sdata 0x802A49E8-0x802A4A00.

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/tLinearTable.h"

extern "C" void* memset(void* dst, int c, unsigned long n);

inline void ReleaseRef(tRefCounted* object) {
    fn_8015A4C0(object);
}

// 0x8011492C
tLinearTableIterator::tLinearTableIterator(tLinearTable* table) {
    m_table = table;
    m_index = 0;
    m_table->AddRef();
}

// 0x8011494C
tLinearTableIterator::~tLinearTableIterator() {
    ReleaseRef(m_table);
}

// 0x80114998
FeEntity* tLinearTableIterator::First() {
    m_index = -1;
    m_key = 0;
    return Next();
}

// 0x801149CC
FeEntity* tLinearTableIterator::First(tUID key) {
    m_index = -1;
    m_key = key;
    return Next();
}

// 0x801149FC
FeEntity* tLinearTableIterator::Next() {
    m_index++;
    while (m_index < m_table->m_size && m_table->m_items[m_index] == 0) {
        m_index++;
    }
    while (m_index < m_table->m_size) {
        FeEntity* entity = m_table->m_items[m_index];
        if (entity != 0) {
            if (m_key == 0 && entity != m_table->m_deleted) {
                break;
            }
            if (m_key == entity->m_uid) {
                break;
            }
        }
        m_index++;
    }
    if (m_index < m_table->m_size) {
        return m_table->m_items[m_index];
    }
    return 0;
}

// 0x80114AD8
FeEntity* tLinearTableIterator::Current() {
    if (m_index >= 0 || m_index < m_table->m_size) {
        return m_table->m_items[m_index];
    }
    return 0;
}

// 0x80114B10
tLinearTable::tLinearTable() {
    m_size = 16;
    m_items = 0;
    m_count = 0;
    m_growAt = 0;
    m_deletedCount = 0;
    m_shrinkAt = 0;
    m_deleted = new (lbl_802A4D4C) FeEntity;
    m_deleted->SetUID((tUID)-1);
    m_deleted->AddRef();
    Grow();
}

// 0x80114BC0
tLinearTable::~tLinearTable() {
    RemoveAll();
    delete[] m_items;
    fn_8015A4C0(m_deleted);
}

// 0x80114C34
void tLinearTable::RemoveAll() {
    if (m_items != 0) {
        for (int i = 0; i < m_size; i++) {
            if (m_items[i] != 0 && m_items[i] != m_deleted) {
                fn_8015A4C0(m_items[i]);
            }
            m_items[i] = 0;
        }
    }
    m_count = 0;
    m_deletedCount = 0;
}

// 0x80114CC0
void tLinearTable::Grow() {
    if (m_items != 0) {
        FeEntity** oldItems = m_items;
        int oldSize = m_size;
        m_count = 0;
        m_size *= 2;
        m_deletedCount = 0;
        m_items = (FeEntity**)fn_8011DE6C(lbl_802A4D4C, m_size * 4);
        memset(m_items, 0, m_size * 4);
        Insert(oldItems, oldSize);
        delete[] oldItems;
    } else {
        delete[] m_items;
        m_items = (FeEntity**)fn_8011DE6C(lbl_802A4D4C, m_size * 4);
        memset(m_items, 0, m_size * 4);
    }
    m_growAt = m_size / 100 * 80;
    m_shrinkAt = m_size / 100 * 60;
}

// 0x80114DA8
void tLinearTable::Insert(FeEntity** items, int count) {
    for (int i = 0; i < count; i++) {
        if (items[i] != 0 && items[i] != m_deleted) {
            InsertNoAddRef(items[i]);
        }
    }
}

// 0x80114E14
FeEntity* tLinearTable::Find(tUID uid) {
    tLinearTableIterator it(this);
    FeEntity* entity = it.First(uid);
    return entity;
}

inline void tLinearTable::DoInsert(FeEntity* entity) {
    if (m_count >= m_growAt) {
        Grow();
    }
    tLinearTableIterator it(this);
    for (it.m_index = 0; it.m_index < it.m_table->m_size; it.m_index++) {
        FeEntity* item = it.m_table->m_items[it.m_index];
        if (item == 0 || item == it.m_table->GetDeleted()) {
            break;
        }
    }
    int index = it.GetIndex();
    if (m_items[index] == m_deleted) {
        m_deletedCount--;
    }
    m_items[index] = entity;
    m_count++;
}

// 0x80114E80
void tLinearTable::InsertNoAddRef(FeEntity* entity) {
    DoInsert(entity);
}

// 0x80114F68
void tLinearTable::Add(FeEntity* entity) {
    DoInsert(entity);
    entity->AddRef();
}

// 0x8011505C
void tLinearTable::Replace(FeEntity* old, FeEntity* replacement) {
    tLinearTableIterator it(this);
    tUID uid = old->m_uid;
    int index;
    for (it.m_index = 0; (index = it.m_index) < it.m_table->GetSize(); it.m_index++) {
        FeEntity* item = it.m_table->GetItem(index);
        if (item == 0) {
            index = -1;
            break;
        }
        if (uid == item->GetUID()) {
            break;
        }
    }
    if (index >= 0) {
        fn_8015A4C0(m_items[index]);
        m_items[index] = replacement;
        replacement->AddRef();
    }
}
