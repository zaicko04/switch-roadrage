#ifndef GAME_CGAMESETTINGS_H
#define GAME_CGAMESETTINGS_H

// TODO(header): GlobalSoundCallback
// vtable: { slot 0 (pure) }; no destructor.
#ifndef GAME_GLOBALSOUNDCALLBACK_TODO_DECLARED
#define GAME_GLOBALSOUNDCALLBACK_TODO_DECLARED
class GlobalSoundCallback {
public:
    virtual void fn_slot0() = 0;
};
#endif
// end TODO(header)

// TODO(header): LevelSound (only what CGameSettings needs; slots 0x8/0xC look like IRefCount)
class LevelSound {
public:
    virtual void AddRef();
    virtual void Release();
};
// end TODO(header)

// TODO(header): CMemoryCardManager-area struct at CGameSettings+0x144 (size 0x120)
struct MemCardInfo {
    MemCardInfo();
    MemCardInfo& operator=(const MemCardInfo& other);
    unsigned char m_pad[0x120];
};
// end TODO(header)

// Layout of the save game block CGameSettings serialises (size 0x108).
struct GameSettingsSave {
    int m_unk0;               // 0x0
    char m_name[4];           // 0x4
    bool m_unlocked[17];      // 0x8
    int m_unk1C;              // 0x1C
    int m_unk20;              // 0x20
    int m_unk24;              // 0x24
    int m_thresholds[17];     // 0x28
    char m_hsNames[10][4];    // 0x6C
    int m_hsScores[10];       // 0x94
    int m_language;           // 0xBC
    int m_volume[3];          // 0xC0
    unsigned char m_unkCC;    // 0xCC
    int m_unkD0[12];          // 0xD0
    int m_unk100[2];          // 0x100
};

struct CGameSettingsPlayer {
    int m_unk0; // 0x0
};

struct CGameSettingsChar {
    bool m_unlocked; // 0x0
};

// size 0x2FC; the global instance is lbl_80269DA4.
class CGameSettings : public GlobalSoundCallback {
public:
    CGameSettings();
    virtual ~CGameSettings();

    void fn_80017634(bool keep);
    int fn_80017948(int index);
    int fn_80017968();
    int fn_80017970(int score);
    int fn_80017A38(int score);
    bool fn_80017A8C(unsigned int flag);
    unsigned int fn_80017AF4();
    int fn_80017AFC(unsigned int flag, int value);
    void fn_80017C6C(unsigned int flag, int value);
    int fn_80017DA8(unsigned int flag);
    void fn_80017EEC();
    void fn_80017F80(char names[][4], int* scores);
    void fn_80017FFC(char names[][4], int* scores);
    bool IsUnlocked(int index);
    void SetUnlocked(int index, bool unlocked);
    static int GetHoliday();
    void fn_800181A0();
    int fn_800181DC();
    int fn_8001825C();
    int GetVolume0();
    void SetVolume0(int v);
    int GetVolume1();
    void SetVolume1(int v);
    int GetVolume2();
    void SetVolume2(int v);
    unsigned char fn_80018308();
    void fn_80018340(unsigned char v);
    int fn_80018370(int index);
    void fn_80018380(int index, int v);
    int fn_800183D0();
    void fn_800183D8(int v);
    int fn_800183E0();
    void fn_800183E8();
    int fn_8001843C(int score);
    int GetLanguage();
    void fn_800184B8();
    static void fn_800184BC(GameSettingsSave* save);
    static void fn_800187CC(GameSettingsSave* save);
    void fn_80018A70();
    void fn_80018A74();
    virtual void fn_slot0();

    bool TestFlag(unsigned int flag) {
        if (m_flags & flag) {
            return true;
        }
        return false;
    }

    void ClearFlags() {
        m_flags = 0;
        for (int i = 0; i < sizeof(m_flagValues) / sizeof(m_flagValues[0]); i++) {
            m_flagValues[i] = -1;
        }
    }

    // 0x0 vptr
    int m_unk4;               // 0x4
    int m_unk8;               // 0x8
    int m_unkC;               // 0xC
    int m_unk10;              // 0x10
    int m_unk14;              // 0x14
    int m_unk18;              // 0x18
    int m_unk1C;              // 0x1C
    int m_unk20;              // 0x20
    int m_unk24;              // 0x24
    int m_thresholds[17];     // 0x28
    unsigned char m_pad6C[8]; // 0x6C
    char m_hsNames[10][4];    // 0x74
    int m_hsScores[10];       // 0x9C
    int m_unkC4;              // 0xC4
    int m_unkC8;              // 0xC8
    int m_unkCC;              // 0xCC
    unsigned char m_unkD0;    // 0xD0
    int m_unkD4;              // 0xD4
    int m_volume[3];          // 0xD8
    unsigned char m_unkE4;    // 0xE4
    CGameSettingsPlayer m_players[2]; // 0xE8
    int m_unkF0[12];          // 0xF0
    int m_unk120[2];          // 0x120
    char m_name[4];           // 0x128
    CGameSettingsChar m_chars[17]; // 0x12C
    int m_unk140;             // 0x140
    MemCardInfo m_memCard;    // 0x144
    LevelSound* m_sound;      // 0x264
    unsigned int m_flags;     // 0x268
    int m_flagValues[32];     // 0x26C
    unsigned char m_pad2EC[0x10]; // 0x2EC
};

extern "C" CGameSettings lbl_80269DA4;

int fn_80018A7C();
void fn_80018AF0(int value, char* out, bool dollar, char sep);
int fn_80018C18();

#endif
