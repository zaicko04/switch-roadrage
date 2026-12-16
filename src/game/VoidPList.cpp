// UNIT-NOTE: VoidPList TU: .text 0x8013F83C-0x8013FCD0, .data 0x8024DB18-0x8024DB30 (GC/1.2.5n).
// The provisional unit also held three later TUs, now game/DebugStream.cpp (0x8013FCD0-0x801400C0),
// pure3d/tPlatform.cpp (0x801400C0-0x8014057C) and pure3d/tBillboardQuad.cpp (0x8014057C-0x80140F64),
// which were built with GC/1.2.5.
#include "game/VoidPList.h"
#include "radmath/matrix.hpp"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// 0x8013F83C
VoidPList::VoidPList(int capacity) {
    m_locked = false;
    m_count = 0;
    m_capacity = capacity;
    m_data = new void*[m_capacity];
}

// 0x8013F894
VoidPList::~VoidPList() {
    delete[] m_data;
}

// 0x8013F8F4
void VoidPList::Remove(void* p) {
    for (int i = m_count - 1; i >= 0; i--) {
        if (p == m_data[i]) {
            RemoveAt(i);
        }
    }
}

// 0x8013F978
bool VoidPList::Contains(void* p) {
    for (int i = 0; i < m_count; i++) {
        if (p == m_data[i]) {
            return true;
        }
    }
    return false;
}

// 0x8013F9B4
void VoidPList::Add(void* p) {
    if (GetNum() >= m_capacity) {
        Grow();
    }
    m_data[m_count] = p;
    m_count++;
}

// 0x8013FA1C
void VoidPList::Grow() {
    Reserve(m_capacity * 2);
}

// 0x8013FA44
void VoidPList::Reserve(int capacity) {
    if (m_capacity < capacity) {
        void** data = new void*[capacity];
        if (m_count > 0) {
            memcpy(data, m_data, m_count * sizeof(void*));
        }
        delete[] m_data;
        m_data = data;
        m_capacity = capacity;
    }
}

// 0x8013FAC4
void VoidPList::Clear() {
    m_count = 0;
}

// 0x8013FAD0
void VoidPList::RemoveAt(int index) {
    if (index < m_count) {
        for (; index < m_count - 1; index++) {
            m_data[index] = m_data[index + 1];
        }
        m_count--;
    }
}

// 0x8013FB14
void VoidPList::Set(int index, void* p) {
    m_data[index] = p;
}

// 0x8013FB24
void VoidPList::Compact() {
    if (m_count <= 0) {
        return;
    }
    int dst = -1;
    for (int i = 0; i < m_count; i++) {
        void* p = m_data[i];
        if (p == 0) {
            if (dst == -1) {
                dst = i;
            }
        } else if (dst != -1) {
            m_data[dst] = p;
            dst++;
        }
    }
    if (dst != -1) {
        m_count = dst;
    }
}

// 0x8013FB98
void VoidPList::Append(VoidPList* other) {
    if (other->GetNum() > 0) {
        int count = m_count + other->m_count;
        if (m_capacity < count) {
            Reserve(count);
        }
        if (other->m_count > 0) {
            memcpy(m_data + m_count, other->m_data, other->m_count * sizeof(void*));
        }
        m_count += other->m_count;
    }
}

// 0x8013FC70
VoidPListLock::VoidPListLock(PhCollisionList* list) {
    m_list = (VoidPList*)list;
    m_list->m_locked = true;
}

// 0x8013FC84
VoidPListLock::~VoidPListLock() {
    m_list->m_locked = false;
}
