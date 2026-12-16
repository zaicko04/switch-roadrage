// UNIT-NOTE: radcore controllerbuffer.cpp TU (GameCube controller backend): .text 0x801D56E0-0x801D5AEC,
// .data 0x80263918-0x802639E0 (type names, ControllerBuffer and IRadControllerBuffer vtables),
// .sdata 0x802A7F58-0x802A7F68 (type_info). No .bss / .ctors.
#pragma auto_inline off
#include "radcore/radcontrollergcn.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// 0x801D56E0
void radControllerBufferCreate(IRadControllerBuffer** buffer, radMemoryAllocator allocator) {
    *buffer = new (allocator) ControllerBuffer(allocator);
}

// 0x801D5730
ControllerBuffer::ControllerBuffer(radMemoryAllocator allocator)
    : m_refCount(1), m_pData(0), m_numEntries(0), m_entrySize(0), m_readIndex(0), m_writeIndex(0),
      m_pEntries(0), m_allocator(allocator) {}

// 0x801D579C
ControllerBuffer::~ControllerBuffer() {
    fn_801D1508(m_allocator, m_pData);
    fn_801D1508(m_allocator, m_pEntries);
}

// 0x801D582C
void ControllerBuffer::AddRef() {
    m_refCount++;
}

// 0x801D583C
void ControllerBuffer::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801D588C
void ControllerBuffer::Initialize(unsigned int numEntries, unsigned int entrySize) {
    m_entrySize = entrySize;
    SetNumEntries(numEntries);
}

// 0x801D58BC
void ControllerBuffer::SetNumEntries(unsigned int numEntries) {
    if (m_pData != 0 && m_pEntries != 0) {
        fn_801D1508(m_allocator, m_pData);
        fn_801D1508(m_allocator, m_pEntries);
    }
    m_numEntries = numEntries;
    m_pData = (unsigned char*)fn_801D1564(m_allocator, m_numEntries * m_entrySize);
    m_pEntries = (unsigned char**)fn_801D1564(m_allocator, m_numEntries * sizeof(unsigned char*));
    for (unsigned int i = 0; i < m_numEntries; i++) {
        m_pEntries[i] = m_pData + m_entrySize * i;
    }
    m_readIndex = 0;
    m_writeIndex = 0;
}

// 0x801D598C
void ControllerBuffer::AddEntry(const void* entry) {
    memcpy(m_pEntries[m_writeIndex], entry, m_entrySize);
    m_writeIndex = (m_writeIndex + 1) % m_numEntries;
    if (m_writeIndex == m_readIndex) {
        m_readIndex = (m_readIndex + 1) % m_numEntries;
    }
}

// 0x801D5A10
bool ControllerBuffer::PeekEntry(void* entry, unsigned int size) {
    if (m_readIndex == m_writeIndex) {
        return false;
    }
    memcpy(entry, m_pEntries[m_readIndex], size);
    return true;
}

// 0x801D5A5C
bool ControllerBuffer::GetEntry(void* entry) {
    if (m_readIndex == m_writeIndex) {
        return false;
    }
    memcpy(entry, m_pEntries[m_readIndex], m_entrySize);
    m_readIndex = (m_readIndex + 1) % m_numEntries;
    return true;
}

// 0x801D5AD4
void ControllerBuffer::Flush() {
    m_readIndex = 0;
    m_writeIndex = 0;
}

#pragma auto_inline reset

// @rename 0x801D5AE4 @4@__dt__16ControllerBufferFv
