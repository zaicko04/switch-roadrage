// The DBLoader "char_*" console-callback TU: .text 0x8000A244-0x8000A880 (its __sinit is
// unk_8000A844.cpp, which includes this file). No .data; .sbss 0x802A8C58 (header static int)
// and 0x802A8C5C (s_destinationsRead).
// The callbacks are registered by DBLoader::fn_8000AA5C (src/game/DBLoader.cpp); the console's
// argument signature is in the comment above each one.
#include "game/CharacterDB.h"

// TODO(header): MSL C library
extern "C" unsigned int strlen(const char* s);

// TODO(header): rmt::Vector (radmath); same block as game/VehicleDB.h
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): DBLoader (game/DBLoader.h carries a CharacterDB stand-in that conflicts with
// game/CharacterDB.h, so only the members used here are declared)
class DBLoader {
public:
    CharacterDB* GetCharacterDBPtr(int pos);       // 0x8000B52C
    void SetCurrentCharacterDBPosition(int pos);   // 0x8000B580
    int GetCurrentCharacterDBPosition() { return m_currentCharacter; }

    unsigned char m_pad0[0x124];
    int m_currentCharacter; // 0x124
};
extern "C" DBLoader lbl_8026A5A4;
// end TODO(header)

// Header-level statics seen in many game TUs (each TU's __sinit initialises its own copy).
struct CharConsoleHeaderStaticInt {
    CharConsoleHeaderStaticInt() : m_value(-1) {}
    int m_value;
};
static rmt::Vector s_charConsoleHeaderUp(0.0f, 1.0f, 0.0f);
static CharConsoleHeaderStaticInt s_charConsoleHeaderInt;
static rmt::Vector s_charConsoleHeaderVec1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_charConsoleHeaderVec2(0.0f, 0.0f, 0.0f);

// Accessors for the current character record. The single-call callbacks and the two loop
// callbacks need differently shaped inlines to get the original stack frames (each nested inline
// level adds 8 bytes), so the original probably had more than one such helper.
static inline CharacterDB* GetCurrentCharacterDB() {
    DBLoader* loader = &lbl_8026A5A4;
    return loader->GetCharacterDBPtr(loader->GetCurrentCharacterDBPosition());
}
static inline CharacterDB* GetCurrentCharacterDB2() {
    int pos = lbl_8026A5A4.GetCurrentCharacterDBPosition();
    return lbl_8026A5A4.GetCharacterDBPtr(pos);
}

static inline int GetCurrentCharacterPos() {
    DBLoader* loader = &lbl_8026A5A4;
    return loader->GetCurrentCharacterDBPosition();
}

// Which of the six destination sets of the current character have been read.
static bool s_destinationsRead[6];

// 0x8000A244
// char_begin "i"
void fn_8000A244(int) {
    for (int i = 0; i < 6; i++) {
        s_destinationsRead[i] = false;
    }
}

// 0x8000A268
// char_end "i"
void fn_8000A268(int) {
}

// 0x8000A26C
// char_id "i"
void fn_8000A26C(int id) {
    lbl_8026A5A4.SetCurrentCharacterDBPosition(id);
    GetCurrentCharacterDB()->SetID(id);
}

// 0x8000A2C4
// char_infirm "i"
void fn_8000A2C4(int infirm) {
    GetCurrentCharacterDB()->SetInfirm(infirm ? true : false);
}

// 0x8000A314
// char_name "s"
void fn_8000A314(const char* name) {
    GetCurrentCharacterDB()->SetName(name);
}

// 0x8000A358
// char_mesh_driver "s"
void fn_8000A358(const char* name) {
    GetCurrentCharacterDB()->SetMesh(0, name);
}

// 0x8000A3A0
// char_mesh_passenger_hilod "s"
void fn_8000A3A0(const char* name) {
    GetCurrentCharacterDB()->SetMesh(1, name);
}

// 0x8000A3E8
// char_mesh_passenger_lolod "s"
void fn_8000A3E8(const char* name) {
    GetCurrentCharacterDB()->SetMesh(2, name);
}

// 0x8000A430
// char_mesh_passenger_sprite "s"
void fn_8000A430(const char* name) {
    GetCurrentCharacterDB()->SetMesh(3, name);
}

// 0x8000A478
// char_animseq_driver "s"
void fn_8000A478(const char* name) {
    GetCurrentCharacterDB()->SetAnimSeq(0, name);
}

// 0x8000A4C0
// char_animseq_passenger "s"
void fn_8000A4C0(const char* name) {
    GetCurrentCharacterDB()->SetAnimSeq(1, name);
}

// 0x8000A508
// char_ridepref "i"
void fn_8000A508(int value) {
    int pref;
    switch (value) {
    case 0:
        pref = 0;
        break;
    case 1:
        pref = 1;
        break;
    case 2:
    default:
        pref = 2;
        break;
    }
    GetCurrentCharacterDB()->SetRidePref(pref);
}

// 0x8000A574
// char_destinations "is"
void fn_8000A574(int set, const char* bits) {
    if (set < 0 || set > 6) {
        return;
    }
    bool* read = &s_destinationsRead[set];
    if (*read) {
        return;
    }
    if (strlen(bits) != 50) {
        return;
    }
    bool ok = true;
    for (int i = 0; i < 50; i++) {
        switch (bits[i]) {
        case '0':
            GetCurrentCharacterDB2()->SetDestination(set, i, false);
            break;
        case '1':
            GetCurrentCharacterDB2()->SetDestination(set, i, true);
            break;
        default:
            ok = false;
            break;
        }
    }
    if (ok) {
        *read = true;
        bool all = true;
        for (int i = 0; i < 6; i++) {
            if (!s_destinationsRead[i]) {
                all = false;
                break;
            }
        }
        if (all) {
            GetCurrentCharacterDB()->SetDestinationsComplete(ok);
            fn_8000A244(0);
        }
    }
}

// 0x8000A730
// char_relationships "s"
void fn_8000A730(const char* bits) {
    if (strlen(bits) != 34) {
        return;
    }
    bool ok = true;
    for (int i = 0; i < 34; i++) {
        switch (bits[i]) {
        case '0':
            GetCurrentCharacterDB2()->SetRelationship(i, false);
            break;
        case '1':
            GetCurrentCharacterDB2()->SetRelationship(i, true);
            break;
        case 'X':
        case 'x':
            if (i != GetCurrentCharacterPos()) {
                ok = false;
            }
            GetCurrentCharacterDB2()->SetRelationship(i, false);
            break;
        default:
            ok = false;
            break;
        }
    }
    GetCurrentCharacterDB2()->SetRelationshipsComplete(ok);
}

// (the __sinit, checked via unk_8000A844.cpp)
// 0x8000A844
