// UNIT-NOTE: the tMemHeap TU: .text 0x801545B4-0x8015491C, .data 0x8024F8A0-0x8024F8B8, .sdata
// 0x802A5B08-0x802A5B10 (see include/pure3d/tMemHeap.h).
#include "pure3d/tMemHeap.h"

// 0x801545B4
tMemHeap::tMemHeap(unsigned int blockSize) {
    m_blockSize = 0x1000;
    m_first = 0;
    Init(0);
}

// 0x80154608
tMemHeap::~tMemHeap() {
    FreeAll();
}

// 0x80154668
void tMemHeap::Init(unsigned int size) {
    if (m_first) {
        FreeAll();
    }
    if (size) {
        m_first = NewBlock(size);
    }
    m_current = m_first;
    m_used = 0;
    m_blockCount = 0;
    m_allocCount = 0;
    m_wasted = 0;
    m_totalSize = size;
    m_free = size;
}

// 0x801546EC
tMemHeap::Block* tMemHeap::NewBlock(unsigned int size) {
    Block* block = (Block*)new char[size + sizeof(Block)];
    block->size = size;
    block->data = (char*)block + sizeof(Block);
    block->next = 0;
    m_totalSize += size;
    m_blockCount++;
    return block;
}

// 0x80154754
void tMemHeap::FreeAll() {
    Block* block = m_first;
    while (block) {
        Block* next = block;
        block = block->next;
        delete next;
    }
    m_current = 0;
    m_first = 0;
    m_totalSize = 0;
    m_blockCount = 0;
    m_allocCount = 0;
    m_wasted = 0;
    m_free = 0;
}

// 0x801547C0
void* tMemHeap::Allocate(unsigned int size) {
    if (!m_first) {
        m_first = m_current = NewBlock(m_blockSize);
    }
    char* p;
    if (m_used + size < m_current->size) {
        p = m_current->data + m_used;
        m_used += (size + 3) & ~3;
    } else {
        m_wasted += m_current->size - m_used;
        if (!m_current->next) {
            m_current->next = NewBlock(m_blockSize);
        }
        m_current = m_current->next;
        p = m_current->data;
        m_used = (size + 3) & ~3;
    }
    m_allocCount++;
    m_free = m_current->size - m_used;
    return p;
}
