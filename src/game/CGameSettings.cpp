// The CGameSettings TU: .text 0x8001757C-0x80018C60 (.data from 0x80205B60, .sdata from
// 0x802A06A0, .rodata 0x801FC678).
// UNIT-NOTE: the first 0x98 bytes of this provisional unit (0x800174E4-0x8001757C: the weak
// IRenderable dtor and three std::swap<> instantiations used by the MSL deque code) are the
// weak tail of the GameLoopInfo TU (see GameLoopInfo_2.cpp), not part of this TU.
#ifdef PORT
#include "port/platform.h"
#include <stdlib.h>
#endif
#include "game/CGameSettings.h"

// TODO(header): MSL C library
extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b); // R27
extern "C" char* fn_80100E48(char* dst, const char* src);  // strcat
extern "C" int sprintf(char* dst, const char* fmt, ...);
extern "C" void fn_80101ED4(void* t);                       // time
struct tm {
    int tm_sec;   // 0x0
    int tm_min;   // 0x4
    int tm_hour;  // 0x8
    int tm_mday;  // 0xC
    int tm_mon;   // 0x10
    int tm_year;  // 0x14
    int tm_wday;  // 0x18
    int tm_yday;  // 0x1C
    int tm_isdst; // 0x20
};
// end TODO(header)

// TODO(header): Dolphin OS
struct OSCalendarTime {
    int sec;  // 0x0
    int min;  // 0x4
    int hour; // 0x8
    int mday; // 0xC
    int mon;  // 0x10
    int year; // 0x14
    int wday; // 0x18
    int yday; // 0x1C
    int msec; // 0x20
    int usec; // 0x24
};
extern "C" long long OSGetTime();
extern "C" void fn_800D24D4(long long ticks, OSCalendarTime* td); // OSTicksToCalendarTime
extern "C" unsigned char fn_800D0F08();                          // language
// end TODO(header)

// Other units (not named yet)
extern "C" void fn_80065210(LevelSound** out, GlobalSoundCallback* cb, int unk);
extern "C" void fn_80064EA8(LevelSound* sound);
extern "C" unsigned char fn_800652EC(LevelSound* sound);
extern "C" void fn_80065330(LevelSound* sound, unsigned char v);
extern "C" unsigned int fn_801E389C();
extern "C" bool fn_800C7874(void* self);
extern "C" void fn_800C787C(void* self);
extern "C" void** fn_801402F0();
extern "C" void* fn_8014315C(void* self);
extern unsigned char lbl_8027ACC0[];

unsigned int lbl_802A8D0C;
unsigned int lbl_802A8D10;

// @data 0x801FC678 lbl_801FC678
// @data 0x80205BA0 __vt__19GlobalSoundCallback
static const unsigned int lbl_801FC678[8] = {
    0x1, 0x4, 0x20, 0x40, 0x800, 0x1000, 0x2000, 0x4000,
};

// 0x8001757C
CGameSettings::CGameSettings() {}

// 0x800175C8
CGameSettings::~CGameSettings() {
    m_sound->Release();
}

// 0x80017634
void CGameSettings::fn_80017634(bool keep) {
    int i;
    if (!keep) {
        m_unk4 = 0;
        m_unk8 = 5000;
        m_unk10 = 26;
        m_unk14 = 26;
        m_unk18 = 0;
        strcpy(m_hsNames[0], "KUL");
        m_hsScores[0] = 10000;
        strcpy(m_hsNames[1], "DAR");
        m_hsScores[1] = 9000;
        strcpy(m_hsNames[2], "TBJ");
        m_hsScores[2] = 8000;
        strcpy(m_hsNames[3], "PRD");
        m_hsScores[3] = 7000;
        strcpy(m_hsNames[4], "DJE");
        m_hsScores[4] = 6500;
        strcpy(m_hsNames[5], "JVC");
        m_hsScores[5] = 6000;
        strcpy(m_hsNames[6], "DCL");
        m_hsScores[6] = 5500;
        strcpy(m_hsNames[7], "RND");
        m_hsScores[7] = 5000;
        strcpy(m_hsNames[8], "DME");
        m_hsScores[8] = 4500;
        strcpy(m_hsNames[9], "EJH");
        m_hsScores[9] = 4000;
        m_unkD0 = 0;
        m_unkD4 = 0;
        m_players[0].m_unk0 = 0;
        m_players[1].m_unk0 = 0;
        for (i = 0; i < 12; i++) {
            m_unkF0[i] = 0;
        }
        fn_80065210(&m_sound, this, 0);
        SetVolume0(8);
        SetVolume1(7);
        SetVolume2(9);
        m_unkE4 = 1;
    }
    m_unkC = 0;
    m_unkC4 = 0;
    m_unkC8 = 0;
    m_unk1C = 0;
    m_unk20 = 0;
    m_unk24 = 0;
    m_name[0] = 0;
    m_name[1] = 0;
    m_name[2] = 0;
    m_name[3] = 0;
    memset(m_chars, 0, 17);
    memset(m_chars, 1, 5);
    m_unk140 = 1;
    m_unkCC = 0;
    m_thresholds[0] = 1000;
    m_thresholds[1] = 10000;
    m_thresholds[2] = 30000;
    m_thresholds[3] = 50000;
    m_thresholds[4] = 75000;
    m_thresholds[5] = 100000;
    m_thresholds[6] = 125000;
    m_thresholds[7] = 150000;
    m_thresholds[8] = 200000;
    m_thresholds[9] = 250000;
    m_thresholds[10] = 300000;
    m_thresholds[11] = 400000;
    m_thresholds[12] = 500000;
    m_thresholds[13] = 600000;
    m_thresholds[14] = 700000;
    m_thresholds[15] = 800000;
    m_thresholds[16] = 900000;
    ClearFlags();
    fn_800181A0();
}

// 0x80017948
int CGameSettings::fn_80017948(int index) {
    if (index < 2) {
        return m_unk120[index];
    }
    return -1;
}

// 0x80017968
int CGameSettings::fn_80017968() {
    return m_unk24;
}

// 0x80017970
int CGameSettings::fn_80017970(int score) {
    int from = fn_8001843C(m_unk24);
    int to = fn_8001843C(score);
    if (from == to) {
        return 0;
    }
    if (to - from == 1) {
        return 1;
    }
    m_thresholds[from + 1] = score + 1;
    for (int i = from + 2; i < 17; i++) {
        if (m_thresholds[i - 1] >= m_thresholds[i]) {
            m_thresholds[i] = m_thresholds[i - 1] + 1;
        }
    }
    return 1;
}

// 0x80017A38
int CGameSettings::fn_80017A38(int score) {
    int level = lbl_80269DA4.fn_8001843C(score);
    if (level >= 17) {
        return 1000000;
    }
    return lbl_80269DA4.m_thresholds[level];
}

// 0x80017A8C
bool CGameSettings::fn_80017A8C(unsigned int flag) {
#ifdef PORT
    // RoadRage-NX R23: PORT_UNLOCK_ALL=1 (env.txt) answers the game's own "everything unlocked"
    // flag (0x40000000: every character, location and mission selectable) for testing, without
    // writing it to the save. The save keeps the progress actually earned.
    if (flag == 0x40000000) {
        static int all = -1;
        if (all < 0) {
            const char* e = getenv("PORT_UNLOCK_ALL");
            all = e && e[0] == '1';
            if (all) {
                port_log("[R23] PORT_UNLOCK_ALL: every character, location and mission unlocked");
            }
        }
        if (all) {
            return true;
        }
    }
#endif
    if (flag == 0x4000000 || flag == 0x40000000) {
        bool set = (flag & m_flags) || (m_flags & 0x80000000);
        if (set) {
            return true;
        }
        return false;
    }
    if (flag & m_flags) {
        return true;
    }
    return false;
}

// 0x80017AF4
unsigned int CGameSettings::fn_80017AF4() {
    return m_flags;
}

// 0x80017AFC
int CGameSettings::fn_80017AFC(unsigned int flag, int value) {
    if (flag & (flag - 1)) {
        m_flags |= flag;
        return 1;
    }
    bool found = false;
    for (int i = 0; i < 8; i++) {
        if (flag == lbl_801FC678[i]) {
            found = true;
            break;
        }
    }
    if (found) {
        if (fn_80017DA8(flag) == -1 || value == fn_80017DA8(flag)) {
            m_flags |= flag;
            fn_80017C6C(flag, value);
            return 1;
        }
        return 0;
    }
    m_flags |= flag;
    return 1;
}

// 0x80017C6C
void CGameSettings::fn_80017C6C(unsigned int flag, int value) {
    if (flag & (flag - 1)) {
        return;
    }
    int index;
    switch (flag) {
    case 0x1: index = 0; break;
    case 0x2: index = 1; break;
    case 0x4: index = 2; break;
    case 0x8: index = 3; break;
    case 0x10: index = 4; break;
    case 0x20: index = 5; break;
    case 0x40: index = 6; break;
    case 0x80: index = 7; break;
    case 0x100: index = 8; break;
    case 0x200: index = 9; break;
    case 0x400: index = 10; break;
    case 0x800: index = 11; break;
    case 0x1000: index = 12; break;
    case 0x2000: index = 13; break;
    default: index = 0; break;
    }
    m_flagValues[index] = value;
}

// 0x80017DA8
int CGameSettings::fn_80017DA8(unsigned int flag) {
    if (!(flag & (flag - 1))) {
        int index;
        switch (flag) {
        case 0x1: index = 0; break;
        case 0x2: index = 1; break;
        case 0x4: index = 2; break;
        case 0x8: index = 3; break;
        case 0x10: index = 4; break;
        case 0x20: index = 5; break;
        case 0x40: index = 6; break;
        case 0x80: index = 7; break;
        case 0x100: index = 8; break;
        case 0x200: index = 9; break;
        case 0x400: index = 10; break;
        case 0x800: index = 11; break;
        case 0x1000: index = 12; break;
        case 0x2000: index = 13; break;
        default: index = 0; break;
        }
        return m_flagValues[index];
    }
    return -1;
}

// 0x80017EEC
void CGameSettings::fn_80017EEC() {
    m_flags &= 0xF4000000;
    for (int i = 0; i < 32; i++) {
        m_flagValues[i] = -1;
    }
}

// 0x80017F80
void CGameSettings::fn_80017F80(char names[][4], int* scores) {
    for (int i = 0; i < 10; i++) {
        strcpy(names[i], m_hsNames[i]);
        scores[i] = m_hsScores[i];
    }
}

// 0x80017FFC
void CGameSettings::fn_80017FFC(char names[][4], int* scores) {
    for (int i = 0; i < 10; i++) {
        strcpy(m_hsNames[i], names[i]);
        m_hsScores[i] = scores[i];
    }
}

// 0x80018078
bool CGameSettings::IsUnlocked(int index) {
    if (index < 17) {
        return m_chars[index].m_unlocked;
    }
    return GetHoliday() != 26;
}

// 0x800180B8
void CGameSettings::SetUnlocked(int index, bool unlocked) {
    if (index < 17) {
        m_chars[index].m_unlocked = unlocked;
    }
}

// 0x800180CC
// NONMATCHING: store of tm_mon is scheduled one instruction early; struct tm/OSCalendarTime shapes tried in several forms
int CGameSettings::GetHoliday() {
    int t;
    fn_80101ED4(&t);
    tm lt;
    OSCalendarTime ct;
    fn_800D24D4(OSGetTime(), &ct);
    lt.tm_mon = ct.mon;
    lt.tm_mday = ct.mday;
    lt.tm_wday = ct.wday;
    tm& now = lt;
    int month = now.tm_mon;
    if (month == 9 && now.tm_mday == 31) {
        return 17;
    }
    if (month == 10 && now.tm_wday == 4 && now.tm_mday >= 22 && now.tm_mday <= 28) {
        return 18;
    }
    if (month == 11 && now.tm_mday == 25) {
        return 19;
    }
    if (month == 0 && now.tm_mday == 1) {
        return 20;
    }
    return 26;
}

// 0x800181A0
void CGameSettings::fn_800181A0() {
    m_memCard = MemCardInfo();
}

// 0x800181DC
int CGameSettings::fn_800181DC() {
    int count = 0;
    for (int i = 0; i < 17; i++) {
        if (IsUnlocked(i)) {
            count++;
        }
    }
    return count;
}

// 0x8001825C
int CGameSettings::fn_8001825C() {
    if (m_unk4 == 4) {
        return 2;
    }
    return 1;
}

// 0x80018278
int CGameSettings::GetVolume0() {
    return m_volume[0];
}

// 0x80018280
void CGameSettings::SetVolume0(int v) {
    m_volume[0] = v;
    fn_80064EA8(m_sound);
}

// 0x800182A8
int CGameSettings::GetVolume1() {
    return m_volume[1];
}

// 0x800182B0
void CGameSettings::SetVolume1(int v) {
    m_volume[1] = v;
    fn_80064EA8(m_sound);
}

// 0x800182D8
int CGameSettings::GetVolume2() {
    return m_volume[2];
}

// 0x800182E0
void CGameSettings::SetVolume2(int v) {
    m_volume[2] = v;
    fn_80064EA8(m_sound);
}

// 0x80018308
unsigned char CGameSettings::fn_80018308() {
    m_unkE4 = fn_800652EC(m_sound);
    return m_unkE4;
}

// 0x80018340
void CGameSettings::fn_80018340(unsigned char v) {
    m_unkE4 = v;
    fn_80065330(m_sound, m_unkE4);
}

// 0x80018370
int CGameSettings::fn_80018370(int index) {
    return m_players[index].m_unk0;
}

// 0x80018380
void CGameSettings::fn_80018380(int index, int v) {
    if (TestFlag(0x10)) {
        return;
    }
    switch (v) {
    case 0:
    case 1:
    case 3:
        m_players[index].m_unk0 = v;
        break;
    }
}

// 0x800183D0
int CGameSettings::fn_800183D0() {
    return m_unkC4;
}

// 0x800183D8
void CGameSettings::fn_800183D8(int v) {
    m_unkC4 = v;
}

// 0x800183E0
int CGameSettings::fn_800183E0() {
    return m_unkC8;
}

// 0x800183E8
void CGameSettings::fn_800183E8() {
    if (lbl_80269DA4.m_flags != 0) {
        return;
    }
    m_unkC4++;
    if (m_unkC4 > 10) {
        m_unkC4 = 10;
    }
    if (m_unkC4 > m_unkC8) {
        m_unkC8 = m_unkC4;
    }
    m_unkCC = 0;
}

// 0x8001843C
int CGameSettings::fn_8001843C(int score) {
    for (int i = 0; i < 17; i++) {
        if (m_thresholds[i] > score) {
            return i;
        }
    }
    return 17;
}

// 0x80018470
int CGameSettings::GetLanguage() {
#ifdef PORT
    // R27: PORT_LANGUAGE=es|it|fr|de|en (env.txt). The PAL disc has the menus (art/gui/sfe*.rcf, ...) and
    // the texts of all five; the original picks only German or French from the GameCube's language
    // setting. The game's own numbering: 0 English, 2 German, 3 French, 4 Spanish, 5 Italian
    // (CGuiSystem 'e','g','f','s','i'; the TextBible tables English, German, French, Spanish, Italian).
    static int s_portLang = -2;
    if (s_portLang == -2) {
        const char* e = getenv("PORT_LANGUAGE");
        s_portLang = -1;
        if (e && *e) {
            s_portLang = !strcmp(e, "es") ? 4 : !strcmp(e, "it") ? 5 : !strcmp(e, "fr") ? 3 : !strcmp(e, "de") ? 2 : 0;
            port_log("[R27] PORT_LANGUAGE=%s: game language %d", e, s_portLang);
        }
    }
    if (s_portLang >= 0) {
        return s_portLang;
    }
#endif
    unsigned char lang = fn_800D0F08();
    if (lang == 1) {
        return 2;
    }
    if (lang == 2) {
        return 3;
    }
    return 0;
}

// 0x800184B8
void CGameSettings::fn_800184B8() {}

// 0x800184BC
// NONMATCHING: frame 0x40 vs 0x60 and the unlocked loop emits stbx instead of add+stb 0x12c; the original probably used more inlines
void CGameSettings::fn_800184BC(GameSettingsSave* save) {
    CGameSettings* gs = &lbl_80269DA4;
    gs->m_unk24 = save->m_unk0;
    strcpy(gs->m_name, save->m_name);
    for (int i = 0; i < 17; i++) {
        gs->SetUnlocked(i, save->m_unlocked[i]);
    }
    lbl_80269DA4.m_unk140 = save->m_unk1C;
    lbl_80269DA4.m_unkC4 = save->m_unk20;
    lbl_80269DA4.m_unkC8 = save->m_unk20;
    lbl_80269DA4.m_unkC = save->m_unk24;
    for (int i = 0; i < 17; i++) {
        lbl_80269DA4.m_thresholds[i] = save->m_thresholds[i];
    }
    lbl_80269DA4.fn_80017FFC(save->m_hsNames, save->m_hsScores);
    lbl_80269DA4.SetVolume0(save->m_volume[0]);
    lbl_80269DA4.SetVolume1(save->m_volume[1]);
    lbl_80269DA4.SetVolume2(save->m_volume[2]);
    lbl_80269DA4.fn_80018340(save->m_unkCC);
    for (int i = 0; i < 12; i++) {
        lbl_80269DA4.m_unkF0[i] = save->m_unkD0[i];
    }
    for (int i = 0; i < 2; i++) {
        lbl_80269DA4.fn_80018380(i, save->m_unk100[i]);
    }
}

// 0x800187CC
// NONMATCHING: frame 0x48 vs 0x60 and the unlocked loop emits lbzx instead of add+lbz 0x12c (same cause as fn_800184BC)
void CGameSettings::fn_800187CC(GameSettingsSave* save) {
    CGameSettings* gs = &lbl_80269DA4;
    save->m_unk0 = gs->m_unk24;
    strcpy(save->m_name, gs->m_name);
    for (int i = 0; i < 17; i++) {
        save->m_unlocked[i] = gs->IsUnlocked(i);
    }
    save->m_unk1C = lbl_80269DA4.m_unk140;
    save->m_unk20 = lbl_80269DA4.m_unkC8;
    save->m_unk24 = lbl_80269DA4.m_unkC;
    for (int i = 0; i < 17; i++) {
        save->m_thresholds[i] = lbl_80269DA4.m_thresholds[i];
    }
    lbl_80269DA4.fn_80017F80(save->m_hsNames, save->m_hsScores);
    save->m_language = lbl_80269DA4.GetLanguage();
    save->m_volume[0] = lbl_80269DA4.GetVolume0();
    save->m_volume[1] = lbl_80269DA4.GetVolume1();
    save->m_volume[2] = lbl_80269DA4.GetVolume2();
    save->m_unkCC = lbl_80269DA4.fn_80018308();
    for (int i = 0; i < 12; i++) {
        save->m_unkD0[i] = lbl_80269DA4.m_unkF0[i];
    }
    for (int i = 0; i < 2; i++) {
        save->m_unk100[i] = lbl_80269DA4.fn_80018370(i);
    }
}

// 0x80018A70
void CGameSettings::fn_80018A70() {}

// 0x80018A74
void CGameSettings::fn_80018A74() {}

// 0x80018A78
void CGameSettings::fn_slot0() {}

// 0x80018A7C
int fn_80018A7C() {
    unsigned int now = fn_801E389C();
    if (fn_800C7874(lbl_8027ACC0)) {
        fn_800C787C(lbl_8027ACC0);
        lbl_802A8D0C += now - lbl_802A8D10;
    }
    lbl_802A8D10 = now;
    return now - lbl_802A8D0C;
}

// 0x80018AF0
#pragma dont_inline on
void fn_80018AF0(int value, char* out, bool dollar, char sep) {
    if (lbl_80269DA4.GetLanguage() == 3) {
        sep = ' ';
    }
    strcpy(out, "");
    if (dollar) {
        fn_80100E48(out, "$");
    }
    char buf[256];
    sprintf(buf, "%d", value);
    int group = strlen(buf) % 3;
    int len = strlen(out);
    for (unsigned int i = 0; i < strlen(buf); i++) {
        if (group == 0) {
            group = 3;
        }
        out[len++] = buf[i];
        out[len] = 0;
        if (--group == 0 && i < strlen(buf) - 1) {
            out[len++] = sep;
            out[len] = 0;
        }
    }
}

#pragma dont_inline reset

// 0x80018C18
int fn_80018C18() {
    if (fn_8014315C(*fn_801402F0())) {
        return *(int*)((char*)fn_8014315C(*fn_801402F0()) + 0x18);
    }
    return 0;
}
