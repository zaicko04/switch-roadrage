#ifndef GAME_ACCESSCOUNTER_H
#define GAME_ACCESSCOUNTER_H
#define GAME_ACCESSCOUNTER_TODO // the stand-ins in other files

// Intrusive reference count used by the physics library (vtable 0x8024D958, size 0x8).
// Release() deletes the object when the count drops to zero.
class AccessCounter {
public:
    AccessCounter();
    virtual ~AccessCounter();

    void AddRef() { m_count++; }
    void Release(); // 0x8013E7F8

    int m_count; // 0x4
};

#endif
