// UNIT-NOTE: the CMemoryCardManager TU is .text 0x800C4DC8-0x800C5960, .data
// 0x80217AE0-0x80217BA0. The first 0x1C bytes of this provisional unit (0x800C4DAC-0x800C4DC8:
// four empty Task slots and GetName) are the weak tail of the DynamicEventTriggerMaker TU (see
// src/game/EventLocator_2.cpp); the last function (0x800C5960, the BlackMagicLoader ctor)
// starts the BlackMagicLoader TU (src/game/BlackMagicLoader.cpp).
#include "game/CMemoryCardManager.h"
#include "game/CMemoryCard.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strncpy(char* dst, const char* src, unsigned long n); // fn_80100E74


// TODO(header): the manager's client callbacks (implemented by the load/save screens)
class CMemoryCardFileListCallback {
public:
    virtual void OnMemoryCardFileList(int result, std::list<CMemoryCardEntry>& files) = 0;
};
class CMemoryCardAndFileListCallback {
public:
    virtual void OnMemoryCardAndFileList(int result, std::list<CMemoryCardInfo>& cards,
                                         std::list<CMemoryCardEntry>& files) = 0;
};
// The STATE_LIST_CARDS client (its setter was dead-stripped; real class name unknown).
class CMemoryCardCardListCallback {
public:
    virtual void OnMemoryCardCardList(int result, std::list<CMemoryCardInfo>& cards) = 0;
};
// end TODO(header)

// TODO(header): radcore memory card banner/icon interfaces (fn_801E3460 returns the banner
// manager, fn_801E346C creates a banner description)
class IRadMemcardIcon {
public:
    virtual void AddRef() = 0;                       // 0x8
    virtual void Release() = 0;                      // 0xC
    virtual void SetTitle(const char* title) = 0;    // 0x10
    virtual void vf14() = 0;
    virtual void SetIconFile(const char* name) = 0;  // 0x18
    virtual void vf1C() = 0;
    virtual void SetFormat(int format) = 0;          // 0x20
    virtual void vf24() = 0;
    virtual void SetUnk28(int value) = 0;            // 0x28
};
class IRadMemcardIconManager {
public:
    virtual void AddRef() = 0;                       // 0x8
    virtual void Release() = 0;                      // 0xC
    virtual void SetIcon(IRadMemcardIcon* icon) = 0; // 0x10
};
extern "C" IRadMemcardIconManager* fn_801E3460();
extern "C" void fn_801E346C(IRadMemcardIcon** icon, int allocator);
// end TODO(header)

inline CMemoryCard* CMemoryCardManager::GetCard() {
    CheckInit();
    return &lbl_802778AC;
}

// 0x800C4DC8
CMemoryCardInfo::CMemoryCardInfo(int id, int slot, const char* name) {
    m_id = id;
    m_slot = slot;
    m_corrupt = false;
    m_unk9 = false;
    strcpy(m_name, name);
}

// 0x800C4E14
bool CMemoryCardInfo::operator==(const CMemoryCardInfo& other) const {
    bool equal = false;
    if (m_id == other.m_id && m_slot == other.m_slot) {
        equal = true;
    }
    return equal;
}

// 0x800C4E44
const char* CMemoryCardInfo::GetName() {
    return m_name;
}

// 0x800C4E4C
bool CMemoryCardInfo::IsValid() const {
    if (m_id != -1 || m_slot != -1) {
        return true;
    }
    return false;
}

// 0x800C4E74
CMemoryCardEntry::CMemoryCardEntry() {
    strcpy(m_name, "");
}

// 0x800C4EC4
CMemoryCardEntry::CMemoryCardEntry(const CMemoryCardInfo& info, const char* name) {
    m_info = info;
    strncpy(m_name, name, 12);
    m_name[12] = 0;
}

// 0x800C4F44
CMemoryCardEntry& CMemoryCardEntry::operator=(const CMemoryCardEntry& other) {
    if (this != &other) {
        m_info = other.m_info;
        strcpy(m_name, other.m_name);
    }
    return *this;
}

// 0x800C4FA8
CMemoryCardManager::CMemoryCardManager() {
    m_card = &lbl_802778AC;
    m_state = STATE_IDLE;
    m_cardListCallback = 0;
    m_selectCallback = 0;
    m_fileListCallback = 0;
    m_initialized = false;
}

// 0x800C5040
void CMemoryCardManager::SelectCard(CMemoryCardInfo* info, CMemoryCardSelectCardCallback* cb) {
    CheckInit();
    if (m_state == STATE_IDLE) {
        m_state = STATE_SELECT_CARD;
        m_selectCallback = cb;
        m_target = *info;
        if (!m_card->SelectFirstCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            cb->OnMemoryCardSelectCard(12);
        }
    }
}

// 0x800C5104
void CMemoryCardManager::GetFileList(CMemoryCardInfo* info, CMemoryCardFileListCallback* cb) {
    CheckInit();
    if (m_state == STATE_IDLE) {
        m_files.clear();
        m_state = STATE_LIST_FILES;
        m_fileListCallback = cb;
        m_target = *info;
        if (!m_card->FindCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            cb->OnMemoryCardFileList(12, m_files);
        }
    }
}

// 0x800C51D4
void CMemoryCardManager::GetCardsAndFiles(CMemoryCardAndFileListCallback* cb) {
    CheckInit();
    if (m_state == STATE_IDLE) {
        m_cards.clear();
        m_files.clear();
        m_state = STATE_LIST_CARDS_AND_FILES;
        m_cardsAndFilesCallback = cb;
        if (!m_card->SelectFirstCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            cb->OnMemoryCardAndFileList(12, m_cards, m_files);
        }
    }
}

// 0x800C5280
void CMemoryCardManager::Cancel() {
    CheckInit();
    m_card->Reset();
    m_state = STATE_IDLE;
}

// 0x800C52CC
void CMemoryCardManager::OnSelectCard(int result) {
    switch (m_state) {
    case STATE_SELECT_CARD:
        if (GetCurrentCard() == m_target) {
            m_state = STATE_IDLE;
            m_selectCallback->OnMemoryCardSelectCard(result);
        } else if (!m_card->SelectNextCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            m_selectCallback->OnMemoryCardSelectCard(12);
        }
        break;
    case STATE_LIST_CARDS: {
        CMemoryCardInfo card = GetCurrentCard();
        bool noCard = false;
        if (!m_card->GetStatus(&noCard)) {
            card.m_unk9 = true;
        }
        if (result != 2) {
            card.m_unkC = result;
            m_cards.push_back(card);
        }
        if (!m_card->SelectNextCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            m_cardListCallback->OnMemoryCardCardList(0, m_cards);
        }
        break;
    }
    case STATE_LIST_FILES:
        if (GetCurrentCard() == m_target) {
            m_state = STATE_IDLE;
            BuildFileList();
            m_fileListCallback->OnMemoryCardFileList(result, m_files);
        } else if (!m_card->SelectNextCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            m_fileListCallback->OnMemoryCardFileList(12, m_files);
        }
        break;
    case STATE_LIST_ALL_FILES:
        BuildFileList();
        if (!m_card->SelectNextCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            m_fileListCallback->OnMemoryCardFileList(0, m_files);
        }
        break;
    case STATE_LIST_CARDS_AND_FILES: {
        CMemoryCardInfo card = GetCurrentCard();
        bool noCard = false;
        if (!m_card->GetStatus(&noCard)) {
            card.m_unk9 = true;
        }
        if (result != 2) {
            card.m_unkC = result;
            card.m_unkA = m_card->HasSaveFile();
            m_cards.push_back(card);
        }
        if (result == 0) {
            BuildFileList();
        }
        if (!m_card->SelectNextCard((CMemoryCardSelectCardCallback*)this)) {
            m_state = STATE_IDLE;
            m_cardsAndFilesCallback->OnMemoryCardAndFileList(0, m_cards, m_files);
        }
        break;
    }
    }
}

// 0x800C56B0
void CMemoryCardManager::OnMemoryCardInitialization(int result) {
    OnSelectCard(result);
}

// 0x800C56D0
// NONMATCHING: register allocation only: the target keeps &lbl_802778AC in r31 and this in r26
// (ours: this r27, the card r26, every other saved register shifted by one). GetCard()-> in the
// condition/body gives r31 = card but a second copy of &lbl_802778AC in r29.
void CMemoryCardManager::BuildFileList() {
    for (int i = 0; (CheckInit(), i < lbl_802778AC.GetNumFiles()); i++) {
        CheckInit();
        const char* name = lbl_802778AC.GetFileName(i);
        CMemoryCardEntry entry(GetCurrentCard(), name);
        m_files.push_back(entry);
    }
}

// 0x800C57E0
CMemoryCardInfo CMemoryCardManager::GetCurrentCard() {
    CheckInit();
    return CMemoryCardInfo(m_card->GetUnk1214(), m_card->GetChannel(), m_card->GetCardName());
}

// 0x800C5854
void CMemoryCardManager::Init() {
    IRadMemcardIconManager* manager = fn_801E3460();
    manager->AddRef();
    IRadMemcardIcon* icon = 0;
    fn_801E346C(&icon, 0);
    icon->SetTitle("The Simpsons TM Road Rage");
    icon->SetIconFile("icon.tpl");
    icon->SetFormat(2);
    icon->SetUnk28(0);
    manager->SetIcon(icon);
    icon->Release();
    manager->Release();
    m_initialized = true;
}
