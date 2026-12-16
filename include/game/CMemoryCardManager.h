#ifndef GAME_CMEMORYCARDMANAGER_H
#define GAME_CMEMORYCARDMANAGER_H

// The CMemoryCardManager TU (src/game/CMemoryCardManager.cpp): .text 0x800C4DC8-0x800C5960,
// .data 0x80217AE0-0x80217BA0 ("icon.tpl", the banner title, RTTI, vtables, the std::list
// error strings). The weak dtor's kept copy is 0x80019364 (PedestrianManager TU, where the
// global instance lbl_8027AB68 is defined).

#include "msl/list"

// The card / save file records. Other headers (game/CGuiSaveLoad.h) carry a copy of these
// under the same guard; this is the full version.
// NOTE: config/GSPP69/symbols.txt still has two sets of names for the std::list instances
// (list<CMemoryCardSlotInfo>/list<MemCardInfo> and list<CMemoryCardInfo>/list<CMemoryCardEntry>);
// they are the same two types.
#ifndef GAME_CMEMORYCARDINFO_TODO
#define GAME_CMEMORYCARDINFO_TODO
// A memory card / save game location. size 0x110
struct CMemoryCardInfo {
    CMemoryCardInfo() : m_id(-1), m_slot(-1), m_corrupt(false), m_unk9(false) {}
    CMemoryCardInfo(int id, int slot, const char* name); // 0x800C4DC8
    bool operator==(const CMemoryCardInfo& other) const; // 0x800C4E14 (id and slot)
    const char* GetName();                               // 0x800C4E44
    bool IsValid() const;                                // 0x800C4E4C

    int m_id;            // 0x0
    int m_slot;          // 0x4 (1 = slot A, 2 = slot B)
    bool m_corrupt;      // 0x8 (meaning guessed: the entry can't be picked)
    bool m_unk9;         // 0x9 set when CMemoryCard::GetStatus fails
    bool m_unkA;         // 0xA the card's CMemoryCard::m_hasSaveFile
    int m_unkC;          // 0xC the select result
    char m_name[0x100];  // 0x10
};

// A save file on a card. size 0x120
struct CMemoryCardEntry {
    CMemoryCardEntry();                                               // 0x800C4E74
    CMemoryCardEntry(const CMemoryCardInfo& info, const char* name); // 0x800C4EC4
    CMemoryCardEntry& operator=(const CMemoryCardEntry& other);      // 0x800C4F44

    CMemoryCardInfo m_info; // 0x0
    char m_name[13];        // 0x110
};
#endif

// TODO(header): CMemoryCardInitializationCallback (vtable 0x80217B5C: { RTTI, 0, pure slot })
#ifndef GAME_CMEMORYCARDINITIALIZATIONCALLBACK_DECLARED
#define GAME_CMEMORYCARDINITIALIZATIONCALLBACK_DECLARED
class CMemoryCardInitializationCallback {
public:
    virtual void OnMemoryCardInitialization(int result) = 0;
};
#endif
// end TODO(header)

class CMemoryCard;
class CMemoryCardSelectCardCallback;
class CMemoryCardFileListCallback;
class CMemoryCardAndFileListCallback;
class CMemoryCardCardListCallback;

// Front end to CMemoryCard for the load/save screens: walks the card slots (CMemoryCard's
// select-card callback comes back through OnMemoryCardInitialization, the single slot both
// callback interfaces share) and collects the cards and save files into lists.
// Global instance lbl_8027AB68. vtable 0x80217B4C, size 0x148
class CMemoryCardManager : public CMemoryCardInitializationCallback {
public:
    enum State {
        STATE_IDLE = 0,
        STATE_SELECT_CARD = 1,
        STATE_LIST_CARDS = 2,        // set by a dead-stripped function
        STATE_LIST_FILES = 3,
        STATE_LIST_ALL_FILES = 4,    // set by a dead-stripped function
        STATE_LIST_CARDS_AND_FILES = 5
    };

    CMemoryCardManager();
    virtual void OnMemoryCardInitialization(int result);
    virtual ~CMemoryCardManager() {}

    void SelectCard(CMemoryCardInfo* info, CMemoryCardSelectCardCallback* cb);
    void GetFileList(CMemoryCardInfo* info, CMemoryCardFileListCallback* cb);
    void GetCardsAndFiles(CMemoryCardAndFileListCallback* cb);
    void Cancel();
    void OnSelectCard(int result);
    void BuildFileList();
    CMemoryCardInfo GetCurrentCard();
    void Init();

    CMemoryCard* GetCard();
    void CheckInit() {
        if (!m_initialized) {
            Init();
        }
    }

    CMemoryCard* m_card;                                 // 0x4 &lbl_802778AC
    int m_state;                                         // 0x8 State
    std::list<CMemoryCardInfo> m_cards;                  // 0xC
    std::list<CMemoryCardEntry> m_files;                 // 0x18
    CMemoryCardInfo m_target;                            // 0x24 the card being looked for
    CMemoryCardCardListCallback* m_cardListCallback;     // 0x134
    CMemoryCardSelectCardCallback* m_selectCallback;     // 0x138
    CMemoryCardFileListCallback* m_fileListCallback;     // 0x13C
    CMemoryCardAndFileListCallback* m_cardsAndFilesCallback; // 0x140
    bool m_initialized;                                  // 0x144
};

#endif
