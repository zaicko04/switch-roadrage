#ifndef RADCORE_RADOBJECTBTREE_H
#define RADCORE_RADOBJECTBTREE_H

// radcore radObjectBTree: a binary search tree of ref-counted objects keyed by radKey, with a
// resumable pre/in/post-order iterator (GetFirst/GetNext) driven by an explicit node stack.

#include "radcore/radobject.hpp" // radObject, radRefCount, radMemoryAllocator, radKey
#include "radcore/ref.hpp"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

class IRadObjectBTree : public IRefCount {
public:
    virtual bool AddObject(const radKey& key, IRefCount* object) = 0; // 0x10
    virtual bool RemoveObject(const radKey& key) = 0;                 // 0x14
    virtual bool RemoveObject(IRefCount* object) = 0;                 // 0x18
    virtual void RemoveAll() = 0;                                     // 0x1C
    virtual IRefCount* FindObject(const radKey& key) = 0;             // 0x20
    virtual IRefCount* GetFirst(int order, radKey* key) = 0;          // 0x24 (0 pre, 1 in, 2 post)
    virtual IRefCount* GetNext(radKey* key) = 0;                      // 0x28
    virtual unsigned int GetSize() = 0;                               // 0x2C
};

class radObjectBTreeNode : public radObject {
public:
    radObjectBTreeNode() : m_xObject() {}
    virtual ~radObjectBTreeNode() {}

    const radKey& GetKey() { return m_key; }
    radObjectBTreeNode* GetLeft() { return m_pLeft; }
    radObjectBTreeNode* GetRight() { return m_pRight; }

    radKey m_key;                 // 0x8
    ref<IRefCount> m_xObject;     // 0xC
    radObjectBTreeNode* m_pLeft;  // 0x10
    radObjectBTreeNode* m_pRight; // 0x14
};

// Stack of (node, direction) pairs: direction -1 = descended left, 1 = right, 0 = path only.
class radObjectBTreeNodeStack : public radObject {
public:
    struct Entry {
        unsigned int m_unk0;        // 0x0
        unsigned int m_unk4;        // 0x4
        radObjectBTreeNode* m_node; // 0x8
        int m_dir;                  // 0xC
    };

    radObjectBTreeNodeStack();
    virtual ~radObjectBTreeNodeStack();

    void Clear() { m_count = 0; }
    bool IsEmpty() { return m_count == 0; }
    void Push(radObjectBTreeNode* node, int dir);
    radObjectBTreeNode* Pop();
    void Pop(radObjectBTreeNode** node, int* dir);

    Entry* m_pData;          // 0x8
    unsigned int m_capacity; // 0xC
    unsigned int m_count;    // 0x10
};

class radObjectBTree : public IRadObjectBTree, public radRefCount {
public:
    radObjectBTree(radMemoryAllocator allocator);
    virtual ~radObjectBTree();

    virtual void AddRef();
    virtual void Release();
    virtual bool AddObject(const radKey& key, IRefCount* object);
    virtual bool RemoveObject(const radKey& key);
    virtual bool RemoveObject(IRefCount* object);
    virtual void RemoveAll();
    virtual IRefCount* FindObject(const radKey& key);
    virtual IRefCount* GetFirst(int order, radKey* key);
    virtual IRefCount* GetNext(radKey* key);
    virtual unsigned int GetSize();

    void FindNode(const radKey& key, radObjectBTreeNode** node, int* dir);
    radObjectBTreeNode* NextNode();
    // Value-returning inline accessors: each one the original called adds an 8-byte frame slot.
    radObjectBTreeNode* GetCurrentNode() { return m_pCurrent; }

    radMemoryAllocator m_allocator;   // 0x10
    unsigned int m_count;             // 0x14
    radObjectBTreeNode* m_pRoot;      // 0x18
    radObjectBTreeNodeStack m_stack;  // 0x1C
    int m_order;                      // 0x30
    radObjectBTreeNode* m_pCurrent;   // 0x34
    int m_state;                      // 0x38 (1 left, 2 visit, 3 right, 4 up)
};

void radObjectBTreeCreate(IRadObjectBTree** tree, radMemoryAllocator allocator);

#endif
