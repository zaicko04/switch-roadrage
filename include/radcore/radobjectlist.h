#ifndef RADCORE_RADOBJECTLIST_H
#define RADCORE_RADOBJECTLIST_H

// radcore radObjectList: a singly linked list of ref-counted objects with a cached iterator.

#include "radcore/radobjectbtree.h" // radObject, radRefCount, ref<T>

class IRadObjectList : public IRefCount {
public:
    virtual void AddObject(IRefCount* object) = 0;       // 0x10
    virtual void RemoveObject(IRefCount* object) = 0;    // 0x14
    virtual IRefCount* GetNext() = 0;                    // 0x18
    virtual void Reset() = 0;                            // 0x1C
    virtual IRefCount* GetAt(unsigned int index) = 0;    // 0x20
    virtual unsigned int GetSize() = 0;                  // 0x24
    virtual void RemoveAll() = 0;                        // 0x28
};

class radObjectListNode : public radObject {
public:
    radObjectListNode() : m_xObject() {}
    virtual ~radObjectListNode() {}

    ref<IRefCount> m_xObject;    // 0x8
    radObjectListNode* m_pNext;  // 0xC
};

class radObjectList : public IRadObjectList, public radRefCount {
public:
    radObjectList(radMemoryAllocator allocator);
    virtual ~radObjectList();

    virtual void AddRef();
    virtual void Release();
    virtual void AddObject(IRefCount* object);
    virtual void RemoveObject(IRefCount* object);
    virtual IRefCount* GetNext();
    virtual void Reset();
    virtual IRefCount* GetAt(unsigned int index);
    virtual unsigned int GetSize();
    virtual void RemoveAll();

    unsigned int m_count;             // 0x10
    unsigned int m_currentIndex;      // 0x14
    radObjectListNode* m_pHead;       // 0x18
    radObjectListNode* m_pTail;       // 0x1C
    radObjectListNode* m_pCurrent;    // 0x20
};

void radObjectListCreate(IRadObjectList** list, radMemoryAllocator allocator);

#endif
