// UNIT-NOTE: radcore radNameSpace TU: .text 0x801E5F70-0x801E6BB8 (the list node ctors/dtors are
// weak; ends with the dtor thunk 0x801E6BB0), .sbss s_list 0x802A9AA8.
#include "radcore/radnamespace.h"
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @data 0x80205F64 __vt__9IRefCount
// @data 0x80265DA4 __vt__13IRadNameSpace

radNameSpace* radNameSpace::s_list;

// 0x801E5F70
IRadNameSpace* fn_801E5F70(radMemoryAllocator allocator) {
    return new (allocator) radNameSpace(allocator);
}

// 0x801E5FB4
radNameSpace::radNameSpace(radMemoryAllocator allocator)
    : radRefCount(0), m_key(0), m_numInstances(0), m_instances(0), m_linked(0) {
    m_next = s_list;
    s_list = this;
}

// 0x801E6028
IRadNameSpace* fn_801E6028(const char* name) {
    radNameSpace* nameSpace = radNameSpace::s_list;
    while (nameSpace != 0) {
        if (nameSpace->GetInstance(name) != 0) {
            return nameSpace;
        }
        nameSpace = nameSpace->m_next;
    }
    return 0;
}

// 0x801E6090
IRefCount* radNameSpace::GetInstance(const char* name) {
    return GetInstance(radMakeKey(name));
}

// 0x801E60F8
IRefCount* radNameSpace::GetInstance(radKey key) {
    for (InstanceListNode* node = m_instances; node != 0; node = node->m_next) {
        if (node->m_key == key) {
            return node->m_object;
        }
    }
    for (LinkedNameSpaceListNode* link = m_linked; link != 0; link = link->m_next) {
        IRefCount* object = link->m_nameSpace->GetInstance(key);
        if (object != 0) {
            return object;
        }
    }
    return 0;
}

// 0x801E6184
void radNameSpace::AddRef() {
    radRefCount::AddRef();
}

// 0x801E6194
void radNameSpace::Release() {
    radRefCount::Release();
}

// 0x801E61F0
void radNameSpace::SetKey(radKey key) {
    m_key = key;
}

// 0x801E61F8
void radNameSpace::SetName(const char* name) {
    m_key = radMakeKey(name);
    radTypeInfoSystemGet()->AddString(m_key, name);
}

// 0x801E627C
radKey radNameSpace::GetKey() {
    return m_key;
}

// 0x801E6284
void radNameSpace::AddInstance(radKey key, IRefCount* object) {
    InstanceListNode* node = new (m_thisAllocator) InstanceListNode;
    node->m_next = m_instances;
    object->AddRef();
    node->m_object = object;
    node->m_key = key;
    m_instances = node;
    m_numInstances++;
}

// 0x801E6334
void radNameSpace::AddInstance(const char* name, IRefCount* object) {
    AddInstance(radMakeKey(name), object);
}

// 0x801E639C
bool radNameSpace::RemoveInstance(IRefCount* object) {
    InstanceListNode* previous = 0;
    InstanceListNode* node = m_instances;
    while (node != 0) {
        if (node->m_object == object) {
            if (previous != 0) {
                previous->m_next = node->m_next;
            } else {
                m_instances = node->m_next;
            }
            node->m_object->Release();
            delete node;
            m_numInstances--;
            return true;
        }
        previous = node;
        node = node->m_next;
    }
    for (LinkedNameSpaceListNode* link = m_linked; link != 0; link = link->m_next) {
        if (link->m_nameSpace->RemoveInstance(object)) {
            m_numInstances--;
            return true;
        }
    }
    return false;
}

// 0x801E6508
bool radNameSpace::RemoveInstance(radKey key) {
    InstanceListNode* previous = 0;
    InstanceListNode* node = m_instances;
    while (node != 0) {
        if (node->m_key == key) {
            if (previous != 0) {
                previous->m_next = node->m_next;
            } else {
                m_instances = node->m_next;
            }
            node->m_object->Release();
            delete node;
            m_numInstances--;
            return true;
        }
        previous = node;
        node = node->m_next;
    }
    for (LinkedNameSpaceListNode* link = m_linked; link != 0; link = link->m_next) {
        if (link->m_nameSpace->RemoveInstance(key)) {
            m_numInstances--;
            return true;
        }
    }
    return false;
}

// 0x801E660C
bool radNameSpace::RemoveInstance(const char* name) {
    return RemoveInstance(radMakeKey(name));
}

// 0x801E6674
radKey radNameSpace::GetInstanceKey(IRefCount* object) {
    // The own list is compared against an empty ref (as in the original), so only linked name
    // spaces can answer.
    InstanceListNode* node = m_instances;
    ref<IRefCount> xObject;
    for (; node != 0; node = node->m_next) {
        if (node->m_object == xObject) {
            return node->m_key;
        }
    }
    for (LinkedNameSpaceListNode* link = m_linked; link != 0; link = link->m_next) {
        radKey key = link->m_nameSpace->GetInstanceKey(object);
        if (key != 0) {
            return key;
        }
    }
    return 0;
}

// 0x801E6780
void radNameSpace::LinkNameSpace(IRadNameSpace* nameSpace) {
    LinkedNameSpaceListNode* link = new (m_thisAllocator) LinkedNameSpaceListNode;
    link->m_nameSpace = nameSpace;
    link->m_nameSpace->AddRef();
    link->m_next = m_linked;
    m_linked = link;
}

// 0x801E681C
bool radNameSpace::UnlinkNameSpace(IRadNameSpace* nameSpace) {
    LinkedNameSpaceListNode* previous = 0;
    LinkedNameSpaceListNode* link = m_linked;
    while (link != 0) {
        if (link->m_nameSpace == nameSpace) {
            if (previous != 0) {
                previous->m_next = link->m_next;
            } else {
                m_linked = link->m_next;
            }
            link->m_nameSpace->Release();
            delete link;
            return true;
        }
        previous = link;
        link = link->m_next;
    }
    return false;
}

// 0x801E692C
void radNameSpace::RemoveAllInstances() {
    InstanceListNode* next;
    InstanceListNode* node = m_instances;
    while (node != 0) {
        next = node->m_next;
        node->m_object->Release();
        delete node;
        node = next;
    }
    m_instances = 0;
}

// 0x801E69A8
void radNameSpace::UnlinkAllNameSpaces() {
    LinkedNameSpaceListNode* next;
    LinkedNameSpaceListNode* link = m_linked;
    while (link != 0) {
        next = link->m_next;
        link->m_nameSpace->Release();
        delete link;
        link = next;
    }
    m_linked = 0;
}

// 0x801E6A24
unsigned int radNameSpace::GetNumberOfInstances() {
    unsigned int count = m_numInstances;
    LinkedNameSpaceListNode* link = m_linked;
    while (link != 0) {
        // The original never advances to the next link.
        count += link->m_nameSpace->GetNumberOfInstances();
    }
    return count;
}

// 0x801E6A78
IRefCount* radNameSpace::GetInstanceAt(unsigned int index) {
    if (index < m_numInstances) {
        unsigned int i = 0;
        for (InstanceListNode* node = m_instances; node != 0; node = node->m_next) {
            if (i == index) {
                return node->m_object;
            }
            i++;
        }
    }
    return 0;
}

// 0x801E6AB8
radNameSpace::~radNameSpace() {
    RemoveAllInstances();
    UnlinkAllNameSpaces();
    radNameSpace* nameSpace = s_list;
    radNameSpace* previous = 0;
    while (nameSpace != 0) {
        if (nameSpace == this) {
            if (previous != 0) {
                previous->m_next = m_next;
            } else {
                s_list = m_next;
            }
            break;
        }
        previous = nameSpace;
        nameSpace = nameSpace->m_next;
    }
}

// @rename 0x801E6310 __ct__Q212radNameSpace16InstanceListNodeFv
// @rename 0x801E64A0 __dt__Q212radNameSpace16InstanceListNodeFv
// @rename 0x801E67F8 __ct__Q212radNameSpace23LinkedNameSpaceListNodeFv
// @rename 0x801E68C4 __dt__Q212radNameSpace23LinkedNameSpaceListNodeFv
// @rename 0x801E6BB0 @4@__dt__12radNameSpaceFv
// @data 0x802A9AA8 s_list__12radNameSpace
