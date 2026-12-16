// UNIT-NOTE: radcore radobjectlist.cpp TU: .text 0x801D2C80-0x801D31E0,
// .data 0x80263078-0x802631B8. No .sdata / .bss / .ctors.
#include "radcore/radobjectlist.h"

// 0x801D2C80
void radObjectListCreate(IRadObjectList** list, radMemoryAllocator allocator) {
    *list = new (allocator) radObjectList(allocator);
}

// 0x801D2CD0
radObjectList::radObjectList(radMemoryAllocator allocator)
    : radRefCount(1), m_count(0), m_currentIndex(0), m_pHead(0), m_pTail(0), m_pCurrent(0) {}

// 0x801D2D40
void radObjectList::AddRef() {
    radRefCount::AddRef();
}

// 0x801D2D50
void radObjectList::Release() {
    radRefCount::Release();
}

// 0x801D2DAC
void radObjectList::AddObject(IRefCount* object) {
    radObjectListNode* node = new (m_thisAllocator) radObjectListNode;
    node->m_xObject = object;
    node->m_pNext = 0;
    if (m_pTail != 0) {
        m_pTail->m_pNext = node;
    } else {
        m_pHead = node;
    }
    m_pTail = node;
    m_count++;
    m_pCurrent = m_pHead;
    m_currentIndex = 0;
}

// 0x801D2EB4
void radObjectList::RemoveObject(IRefCount* object) {
    radObjectListNode* previous = 0;
    radObjectListNode* node = m_pHead;
    while (node != 0) {
        if (node->m_xObject.m_p == object) {
            if (node->m_pNext == 0) {
                m_pTail = previous;
            }
            if (previous == 0) {
                m_pHead = node->m_pNext;
            } else {
                previous->m_pNext = node->m_pNext;
            }
            delete node;
            m_count--;
            m_pCurrent = m_pHead;
            m_currentIndex = 0;
            return;
        }
        previous = node;
        node = node->m_pNext;
    }
}

// 0x801D300C
void radObjectList::Reset() {
    m_pCurrent = m_pHead;
    m_currentIndex = 0;
}

// 0x801D3020
IRefCount* radObjectList::GetNext() {
    if (m_pCurrent != 0) {
        IRefCount* object = m_pCurrent->m_xObject;
        m_pCurrent = m_pCurrent->m_pNext;
        m_currentIndex++;
        return object;
    }
    return 0;
}

// 0x801D3054
IRefCount* radObjectList::GetAt(unsigned int index) {
    if (m_currentIndex >= m_count || m_currentIndex > index) {
        m_currentIndex = 0;
        m_pCurrent = m_pHead;
    }
    while (m_pCurrent != 0) {
        if (m_currentIndex >= index) {
            return m_pCurrent->m_xObject;
        }
        m_pCurrent = m_pCurrent->m_pNext;
        m_currentIndex++;
    }
    return 0;
}

// 0x801D30BC
void radObjectList::RemoveAll() {
    radObjectListNode* node = m_pHead;
    while (node != 0) {
        radObjectListNode* toDelete = node;
        node = node->m_pNext;
        delete toDelete;
    }
    m_pCurrent = 0;
    m_pTail = 0;
    m_pHead = 0;
    m_currentIndex = 0;
    m_count = 0;
}

// 0x801D3130
unsigned int radObjectList::GetSize() {
    return m_count;
}

// 0x801D3138
radObjectList::~radObjectList() {
    RemoveAll();
}

// @rename 0x801D31D8 @4@__dt__13radObjectListFv
// @rename 0x801D2E88 __ct__17radObjectListNodeFv
// @rename 0x801D2F70 __dt__17radObjectListNodeFv
