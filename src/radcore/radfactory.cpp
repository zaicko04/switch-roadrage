// UNIT-NOTE: radcore radFactory TU (create-by-type-name functions): .text 0x801E6BB8-0x801E6EA4
// (radFactoryNode's ctor/dtor are weak), .sbss 0x802A9AB0-0x802A9ABC.
#include "radcore/radnamespace.h"

// @data 0x802A9AB0 s_factoryInitializeCount
// @data 0x802A9AB4 s_factoryAllocator
// @data 0x802A9AB8 s_factoryList

static int s_factoryInitializeCount;             // 0x802A9AB0
static radMemoryAllocator s_factoryAllocator;   // 0x802A9AB4
static radFactoryNode* s_factoryList;           // 0x802A9AB8

// @rename 0x801E6BB8 fn_801E6BB8
void fn_801E6BB8(radMemoryAllocator allocator) {
    s_factoryAllocator = allocator;
    s_factoryInitializeCount++;
}

// @rename 0x801E6BCC fn_801E6BCC
void fn_801E6BCC() {
    s_factoryInitializeCount--;
    if (s_factoryInitializeCount == 0) {
        radFactoryNode* node = s_factoryList;
        while (node != 0) {
            radFactoryNode* current = node;
            node = node->m_next;
            delete current;
        }
        s_factoryList = 0;
    }
}

// @rename 0x801E6C44 __dt__14radFactoryNodeFv

// @rename 0x801E6CAC fn_801E6CAC
void fn_801E6CAC(const char* name, radFactoryCreateFunction create) {
    fn_801E6D08(radMakeKey(name), create);
}

// @rename 0x801E6D08 fn_801E6D08
void fn_801E6D08(radKey key, radFactoryCreateFunction create) {
    s_factoryList = new (s_factoryAllocator) radFactoryNode(key, create, 0, s_factoryList);
}

// @rename 0x801E6D68 __ct__14radFactoryNodeFUiPFi_P9IRefCountPFPP9IRefCounti_vP14radFactoryNode

// @rename 0x801E6D9C fn_801E6D9C
void fn_801E6D9C(const char* name, IRefCount** object, radMemoryAllocator allocator) {
    fn_801E6DF8(radMakeKey(name), object, allocator);
}

// @rename 0x801E6DF8 fn_801E6DF8
void fn_801E6DF8(radKey key, IRefCount** object, radMemoryAllocator allocator) {
    for (radFactoryNode* node = s_factoryList; node != 0; node = node->m_next) {
        if (node->m_key == key) {
            if (node->m_create != 0) {
                *object = node->m_create(allocator);
                if (*object != 0) {
                    (*object)->AddRef();
                }
                return;
            }
            if (node->m_create2 != 0) {
                node->m_create2(object, allocator);
                return;
            }
        }
    }
    *object = 0;
}
