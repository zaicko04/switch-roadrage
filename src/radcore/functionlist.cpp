// UNIT-NOTE: radcore FunctionList TU (radremotecommand/functionlist.cpp): .text 0x801D4260-0x801D45B8
// (the constructor through the weak FunctionList::AddRef/Release 0x801D4550/0x801D4560).
// .sdata 0x802A7ED0-0x802A7EF0 ("" + type_info), .data 0x802635F0-0x80263668 (names, base lists,
// FunctionList vtable). No .bss / .ctors.
#include "radcore/RemoteCommand.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);

// 0x801D4260
FunctionList::FunctionList(radMemoryAllocator allocator)
    : radRefCount(0), m_head(0), m_count(0), m_iterator(0), m_allocator(allocator) {}

// 0x801D42A8
FunctionList::~FunctionList() {
    RemoveAll();
}

// 0x801D4330
void FunctionList::Add(const char* name, radRemoteCommandFunction function, void* userData) {
    Entry* entry = (Entry*)fn_801D1564(m_allocator, sizeof(Entry));
    strcpy(entry->m_name, name);
    entry->m_function = function;
    entry->m_userData = userData;
    entry->m_next = 0;
    if (m_head == 0) {
        m_head = entry;
    } else {
        entry->m_next = m_head;
        m_head = entry;
    }
    m_count++;
}

// 0x801D43B4
bool FunctionList::Remove(const char* name) {
    Entry* entry;
    Entry* previous = 0;
    entry = m_head;
    while (entry != 0) {
        if (strcmp(entry->m_name, name) == 0) {
            break;
        }
        previous = entry;
        entry = entry->m_next;
    }

    if (entry == 0) {
        return false;
    }

    if (entry == m_head) {
        m_head = m_head->m_next;
    } else {
        previous->m_next = entry->m_next;
    }
    fn_801D148C(entry);
    m_count--;
    return true;
}

// 0x801D4458
void FunctionList::Lookup(const char* name, radRemoteCommandFunction* function, void** userData) {
    Entry* entry = m_head;
    while (entry != 0) {
        if (strcmp(entry->m_name, name) == 0) {
            *function = entry->m_function;
            *userData = entry->m_userData;
            return;
        }
        entry = entry->m_next;
    }
    *function = 0;
    *userData = 0;
}

// 0x801D44D0
const char* FunctionList::GetNext() {
    if (m_iterator != 0) {
        Entry* entry = m_iterator;
        m_iterator = entry->m_next;
        return entry->m_name;
    }
    return "";
}

// 0x801D44F4
void FunctionList::Reset() {
    m_iterator = m_head;
}

// 0x801D4500
void FunctionList::RemoveAll() {
    Entry* next = m_head;
    while (next != 0) {
        next = m_head->m_next;
        fn_801D148C(m_head);
        m_head = next;
    }
}

// 0x801D4548
unsigned int FunctionList::GetCount() {
    return m_count;
}

// @rename 0x801D4550 AddRef__12FunctionListFv
// @rename 0x801D4560 Release__12FunctionListFv
