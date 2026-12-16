// The CharacterDB TU: .text 0x80009624-0x8000A244, .data 0x802034F0-0x80203614.
// Print() was compiled here but dead-stripped by the linker: its strings remain in .data.
#include "game/CharacterDB.h"

// TODO(header): MSL C library
extern "C" unsigned int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int printf(const char* format, ...);

// TODO(header): bit array class implemented in QueueItem.cpp (0x80075560-0x800757A4); same
// stand-in as src/game/VehicleDB.cpp
#ifndef TODO_HEADER_UNKFLAGS
#define TODO_HEADER_UNKFLAGS
extern "C" void* fn_80075560(void* self, int count);    // ctor
extern "C" void fn_80075694(void* self, short flags);   // dtor
extern "C" void fn_800756E8(void* self, int bit);       // set bit
extern "C" void fn_80075720(void* self, int bit);       // clear bit
extern "C" bool fn_80075760(void* self, int bit);       // test bit

struct UnkFlags {
#ifdef PORT
    UnkFlags(int count); // game/unk_800757A4.cpp
#else
    UnkFlags(int count) { fn_80075560(this, count); }
#endif
    int m_count;          // 0x0
    unsigned int* m_bits; // 0x4
};
#endif
// end TODO(header)

// TODO(header): rmt::Vector (radmath); same block as game/VehicleDB.h
#include "radmath/radmath.hpp"
// end TODO(header)

// Header-level statics seen in many game TUs (each TU's __sinit initialises its own copy).
struct CharacterDBHeaderStaticInt {
    CharacterDBHeaderStaticInt() : m_value(-1) {}
    int m_value;
};
static rmt::Vector s_charHeaderUp(0.0f, 1.0f, 0.0f);
static CharacterDBHeaderStaticInt s_charHeaderInt;
static rmt::Vector s_charHeaderVec1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_charHeaderVec2(0.0f, 0.0f, 0.0f);

inline void CharacterDB::UpdateState() {
    bool complete = true;
    for (int i = 0; i < 12; i++) {
        if (!fn_80075760(m_flags, i)) {
            complete = false;
            break;
        }
    }
    if (complete) {
        m_state = 2;
    } else {
        m_state = 1;
    }
}

inline void CharacterDB::MarkSet(int bit) {
    fn_800756E8(m_flags, bit);
    bool complete = true;
    for (int i = 0; i < 12; i++) {
        if (!fn_80075760(m_flags, i)) {
            complete = false;
            break;
        }
    }
    if (complete) {
        m_state = 2;
    } else {
        m_state = 1;
    }
}

inline const char* CharacterDB::GetAnimSeqRaw(int i) {
    if (m_animSeqs[i]) {
        return m_animSeqs[i];
    }
    return 0;
}

// 0x80009624
CharacterDB::CharacterDB() {
    int i;
    m_name = 0;
    m_infirm = false;
    for (i = 0; i < 4; i++) {
        m_meshes[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        m_animSeqs[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        m_destinations[i] = new UnkFlags(50);
        for (int j = 0; j < 50; j++) {
            fn_80075720(m_destinations[i], j);
        }
    }
    m_relationships = new UnkFlags(34);
    for (i = 0; i < 34; i++) {
        fn_80075720(m_relationships, i);
    }
    m_flags = new UnkFlags(12);
    Reset();
}

// 0x80009750
CharacterDB::~CharacterDB() {
    fn_80075694(m_relationships, 1);
    fn_80075694(m_flags, 1);
    delete m_name;
    for (int i = 0; i < 6; i++) {
        if (m_destinations[i]) {
            fn_80075694(m_destinations[i], 1);
        }
    }
    for (int i = 0; i < 4; i++) {
        if (m_meshes[i]) {
            delete[] m_meshes[i];
        }
    }
    for (int i = 0; i < 2; i++) {
        if (m_animSeqs[i]) {
            delete[] m_animSeqs[i];
        }
    }
}

// 0x80009854
bool CharacterDB::IsComplete() {
    if (m_state == 2) {
        return true;
    }
    return false;
}

// 0x80009870
void CharacterDB::Reset() {
    int i;
    m_id = -1;
    m_isDriver = false;
    m_isPassenger = false;
    for (i = 0; i < 4; i++) {
        if (m_meshes[i]) {
            delete[] m_meshes[i];
            m_meshes[i] = 0;
        }
    }
    for (i = 0; i < 2; i++) {
        if (m_animSeqs[i]) {
            delete[] m_animSeqs[i];
            m_animSeqs[i] = 0;
        }
    }
    for (i = 0; i < 12; i++) {
        fn_80075720(m_flags, i);
    }
    m_infirm = false;
    m_state = 0;
}

// 0x80009948
bool CharacterDB::SetID(int id) {
    m_id = id;
    MarkSet(0);
    return true;
}

// 0x800099E0
bool CharacterDB::SetName(const char* name) {
    m_name = new char[strlen(name) + 1];
    strcpy(m_name, name);
    MarkSet(1);
    return true;
}

// 0x80009A9C
const char* CharacterDB::GetMesh(int i) {
    switch (i) {
    case 0:
        return m_meshes[i];
    case 1:
    case 2:
    case 3:
        return m_meshes[i];
    }
    return 0;
}

// 0x80009ADC
bool CharacterDB::SetMesh(int i, const char* name) {
    switch (i) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (m_meshes[i]) {
            return false;
        }
        if (strcmp(name, "") != 0) {
            m_meshes[i] = new char[strlen(name) + 1];
            strcpy(m_meshes[i], name);
        }
        break;
    default:
        return false;
    }
    switch (i) {
    case 0:
        if (m_meshes[i] == 0) {
            m_isDriver = false;
        } else {
            m_isDriver = true;
        }
        fn_800756E8(m_flags, 2);
        break;
    case 1:
        if (m_meshes[1] && m_meshes[2] && m_meshes[3]) {
            m_isPassenger = true;
        }
        fn_800756E8(m_flags, 3);
        break;
    case 2:
        if (m_meshes[1] && m_meshes[2] && m_meshes[3]) {
            m_isPassenger = true;
        }
        fn_800756E8(m_flags, 4);
        break;
    case 3:
        if (m_meshes[1] && m_meshes[2] && m_meshes[3]) {
            m_isPassenger = true;
        }
        fn_800756E8(m_flags, 5);
        break;
    }
    UpdateState();
    return true;
}

// 0x80009CF0
// NONMATCHING: the original has an unreachable extra blr after each case's inner if/else
const char* CharacterDB::GetAnimSeq(int i) {
    switch (i) {
    case 0:
        if (m_isDriver) {
            return GetAnimSeqRaw(i);
        }
        return 0;
    case 1:
        if (m_isPassenger) {
            return GetAnimSeqRaw(i);
        }
        return 0;
    }
    return 0;
}

// 0x80009D78
bool CharacterDB::SetAnimSeq(int i, const char* name) {
    switch (i) {
    case 0:
    case 1:
        if (m_animSeqs[i]) {
            return false;
        }
        if (strcmp(name, "") != 0) {
            m_animSeqs[i] = new char[strlen(name) + 1];
            strcpy(m_animSeqs[i], name);
        }
        break;
    default:
        return false;
    }
    switch (i) {
    case 0:
        fn_800756E8(m_flags, 6);
        break;
    case 1:
        fn_800756E8(m_flags, 7);
        break;
    }
    UpdateState();
    return true;
}

// 0x80009EB8
int CharacterDB::GetRidePref() {
    return m_ridePref;
}

// 0x80009EC0
bool CharacterDB::SetRidePref(int pref) {
    m_ridePref = pref;
    MarkSet(8);
    return true;
}

// 0x80009F58
bool CharacterDB::SetInfirm(bool infirm) {
    m_infirm = infirm;
    MarkSet(11);
    return true;
}

// 0x80009FF0
bool CharacterDB::GetDestination(int set, int i) {
    return fn_80075760(m_destinations[set], i);
}

// 0x8000A020
bool CharacterDB::SetDestination(int set, int i, bool on) {
    if (on) {
        fn_800756E8(m_destinations[set], i);
    } else {
        fn_80075720(m_destinations[set], i);
    }
    return true;
}

// 0x8000A074
bool CharacterDB::SetDestinationsComplete(bool ok) {
    if (ok) {
        fn_800756E8(m_flags, 9);
    } else {
        fn_80075720(m_flags, 9);
    }
    UpdateState();
    return true;
}

// 0x8000A120
bool CharacterDB::SetRelationship(int i, bool on) {
    if (on) {
        fn_800756E8(m_relationships, i);
    } else {
        fn_80075720(m_relationships, i);
    }
    return true;
}

// 0x8000A15C
bool CharacterDB::SetRelationshipsComplete(bool ok) {
    if (ok) {
        fn_800756E8(m_flags, 10);
    } else {
        fn_80075720(m_flags, 10);
    }
    UpdateState();
    return true;
}

// Dead-stripped by the linker (no address); its strings are still in .data.
// @stripped
void CharacterDB::Print() {
    printf("Name : %s\n", m_name);
    if (m_isDriver) {
        if (GetAnimSeq(0) == 0) {
            printf("- is a driver (mesh name : %s, no animation sequencer defined)\n", m_meshes[0]);
        } else {
            printf("- is a driver (mesh name : %s, sequencer name : %s)\n", m_meshes[0], m_animSeqs[0]);
        }
    }
    if (m_isPassenger) {
        if (GetAnimSeq(1) == 0) {
            printf("- is a passenger (mesh name : %s %s %s, no animation sequencer defined)\n", m_meshes[1],
                   m_meshes[2], m_meshes[3]);
        } else {
            printf("- is a passenger (mesh name : %s %s %s, sequencer : %s)\n", m_meshes[1], m_meshes[2],
                   m_meshes[3], m_animSeqs[1]);
        }
    }
}

// @rename 0x8000A208 __sinit_CharacterDB_cpp
