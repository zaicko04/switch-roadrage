#ifndef GAME_UNKFLAGS_H
#define GAME_UNKFLAGS_H

// A fixed-size bit array (no RTTI, real name unknown). Its TU is .text 0x80075560-0x800757E0
// (src/game/unk_800757A4.cpp). Used by CharacterDB and VehicleDB.
#define TODO_HEADER_UNKFLAGS

class UnkFlags {
public:
    UnkFlags(int count);
    ~UnkFlags();
    void Set(int bit);
    void Clear(int bit);
    bool IsSet(int bit);

    int m_count;          // 0x0
    unsigned int* m_bits; // 0x4
};

#endif
