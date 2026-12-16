// The TextBible TU: .text 0x800C9178-0x800C9730, .rodata 0x801FD420-0x801FE218, .data
// 0x8023A800-0x80241760 (approx.: the localised strings and the name tables), .sdata 0x802A3D00-,
// .sdata2 0x802AB108. No header statics, no __sinit.
// UNIT-NOTE: this TU is the tail of the provisional unit game/LanguageSelectControllerWatcher.cpp
// (0x800C9178-0x800C9730, the last game TU before the SDK); that unit's file #includes this one.
//
// The string tables themselves are game data (localised text) and are not reproduced here: the
// TU's .rodata (lbl_801FD420) and .data (lbl_8023A800) are declared as extern layouts so the code
// addresses them exactly as the original did (section start + offset).
#include "game/TextBible.h"
#include "game/CGameSettings.h"

// TODO(data): the TU's .rodata: the header-level flag constants, then the UI text tables
// (149 entries per language) and the names of destinations 0-27, all `const char* const`.
struct TextBibleRodata {
    unsigned int m_unkFlags[8];             // 0x0 (header-level constants, see CGameSettings)
    const char* m_textEnglish[149];         // 0x20
    const char* m_textFrench[149];          // 0x274
    const char* m_textGerman[149];          // 0x4C8
    const char* m_textItalian[149];         // 0x71C
    const char* m_textSpanish[149];         // 0x970
    const char* m_destinationsEnglish[28];  // 0xBC4
    const char* m_destinationsGerman[28];   // 0xC34
    const char* m_destinationsFrench[28];   // 0xCA4
    const char* m_destinationsItalian[28];  // 0xD14
    const char* m_destinationsSpanish[28];  // 0xD84
};
extern "C" const TextBibleRodata lbl_801FD420;

// TODO(data): the TU's .data: the strings, interleaved with the (non-const) name tables of the
// ids 100-139, 200-213, 300-321, 400-449 and 500-511 (id % 100 indexes them).
struct TextBibleData {
    char m_pad0[0x46D0]; // strings
    const char* m_names100English[40]; // 0x46D0
    char m_pad4770[0x264]; // strings
    const char* m_names100German[40]; // 0x49D4
    char m_pad4A74[0x1CC]; // strings
    const char* m_names100French[40]; // 0x4C40
    char m_pad4CE0[0x244]; // strings
    const char* m_names100Italian[40]; // 0x4F24
    char m_pad4FC4[0x1B4]; // strings
    const char* m_names100Spanish[40]; // 0x5178
    char m_pad5218[0x9C]; // strings
    const char* m_names200English[14]; // 0x52B4
    char m_pad52EC[0x98]; // strings
    const char* m_names200German[14]; // 0x5384
    char m_pad53BC[0x80]; // strings
    const char* m_names200French[14]; // 0x543C
    char m_pad5474[0x9C]; // strings
    const char* m_names200Italian[14]; // 0x5510
    char m_pad5548[0x94]; // strings
    const char* m_names200Spanish[14]; // 0x55DC
    char m_pad5614[0x100]; // strings
    const char* m_names300English[22]; // 0x5714
    char m_pad576C[0x12C]; // strings
    const char* m_names300German[22]; // 0x5898
    char m_pad58F0[0xD0]; // strings
    const char* m_names300French[22]; // 0x59C0
    char m_pad5A18[0x118]; // strings
    const char* m_names300Italian[22]; // 0x5B30
    char m_pad5B88[0x104]; // strings
    const char* m_names300Spanish[22]; // 0x5C8C
    char m_pad5CE4[0x278]; // strings
    const char* m_names400English[50]; // 0x5F5C
    char m_pad6024[0x2C8]; // strings
    const char* m_names400German[50]; // 0x62EC
    char m_pad63B4[0x20C]; // strings
    const char* m_names400French[50]; // 0x65C0
    char m_pad6688[0x230]; // strings
    const char* m_names400Spanish[50]; // 0x68B8
    char m_pad6980[0x2A0]; // strings
    const char* m_names400Italian[50]; // 0x6C20
    char m_pad6CE8[0x4C]; // strings
    const char* m_names500English[12]; // 0x6D34
    char m_pad6D64[0x64]; // strings
    const char* m_names500German[12]; // 0x6DC8
    char m_pad6DF8[0x54]; // strings
    const char* m_names500French[12]; // 0x6E4C
    char m_pad6E7C[0x50]; // strings
    const char* m_names500Italian[12]; // 0x6ECC
    char m_pad6EFC[0x34]; // strings
    const char* m_names500Spanish[12]; // 0x6F30
};
extern "C" TextBibleData lbl_8023A800;
// end TODO(data)

// The name returned for an unknown id (dtk mislabels it __RTTI__11Destination).
// @data 0x802AB108 s_unknown
struct TextBibleEntry {
    const char* name; // 0x0
    int id;           // 0x4
};
static const TextBibleEntry s_unknown = { "Destination", 0 };

// 0x800C9178
TextBible::TextBible() {}

// 0x800C917C
TextBible::~TextBible() {}

// 0x800C91BC
void TextBible::fn_800C91BC() {}

// 0x800C91C0
const char* TextBible::GetString(int id) {
    const TextBibleRodata* rodata = &lbl_801FD420;
    if (id >= 148) {
        id = 148;
    }
    switch (lbl_80269DA4.GetLanguage()) {
    case 2:
        return rodata->m_textFrench[id];
    case 3:
        return rodata->m_textGerman[id];
    case 4:
        return rodata->m_textItalian[id];
    case 5:
        return rodata->m_textSpanish[id];
    case 6:
    default:
        return rodata->m_textEnglish[id];
    }
}

// 0x800C9288
const char* TextBible::GetDestinationName(int id) {
    TextBibleData* data = &lbl_8023A800;
    const TextBibleRodata* rodata = &lbl_801FD420;
    if (id < 0) {
        return s_unknown.name;
    }
    if (id < 100) {
        if ((unsigned int)id >= 28) {
            return s_unknown.name;
        }
        switch (lbl_80269DA4.GetLanguage()) {
        case 2:
            return rodata->m_destinationsFrench[id];
        case 3:
            return rodata->m_destinationsGerman[id];
        case 4:
            return rodata->m_destinationsItalian[id];
        case 5:
            return rodata->m_destinationsSpanish[id];
        case 6:
        default:
            return rodata->m_destinationsEnglish[id];
        }
    }
    if (id < 200) {
        int index = id % 100;
        if ((unsigned int)index >= 40) {
            return s_unknown.name;
        }
        switch (lbl_80269DA4.GetLanguage()) {
        case 2:
            return data->m_names100French[index];
        case 3:
            return data->m_names100German[index];
        case 4:
            return data->m_names100Italian[index];
        case 5:
            return data->m_names100Spanish[index];
        case 6:
        default:
            return data->m_names100English[index];
        }
    }
    if (id < 300) {
        int index = id % 200;
        if ((unsigned int)index >= 14) {
            return s_unknown.name;
        }
        switch (lbl_80269DA4.GetLanguage()) {
        case 2:
            return data->m_names200French[index];
        case 3:
            return data->m_names200German[index];
        case 4:
            return data->m_names200Italian[index];
        case 5:
            return data->m_names200Spanish[index];
        case 6:
        default:
            return data->m_names200English[index];
        }
    }
    if (id < 400) {
        int index = id % 300;
        if ((unsigned int)index >= 22) {
            return s_unknown.name;
        }
        switch (lbl_80269DA4.GetLanguage()) {
        case 2:
            return data->m_names300French[index];
        case 3:
            return data->m_names300German[index];
        case 4:
            return data->m_names300Italian[index];
        case 5:
            return data->m_names300Spanish[index];
        case 6:
        default:
            return data->m_names300English[index];
        }
    }
    if (id < 500) {
        int index = id % 400;
        if ((unsigned int)index >= 50) {
            return s_unknown.name;
        }
        switch (lbl_80269DA4.GetLanguage()) {
        case 2:
            return data->m_names400French[index];
        case 3:
            return data->m_names400German[index];
        case 4:
            return data->m_names400Italian[index];
        case 5:
            return data->m_names400Spanish[index];
        case 6:
        default:
            return data->m_names400English[index];
        }
    }
    int index = id % 500;
        if ((unsigned int)index >= 12) {
            return s_unknown.name;
        }
        switch (lbl_80269DA4.GetLanguage()) {
        case 2:
            return data->m_names500French[index];
        case 3:
            return data->m_names500German[index];
        case 4:
            return data->m_names500Italian[index];
        case 5:
            return data->m_names500Spanish[index];
        case 6:
        default:
            return data->m_names500English[index];
        }
}
