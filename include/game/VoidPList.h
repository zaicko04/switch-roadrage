#ifndef GAME_VOIDPLIST_H
#define GAME_VOIDPLIST_H
// Suppresses the remaining VoidPList stand-ins in other files.
#define GAME_VOIDPLIST_TODO

class PhCollisionList;

// Growable array of void* used throughout the physics library (vtable 0x8024DB24, size 0x14).
// Implemented in game/VoidPList.cpp (.text 0x8013F83C-0x8013FCD0).
class VoidPList {
public:
    VoidPList(int capacity);           // 0x8013F83C
    virtual ~VoidPList();              // 0x8013F894
    void Remove(void* p);              // 0x8013F8F4 (every occurrence)
    bool Contains(void* p);            // 0x8013F978
    void Add(void* p);                 // 0x8013F9B4
    void Grow();                       // 0x8013FA1C (doubles the capacity)
    void Reserve(int capacity);        // 0x8013FA44
    void Clear();                      // 0x8013FAC4
    void RemoveAt(int index);          // 0x8013FAD0
    void Set(int index, void* p);      // 0x8013FB14
    void Compact();                    // 0x8013FB24 (squeezes out null entries)
    void Append(VoidPList* other);     // 0x8013FB98

    int GetNum() { return m_count; }
    void*& Get(int i) { return m_data[i]; }

    bool m_locked;    // 0x4 set while a VoidPListLock is held
    int m_count;      // 0x8
    int m_capacity;   // 0xC
    void** m_data;    // 0x10
};

// Typed wrapper; each instantiation gets its own vtable/RTTI.
template <class T>
class TList : public VoidPList {
public:
    TList(int capacity) : VoidPList(capacity) {}
    virtual ~TList() {}
    T& Get(int i) { return (T&)m_data[i]; }
};

// Marks a list as locked for the lifetime of the object.
class VoidPListLock {
public:
    VoidPListLock(PhCollisionList* list); // 0x8013FC70
    ~VoidPListLock();               // 0x8013FC84
    VoidPList* m_list; // 0x0
};

#endif
