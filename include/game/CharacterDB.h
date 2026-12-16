#ifndef GAME_CHARACTERDB_H
#define GAME_CHARACTERDB_H

// Bit array implemented in QueueItem.cpp (0x80075560-0x800757A4); see src/game/unk_8000A208.cpp.
struct UnkFlags;

// Per-character record (filled in from the character database script by the "char_*" console
// callbacks). Every field has a "has been set" bit in m_flags (12 bits); m_state is 2 once all
// of them are set.
// size 0x54
class CharacterDB {
public:
    CharacterDB();
    virtual ~CharacterDB();

    bool IsComplete();
    void Reset();
    bool SetID(int id);
    bool SetName(const char* name);
    const char* GetMesh(int i);
    bool SetMesh(int i, const char* name);
    const char* GetAnimSeq(int i);
    bool SetAnimSeq(int i, const char* name);
    int GetRidePref();
    bool SetRidePref(int pref);
    bool SetInfirm(bool infirm);
    bool GetDestination(int set, int i);
    bool SetDestination(int set, int i, bool on);
    bool SetDestinationsComplete(bool ok);
    bool SetRelationship(int i, bool on);
    bool SetRelationshipsComplete(bool ok);
    void Print();

    const char* GetAnimSeqRaw(int i);
    void MarkSet(int bit);
    void UpdateState();

    int m_id;                      // 0x04
    char* m_name;                  // 0x08
    bool m_isDriver;               // 0x0C
    bool m_isPassenger;            // 0x0D
    char* m_meshes[4];             // 0x10 driver, passenger hilod, lolod, sprite
    char* m_animSeqs[2];           // 0x20 driver, passenger
    int m_ridePref;                // 0x28
    UnkFlags* m_destinations[6];   // 0x2C 50 bits each
    UnkFlags* m_relationships;     // 0x44 34 bits (one per character)
    UnkFlags* m_flags;             // 0x48 12 "has been set" bits
    int m_state;                   // 0x4C 0 = reset, 1 = partly set, 2 = complete
    bool m_infirm;                 // 0x50
};

#endif
