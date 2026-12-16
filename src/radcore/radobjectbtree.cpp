// UNIT-NOTE: radcore radobjectbtree.cpp TU: .text 0x801D1D78-0x801D2C80 (from
// ~radObjectBTreeNodeStack), .rodata 0x80202E28-0x80202E58 (s_TraversalTable),
// .data ~0x80262F20-0x80263078. No .sdata / .bss / .ctors.
#include "radcore/radobjectbtree.h"

// Traversal state machine: s_TraversalTable[order][step], step 0 = entering a node,
// 1 = left subtree done, 2 = node visited, 3 = right subtree done.
// @data 0x80202E28 s_TraversalTable
static const int s_TraversalTable[3][4] = {
    {2, 3, 1, 4}, // pre-order
    {1, 2, 3, 4}, // in-order
    {1, 3, 4, 2}, // post-order
};

// @stripped
radObjectBTreeNodeStack::radObjectBTreeNodeStack() : m_pData(0), m_capacity(0), m_count(0) {
    m_capacity = 8;
    m_pData = (Entry*)fn_801D1564(m_thisAllocator, m_capacity * sizeof(Entry));
}

// 0x801D1D78
radObjectBTreeNodeStack::~radObjectBTreeNodeStack() {
    m_count = 0;
    fn_801D1508(m_thisAllocator, m_pData);
    m_pData = 0;
}

// @stripped
void radObjectBTreeNodeStack::Push(radObjectBTreeNode* node, int dir) {
    if (m_count + 1 >= m_capacity) {
        Entry* data = (Entry*)fn_801D1564(m_thisAllocator, m_capacity * 2 * sizeof(Entry));
        memcpy(data, m_pData, m_count * sizeof(Entry));
        m_capacity = m_capacity * 2;
        fn_801D1508(m_thisAllocator, m_pData);
        m_pData = data;
    }
    m_pData[m_count].m_node = node;
    m_pData[m_count].m_dir = dir;
    m_count++;
}

// @stripped
radObjectBTreeNode* radObjectBTreeNodeStack::Pop() {
    radObjectBTreeNode* node;
    if (m_count == 0) {
        node = 0;
    } else {
        node = (m_pData + m_count - 1)->m_node;
        m_count--;
    }
    return node;
}

// @stripped
void radObjectBTreeNodeStack::Pop(radObjectBTreeNode** node, int* dir) {
    if (m_count == 0) {
        *node = 0;
        *dir = 0;
    } else {
        radObjectBTreeNodeStack::Entry* e = m_pData + m_count - 1;
        *node = e->m_node;
        *dir = e->m_dir;
        m_count--;
    }
}

// 0x801D1E00
radObjectBTree::radObjectBTree(radMemoryAllocator allocator)
    : radRefCount(1), m_allocator(allocator), m_count(0), m_pRoot(0), m_order(0), m_pCurrent(0),
      m_state(0) {}

// 0x801D1EEC
radObjectBTree::~radObjectBTree() {
    RemoveAll();
}

// 0x801D1FD4
bool radObjectBTree::AddObject(const radKey& key, IRefCount* object) {
    radObjectBTreeNode* parent = 0;
    int dir = 0;
    FindNode(key, &parent, &dir);
    bool result = false;
    if (parent == 0 || dir != 0) {
        radObjectBTreeNode* node = new (m_allocator) radObjectBTreeNode;
        node->m_key = key;
        node->m_xObject = object;
        node->m_pLeft = 0;
        node->m_pRight = 0;

        if (parent == 0) {
            m_pRoot = node;
        } else if (dir > 0) {
            parent->m_pRight = node;
        } else {
            parent->m_pLeft = node;
        }
        m_count++;
        m_pCurrent = 0;
        result = true;
    }
    return result;
}

// 0x801D212C
bool radObjectBTree::RemoveObject(const radKey& key) {
    radObjectBTreeNode* node = 0;
    int dir = 0;
    radObjectBTreeNode* parent;
    int parentDir;
    FindNode(key, &node, &dir);
    bool result = false;
    if (node != 0 && dir == 0) {
        m_stack.Pop(&parent, &parentDir);
        radObjectBTreeNode** link;
        if (parent == 0) {
            link = &m_pRoot;
        } else if (parent->m_pLeft == node) {
            link = &parent->m_pLeft;
        } else {
            link = &parent->m_pRight;
        }

        if (node->GetLeft() == 0) {
            if (node->m_pRight == 0) {
                *link = 0;
            } else {
                *link = node->m_pRight;
            }
        } else if (node->m_pRight == 0) {
            *link = node->m_pLeft;
        } else {
            radObjectBTreeNode* next = node->m_pRight;
            while (next->m_pLeft != 0) {
                next = next->m_pLeft;
            }
            node->m_key = next->m_key;
            node->m_xObject = next->m_xObject;
            node = next;
        }

        node->m_xObject = 0;
        delete node;
        m_count--;
        m_pCurrent = 0;
        result = true;
    }
    return result;
}

// 0x801D23C0
bool radObjectBTree::RemoveObject(IRefCount* object) {
    radKey key = 0;
    IRefCount* current = GetFirst(0, &key);
    while (current != 0 && current != object) {
        current = GetNext(&key);
    }
    bool result = false;
    if (current != 0) {
        result = RemoveObject(key);
    }
    m_pCurrent = 0;
    return result;
}

// 0x801D2464
// NONMATCHING: 99.9%, push-loop registers r29/r30 swapped (pushed node vs regrown buffer)
void radObjectBTree::RemoveAll() {
    m_pCurrent = 0;
    radObjectBTreeNodeStack nodes;
    IRefCount* object = GetFirst(0, 0);
    while (object != 0) {
        nodes.Push(GetCurrentNode(), 0);
        object = GetNext(0);
    }
    while (!nodes.IsEmpty()) {
        radObjectBTreeNode* node;
        int dir;
        nodes.Pop(&node, &dir);
        node->m_xObject = 0;
        delete node;
    }
    m_pRoot = 0;
    m_pCurrent = 0;
    m_count = 0;
}

// 0x801D26A8
IRefCount* radObjectBTree::FindObject(const radKey& key) {
    radObjectBTreeNode* node = 0;
    int dir = 0;
    FindNode(key, &node, &dir);
    IRefCount* object = 0;
    if (node != 0 && dir == 0) {
        object = node->m_xObject;
    }
    return object;
}

// 0x801D26FC
IRefCount* radObjectBTree::GetFirst(int order, radKey* key) {
    m_order = order;
    if (m_order >= 3) {
        m_pCurrent = 0;
        return 0;
    }
    m_pCurrent = m_pRoot;
    m_state = s_TraversalTable[m_order][0];
    m_stack.Clear();
    return GetNext(key);
}

// 0x801D2778
IRefCount* radObjectBTree::GetNext(radKey* key) {
    IRefCount* object = 0;
    radObjectBTreeNode* node = NextNode();
    if (node == 0) {
        if (key != 0) {
            *key = 0;
        }
    } else {
        if (key != 0) {
            *key = node->m_key;
        }
        object = node->m_xObject;
    }
    return object;
}

// 0x801D27DC
unsigned int radObjectBTree::GetSize() {
    return m_count;
}

// 0x801D27E4
void radObjectBTree::FindNode(const radKey& key, radObjectBTreeNode** node, int* dir) {
    *dir = 0;
    *node = 0;
    if (m_pRoot != 0) {
        radObjectBTreeNode* current = *node = m_pRoot;
        m_stack.Clear();
        while (current != 0) {
            *node = current;
            if (key == current->GetKey()) {
                *dir = 0;
                return;
            }
            m_stack.Push(current, 0);
            if (key < current->GetKey()) {
                current = current->m_pLeft;
                if (current == 0) {
                    *dir = -1;
                }
            } else {
                current = current->m_pRight;
                if (current == 0) {
                    *dir = 1;
                }
            }
        }
    }
}

// 0x801D292C
radObjectBTreeNode* radObjectBTree::NextNode() {
    const int(*table)[4] = s_TraversalTable;
    radObjectBTreeNode* node = m_pCurrent;
    if (node == 0) {
        node = 0;
    } else {
        for (;;) {
            if (m_state == 1) {
                if (node->GetLeft() != 0) {
                    m_stack.Push(node, -1);
                    node = node->m_pLeft;
                    m_state = table[m_order][0];
                } else {
                    m_state = table[m_order][1];
                }
            }
            if (m_state == 2) {
                m_state = table[m_order][2];
                break;
            }
            if (m_state == 3) {
                if (node->m_pRight != 0) {
                    m_stack.Push(node, 1);
                    node = node->m_pRight;
                    m_state = table[m_order][0];
                } else {
                    m_state = table[m_order][3];
                }
            }
            if (m_state == 4) {
                if (m_stack.IsEmpty()) {
                    node = 0;
                    break;
                }
                int dir;
                m_stack.Pop(&node, &dir);
                if (dir < 0) {
                    m_state = table[m_order][1];
                } else {
                    m_state = table[m_order][3];
                }
            }
        }
        m_pCurrent = node;
    }
    return node;
}

// 0x801D2BBC
void radObjectBTreeCreate(IRadObjectBTree** tree, radMemoryAllocator allocator) {
    *tree = new (allocator) radObjectBTree(allocator);
}

// 0x801D2C0C
void radObjectBTree::AddRef() {
    radRefCount::AddRef();
}

// 0x801D2C1C
void radObjectBTree::Release() {
    radRefCount::Release();
}

// @rename 0x801D2C78 @4@__dt__14radObjectBTreeFv
// @rename 0x801D2100 __ct__18radObjectBTreeNodeFv
// @rename 0x801D2324 __dt__18radObjectBTreeNodeFv
