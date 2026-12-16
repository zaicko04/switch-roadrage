#ifndef RADCORE_RADNAMESPACE_H
#define RADCORE_RADNAMESPACE_H

// radcore name spaces: named (radKey) instances of ref-counted objects, with linked name spaces
// searched after the own list; every name space sits on a global list (radNameSpaceFind).
// Also the object factory (radFactory: create-by-type-name functions) and the bits of the type
// info system the script / name space code calls.
// TUs: src/radcore/radnamespace.cpp .text 0x801E5F70-0x801E6BB8,
// src/radcore/radfactory.cpp .text 0x801E6BB8-0x801E6EA4.
// game/GlobalSound.h still carries a TODO(header) copy of IRadNameSpace with placeholder slots;
// it should switch to this header (slot 0x20 takes a radKey, not a name).

#include "radcore/radobjectbtree.h" // radObject, radRefCount, ref<T>, radKey
#include "radcore/radtypeinfo.h" // radMakeKey, type info system (radTypeInfoSystemGet etc.)

class IRadNameSpace : public IRefCount {
public:
    virtual void SetName(const char* name) = 0;                        // 0x10
    virtual void SetKey(radKey key) = 0;                               // 0x14
    virtual radKey GetKey() = 0;                                       // 0x18
    virtual IRefCount* GetInstance(const char* name) = 0;              // 0x1C
    virtual IRefCount* GetInstance(radKey key) = 0;                    // 0x20
    virtual void AddInstance(const char* name, IRefCount* object) = 0; // 0x24
    virtual void AddInstance(radKey key, IRefCount* object) = 0;       // 0x28
    virtual bool RemoveInstance(const char* name) = 0;                 // 0x2C
    virtual bool RemoveInstance(radKey key) = 0;                       // 0x30
    virtual bool RemoveInstance(IRefCount* object) = 0;                // 0x34
    virtual void RemoveAllInstances() = 0;                             // 0x38
    virtual radKey GetInstanceKey(IRefCount* object) = 0;              // 0x3C
    virtual unsigned int GetNumberOfInstances() = 0;                   // 0x40 (with linked)
    virtual IRefCount* GetInstanceAt(unsigned int index) = 0;          // 0x44 (own list only)
    virtual void LinkNameSpace(IRadNameSpace* nameSpace) = 0;          // 0x48
    virtual bool UnlinkNameSpace(IRadNameSpace* nameSpace) = 0;        // 0x4C
    virtual void UnlinkAllNameSpaces() = 0;                            // 0x50
};

class radNameSpace : public IRadNameSpace, public radRefCount {
public:
    class InstanceListNode : public radObject {
    public:
        InstanceListNode() {}
        virtual ~InstanceListNode() {}

        radKey m_key;               // 0x8
        IRefCount* m_object;        // 0xC (holds a reference)
        InstanceListNode* m_next;   // 0x10
    };

    class LinkedNameSpaceListNode : public radObject {
    public:
        LinkedNameSpaceListNode() {}
        virtual ~LinkedNameSpaceListNode() {}

        IRadNameSpace* m_nameSpace;     // 0x8 (holds a reference)
        LinkedNameSpaceListNode* m_next; // 0xC
    };

    radNameSpace(radMemoryAllocator allocator);
    virtual ~radNameSpace();

    virtual void AddRef();
    virtual void Release();
    virtual void SetName(const char* name);
    virtual void SetKey(radKey key);
    virtual radKey GetKey();
    virtual IRefCount* GetInstance(const char* name);
    virtual IRefCount* GetInstance(radKey key);
    virtual void AddInstance(const char* name, IRefCount* object);
    virtual void AddInstance(radKey key, IRefCount* object);
    virtual bool RemoveInstance(const char* name);
    virtual bool RemoveInstance(radKey key);
    virtual bool RemoveInstance(IRefCount* object);
    virtual void RemoveAllInstances();
    virtual radKey GetInstanceKey(IRefCount* object);
    virtual unsigned int GetNumberOfInstances();
    virtual IRefCount* GetInstanceAt(unsigned int index);
    virtual void LinkNameSpace(IRadNameSpace* nameSpace);
    virtual bool UnlinkNameSpace(IRadNameSpace* nameSpace);
    virtual void UnlinkAllNameSpaces();

    radKey m_key;                         // 0x10
    unsigned int m_numInstances;          // 0x14
    InstanceListNode* m_instances;        // 0x18
    LinkedNameSpaceListNode* m_linked;    // 0x1C
    radNameSpace* m_next;                 // 0x20 (global list)

    static radNameSpace* s_list; // 0x802A9AA8
};

// Kept on their fn_ names: game/GlobalSound.cpp calls them that way.
extern "C" IRadNameSpace* fn_801E5F70(radMemoryAllocator allocator); // radNameSpaceCreate
extern "C" IRadNameSpace* fn_801E6028(const char* name);             // name space holding `name`

// Object factory (radfactory.cpp).
typedef IRefCount* (*radFactoryCreateFunction)(radMemoryAllocator allocator);
typedef void (*radFactoryCreateFunction2)(IRefCount** object, radMemoryAllocator allocator);

class radFactoryNode : public radObject {
public:
    radFactoryNode(radKey key, radFactoryCreateFunction create, radFactoryCreateFunction2 create2,
                   radFactoryNode* next)
        : m_key(key), m_create(create), m_create2(create2), m_next(next) {}
    virtual ~radFactoryNode() {}

    radKey m_key;                         // 0x8
    radFactoryCreateFunction m_create;    // 0xC
    radFactoryCreateFunction2 m_create2;  // 0x10
    radFactoryNode* m_next;               // 0x14
};

extern "C" {
void fn_801E6BB8(radMemoryAllocator allocator);                       // radFactoryInitialize
void fn_801E6BCC();                                                   // radFactoryTerminate
void fn_801E6CAC(const char* name, radFactoryCreateFunction create);  // radFactoryRegister(name)
void fn_801E6D08(radKey key, radFactoryCreateFunction create);        // radFactoryRegister(key)
void fn_801E6D9C(const char* name, IRefCount** object, radMemoryAllocator allocator); // create(name)
void fn_801E6DF8(radKey key, IRefCount** object, radMemoryAllocator allocator);       // create(key)
}

#endif
