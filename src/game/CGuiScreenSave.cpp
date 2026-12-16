// The CGuiScreenSave TU: .text 0x800452D8-0x8004736C, .data 0x8020A360-0x8020A6D8.
// UNIT-NOTE: the provisional units CGuiScreenSave.cpp (0x800452D8-0x800472D0),
// CGuiScreenSave_2.cpp (0x800472D0-0x8004730C, this TU's __sinit) and CGuiScreenSave_3.cpp
// (0x8004730C-0x8004736C, the this-adjusting thunks of the callback interfaces) are this one TU;
// the other two files #include this one. The weak std::list<> members it uses were kept from the
#include "sdk/os.h" // OSResetSystem
// CGuiScreenLoad TU.
#include "game/CGuiScreenSave.h"

// TODO(header): sound wrapper (CSoundWrapper_2 unit); plays a front-end sound
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

// TODO(header): globals used here
extern "C" int lbl_802A13E0; // the front end's next mode/screen selector
struct CGuiSystemView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" CGuiSystemView lbl_8026A1E4;
extern "C" int strcmp(const char* a, const char* b);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" unsigned long strlen(const char* s);
// end TODO(header)

// TODO(header): CGuiSaveLoad members missing from the stand-in in game/CGuiScreenLoad.h
extern "C" void fn_8002D2B4(CGuiSaveLoad* self, std::list<CMemoryCardSlotInfo>* cards); // card list
extern "C" void fn_8002E130(CGuiSaveLoad* self, std::list<MemCardInfo>* files);         // save list
extern "C" void fn_8002E524(CGuiSaveLoad* self, const char* name);                 // name entry
extern "C" void fn_8002F820(CGuiSaveLoad* self, bool overwrite);                   // "saving"
// end TODO(header)

// TODO(header): memory card manager members missing from game/CGuiScreenLoad.h
extern "C" void fn_800C5104(CMemoryCardManagerView* self, MemCardInfo* info,
                            CMemoryCardFileListCallback* cb); // lists the files of a card
extern "C" bool fn_800C4E14(MemCardInfo* self, MemCardInfo* other); // same card
extern "C" bool fn_800C4E4C(MemCardInfo* self);                     // refers to a card
// end TODO(header)

// TODO(header): CMemoryCard::GetSaveFileName (game/CMemoryCard.h) is a non-static member: the
// caller loads m_card into r3 first.
// end TODO(header)
// TODO(header): CGameSettings::fn_80018A74/fn_80018A70/fn_800184B8 (game/CGameSettings.h declares
// them void): the target calls them on a stack object and writes their return value (the object
// itself) to the card. Declared here unmangled until the header returns const void*.
extern "C" void fn_80018A74(void* self);
extern "C" void* fn_80018A70(void* self);
extern "C" void* fn_800184B8(GameSettingsSave* self);
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector (radmath); unknown type whose constructor stores -1
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id; // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

enum {
    kSaveScreenId = 0x10,
    kNoState = 0x14,
    kMaxFiles = 127,
};

// TODO(header): MSL advance() (msl/iterator has no advance yet); see CGuiScreenLoad.cpp
struct __advance_input_tag {};
template <class InputIterator>
inline void __advance(InputIterator& i, int n, __advance_input_tag) {
    for (; n > 0; --n) {
        ++i;
    }
}
template <class InputIterator>
inline void advance(InputIterator& i, int n) {
    __advance(i, n, __advance_input_tag());
}
// end TODO(header)

// TODO(header): MemCardInfo (game/CGameSettings.h): the file name is a char array at 0x110,
// after the CMemoryCardSlotInfo part. Reached as an array member (not as computed pointer
// arithmetic) so that loops recompute its address like the original does.
#define INFO_NAME(info) ((char*)((info).m_pad + 0x110))
// end TODO(header)

// The name of the card slot of the current card ("Memory Card Slot A/B").
#define SLOT_NAME (GetSlotInfo().m_slot == 1 ? lbl_8027ADAC.GetString(0x80) : lbl_8027ADAC.GetString(0x81))

// 0x800452D8
CGuiScreenSave::CGuiScreenSave(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreen(screen, parent, kSaveScreenId) {
    Scrooby::Page* page = screen->GetPage("SaveLoad");
    m_saveLoad = new CGuiSaveLoad(this, page, this);
    m_card = &lbl_802778AC;
    m_manager = &lbl_8027AB68;
}

// 0x80045458
CGuiScreenSave::~CGuiScreenSave() {
    delete m_saveLoad;
}

// 0x80045544
void CGuiScreenSave::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 0:
        if (m_timer > 0) {
            m_timer -= param1;
            if (m_timer <= 0) {
                if (m_nextState != kNoState) {
                    m_state = m_nextState;
                    m_nextState = kNoState;
                    Update();
                } else {
                    m_timer = 1;
                }
            }
        }
        break;
    case 0x1:
        break;
    case 0x2:
        break;
    case 0x10:
        break;
    case 0x21:
        break;
    case 0x22:
        break;
    }
    if (m_saveLoad != 0 && CGuiWindow::m_state == 2) {
        m_saveLoad->HandleMessage(message, param1, param2);
    }
    CGuiScreen::HandleMessage(message, param1, param2);
}

// Whether the card can take the save (a new file needs a free slot and room); noCard is set
// when there is no usable card.
inline bool CheckCard(CGuiScreenSave* screen, bool* noCard) {
    bool ok = true;
    if (screen->m_newFile && !screen->m_card->GetStatus(noCard)) {
        ok = false;
    }
    return ok;
}

// 0x80045640
// NONMATCHING: the stack slot of noCard is 0x16(r1), the target's is 0x10(r1); code otherwise identical
void CGuiScreenSave::OnMemoryCardSelectCard(int result) {
    if (result != 0 && result != 3) {
        if (m_state == 0) {
            m_state = 2;
        } else if (m_state == 0x16) {
            m_state = 0x18;
        } else {
            GetSlotInfo().m_status = result;
            m_state = 0xF;
        }
    } else if (m_state == 0) {
        if (result == 3) {
            m_state = 2;
        } else {
            m_state = 1;
        }
    } else if (m_state == 0x16) {
        m_state = 0x17;
    } else if (m_state == 7) {
        if (result == 3) {
            m_state = 9;
        } else {
            bool noCard = false;
            bool ok = CheckCard(this, &noCard);
            if (noCard) {
                m_state = 0xE;
            } else if (ok) {
                m_overwrite = false;
                m_timer = 3000;
                m_state = 0xD;
            } else {
                m_state = 8;
            }
        }
    } else {
        m_state = 0xE;
    }
    Update();
}

// 0x800457A8
// NONMATCHING: frame 0x40 vs 0x48; the list stand-in (game/CGuiScreenLoad.h) is not the game's std::list, whose iterator temporaries take stack slots
void CGuiScreenSave::OnMemoryCardFileList(int result, std::list<MemCardInfo>& files) {
    if (result != 0) {
        if (m_state == 1) {
            m_state = 2;
        } else {
            m_state = 0xF;
        }
    } else if (m_state == 1) {
        bool found = false;
        for (std::list<MemCardInfo>::iterator it = files.begin(); it != files.end(); ++it) {
            if (strcmp(INFO_NAME(m_info), INFO_NAME(*it)) == 0) {
                found = true;
                break;
            }
        }
        if (found) {
            m_overwrite = true;
            m_timer = 3000;
            m_state = 0xD;
        } else {
            m_state = 2;
        }
    } else {
        return;
    }
    Update();
}

// 0x80045894
// NONMATCHING: frame 0x78 vs 0x98 from the two inlined list operator= (same as CGuiScreenLoad::OnMemoryCardAndFileList)
void CGuiScreenSave::OnMemoryCardAndFileList(int result, std::list<CMemoryCardSlotInfo>& cards,
                                             std::list<MemCardInfo>& files) {
    if (result != 0) {
        m_state = 0xE;
    } else if (m_state == 2) {
        m_cards = cards;
        m_files = files;
        m_state = 3;
    } else {
        return;
    }
    Update();
}

// 0x80045988
void CGuiScreenSave::OnMemoryCardFormat(int result) {
    if (result != 0) {
        m_state = 0x11;
    } else {
        m_overwrite = false;
        m_timer = 3000;
        m_state = 0xD;
    }
    Update();
}

// 0x800459D4
void CGuiScreenSave::OnMemoryCardSave(int result) {
    if (result != 0) {
        m_state = 0xE;
    } else if (m_state == 0xD) {
        m_nextState = 0x12;
        return;
    }
    Update();
}

// 0x80045A20
// NONMATCHING: list begin() is loaded before the advance() count is computed (target: after)
void CGuiScreenSave::OnSaveLoadSelect(CGuiSaveLoadMenu* menu, int selection, int message) {
    int state = m_state;
    switch (state) {
    case 2:
    case 3:
        if (message == 9) {
            if (state == 2) {
                m_manager->Cancel();
            }
            fn_8006F3C8(0);
            m_state = 4;
        } else if (message == 11) {
            if (m_cards.size() != 0) {
                if (menu->IsItemEnabled(selection)) {
                    if (m_state == 2) {
                        m_manager->Cancel();
                    }
                    std::list<CMemoryCardSlotInfo>::iterator it = m_cards.begin();
                    advance(it, selection);
                    GetSlotInfo() = *it;
                    m_state = 5;
                    fn_8006F3C8(0);
                } else {
                    fn_8006F3C8(6);
                    return;
                }
            } else {
                if (state == 2) {
                    m_manager->Cancel();
                }
                m_quiet = false;
                m_state = 2;
            }
        }
        break;
    case 5:
        if (message == 11 || message == 9) {
            fn_8006F3C8(0);
            bool hasRoom = m_cardFiles.size() < kMaxFiles;
            if (m_cardFiles.size() < kMaxFiles && selection == 0) {
                if (message == 11) {
                    m_state = 6;
                    m_newFile = true;
                } else {
                    return;
                }
            } else {
                std::list<MemCardInfo>::iterator it = m_cardFiles.begin();
                advance(it, selection - (hasRoom ? 1 : 0));
                m_info = *it;
                if (message == 11) {
                    m_state = 0xB;
                    m_newFile = false;
                } else if (message == 9 && (!hasRoom || selection != 0)) {
                    fn_8006F3C8(0);
                    m_state = 0x15;
                } else {
                    return;
                }
            }
        } else if (message == 8) {
            fn_8006F3C8(8);
            m_state = 2;
        } else {
            return;
        }
        break;
    case 4:
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                m_state = 0x13;
            } else {
                m_quiet = false;
                m_state = 2;
            }
        } else {
            return;
        }
        break;
    case 0xB:
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                m_overwrite = false;
                m_newFile = false;
                m_state = 7;
            } else {
                m_state = 5;
            }
        } else {
            return;
        }
        break;
    case 9:
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                m_state = 0xA;
            } else {
                m_quiet = false;
                m_state = 2;
            }
        } else {
            return;
        }
        break;
    case 0x15:
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                m_state = 0x16;
            } else {
                m_state = 5;
            }
        } else {
            return;
        }
        break;
    case 8:
    case 0xE:
    case 0xF:
        if (message == 11) {
            fn_8006F3C8(0);
            switch (selection) {
            case 0:
                m_state = 7;
                break;
            case 1:
                m_state = 2;
                break;
            case 2:
                OSResetSystem(1, 1, 1);
                break;
            }
        } else {
            return;
        }
        break;
    default:
        return;
    }
    Update();
}

// 0x80045E50
// NONMATCHING: the target keeps the iterator over m_cardFiles in memory (std::list iterator); ours is in registers
void CGuiScreenSave::OnSaveLoadUnk1(const char* name) {
    strcpy(INFO_NAME(m_info), name);
    bool found = false;
    for (std::list<MemCardInfo>::iterator it = m_cardFiles.begin(); it != m_cardFiles.end(); ++it) {
        if (strcmp(INFO_NAME(m_info), INFO_NAME(*it)) == 0) {
            found = true;
            break;
        }
    }
    if (found) {
        m_state = 0xB;
    } else {
        m_state = 7;
    }
    Update();
}

// 0x80045F08
void CGuiScreenSave::OnSaveLoadConfirm() {
    fn_8006F3C8(0);
    if (m_state == 0x12) {
        m_state = 0x13;
    } else if (m_state == 0x19) {
        m_state = 2;
    } else if (m_state == 0xE) {
        m_state = 2;
    } else if (m_state == 0x11) {
        m_state = 2;
    } else if (m_state == 0xF) {
        if (GetSlotInfo().m_status == 4) {
            m_state = 9;
        } else {
            m_state = 2;
        }
    } else {
        return;
    }
    Update();
}

// 0x80045FC4
void CGuiScreenSave::OnSaveLoadCardChanged(bool removed) {
    if (removed) {
        fn_8006F3C8(8);
        if (m_state == 0x18) {
            m_state = 0x16;
        } else {
            m_quiet = false;
            m_state = 7;
        }
    } else if (m_state == 0xE || m_state == 0x10) {
        fn_8006F3C8(0);
        m_state = 0x13;
    } else if (m_state == 0x18) {
        fn_8006F3C8(0);
        m_quiet = false;
        m_state = 2;
    } else {
        return;
    }
    Update();
}

// 0x80046080
void CGuiScreenSave::OnSaveLoadBack() {
    if (m_state == 6 || m_state == 5) {
        fn_8006F3C8(8);
        m_quiet = false;
        m_state = 2;
    } else {
        return;
    }
    Update();
}

// 0x800460E4
void CGuiScreenSave::OnSaveLoadRetry() {
    if (m_state == 3) {
        m_quiet = true;
        m_state = 2;
        Update();
    }
}

// 0x80046120
void CGuiScreenSave::Reset() {
    lbl_8026A1E4.m_unk28 = false;
    m_quiet = false;
    m_state = 0;
    m_timer = 0;
    m_nextState = kNoState;
    Update();
}

// 0x80046164
void CGuiScreenSave::Show() {
}

// 0x80046168
void CGuiScreenSave::Hide() {
    *(int*)lbl_80269DA4.m_pad2EC = 0;
}

// 0x8004617C
void CGuiScreenSave::OnMemoryCardDelete(int result) {
    if (result != 0) {
        m_state = 0x18;
    } else if (m_state == 0x17) {
        m_state = 0x19;
    }
    Update();
}

// 0x800461C4
// NONMATCHING: frame 0x1C8 vs 0x180 and the case 5 iterator lives in registers (target: memory, std::list);
// CMemoryCard::GetSaveFileName is declared static in game/CMemoryCard.h but the target passes m_card as this
void CGuiScreenSave::Update() {
    switch (m_state) {
    case 0:
        m_info = lbl_80269DA4.m_memCard;
        if (fn_800C4E4C(&m_info) && strlen(INFO_NAME(m_info)) != 0) {
            if (!m_quiet) {
                m_saveLoad->fn_800306F0(1);
            }
            m_newFile = false;
            m_manager->SelectCard(&m_info, this);
        } else {
            m_state = 2;
            Update();
        }
        break;
    case 1:
        if (!m_quiet) {
            m_saveLoad->fn_800306F0(1);
        }
        fn_800C5104(m_manager, &m_info, this);
        break;
    case 2:
        if (!m_quiet) {
            m_saveLoad->fn_800306F0(1);
        }
        m_manager->GetCardsAndFiles(this);
        break;
    case 3:
        fn_8002D2B4(m_saveLoad, &m_cards);
        break;
    case 4:
        m_saveLoad->SetTitle(lbl_8027ADAC.GetString(0x82), 2);
        m_saveLoad->ShowMessage(lbl_8027ADAC.GetString(0x38), "", "", 0, 1, 1, 0);
        m_saveLoad->fn_80031220();
        break;
    case 5:
        m_cardFiles.clear();
        for (std::list<MemCardInfo>::iterator it = m_files.begin(); it != m_files.end(); ++it) {
            if (fn_800C4E14(&*it, &m_info)) {
                m_cardFiles.insert(m_cardFiles.end(), *it);
            }
        }
        if (m_cardFiles.size() == 0) {
            m_state = 6;
            m_newFile = true;
            Update();
        } else {
            fn_8002E130(m_saveLoad, &m_cardFiles);
        }
        break;
    case 6:
        fn_8002E524(m_saveLoad, "GAME");
        break;
    case 11:
        m_saveLoad->SetTitle(INFO_NAME(m_info), 2);
        m_saveLoad->ShowMessage(lbl_8027ADAC.GetString(0x39), lbl_8027ADAC.GetString(0x3A), "",
                                0, 1, 0, 0);
        m_saveLoad->fn_80031220();
        break;
    case 7:
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        fn_8002F820(m_saveLoad, false);
        m_saveLoad->fn_80031220();
        m_manager->SelectCard(&m_info, this);
        break;
    case 9:
        m_saveLoad->SetTitle(SLOT_NAME, 1);
        m_saveLoad->ShowMessage(lbl_8027ADAC.GetString(0x29), lbl_8027ADAC.GetString(0x2A),
                                lbl_8027ADAC.GetString(0x2B), 1, 1, 0, 1);
        m_saveLoad->fn_80031220();
        break;
    case 10:
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        m_saveLoad->fn_80030074(1);
        m_saveLoad->fn_80031220();
        m_card->Format(this);
        break;
    case 8:
        if (!m_newFile) {
            m_saveLoad->SetTitle(SLOT_NAME, 2);
            m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x31), lbl_8027ADAC.GetString(0x32),
                                        lbl_8027ADAC.GetString(0x33), 1);
        } else {
            if (lbl_80269DA4.GetLanguage() == 3) {
                m_saveLoad->SetTitle(SLOT_NAME, 2);
            } else {
                m_saveLoad->SetTitle(SLOT_NAME, 1);
            }
            m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x2E), lbl_8027ADAC.GetString(0x2F),
                                        lbl_8027ADAC.GetString(0x30), 1);
        }
        m_saveLoad->fn_80031220();
        break;
    case 12: {
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        fn_8002F820(m_saveLoad, m_overwrite);
        m_saveLoad->fn_80031220();
        char flag;
        fn_80018A74(&flag);
        CMemoryCardBuffer* buffer = CMemoryCardBuffer::GetInstance();
        buffer->Write(fn_80018A70(&flag), 1);
        m_card->Save(CMemoryCard::GetSaveFileName(), this);
        break;
    }
    case 13: {
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        fn_8002F820(m_saveLoad, m_overwrite);
        m_saveLoad->fn_80031220();
        GameSettingsSave save;
        CGameSettings::fn_800187CC(&save);
        CMemoryCardBuffer* buffer = CMemoryCardBuffer::GetInstance();
        buffer->Write(fn_800184B8(&save), sizeof(GameSettingsSave));
        m_card->Save(INFO_NAME(m_info), this);
        break;
    }
    case 14:
        switch (GetSlotInfo().m_status) {
        case 8:
            if (!m_newFile) {
                m_saveLoad->SetTitle(SLOT_NAME, 2);
                m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x31),
                                            lbl_8027ADAC.GetString(0x32),
                                            lbl_8027ADAC.GetString(0x33), 1);
            } else {
                m_saveLoad->SetTitle(SLOT_NAME, 1);
                m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x2E),
                                            lbl_8027ADAC.GetString(0x2F),
                                            lbl_8027ADAC.GetString(0x30), 1);
            }
            m_saveLoad->fn_80031220();
            break;
        case 3:
        case 4:
            m_state = 9;
            Update();
            break;
        default:
            m_saveLoad->SetTitle(SLOT_NAME, 3);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x43), lbl_8027ADAC.GetString(0x44),
                                        lbl_8027ADAC.GetString(0x45), 1);
            m_saveLoad->fn_80031220();
            break;
        }
        break;
    case 16:
        m_saveLoad->SetTitle(SLOT_NAME, 1);
        m_saveLoad->ShowMessage0D84(lbl_8027ADAC.GetString(0x46), lbl_8027ADAC.GetString(0x47),
                                    lbl_8027ADAC.GetString(0x48), 1, 1);
        m_saveLoad->fn_80031220();
        break;
    case 17:
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x49), lbl_8027ADAC.GetString(0x4A),
                                    lbl_8027ADAC.GetString(0x4B), 1);
        m_saveLoad->fn_80031220();
        break;
    case 18:
        lbl_80269DA4.m_memCard = m_info;
        m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x4C), "", "", 1);
        break;
    case 19:
        m_parent->HandleMessage(0x1E, lbl_802A13E0, 0);
        break;
    case 21:
        m_saveLoad->SetTitle(INFO_NAME(m_info), 2);
        m_saveLoad->ShowMessage(lbl_8027ADAC.GetString(0x5B), lbl_8027ADAC.GetString(0x5C), "",
                                0, 1, 0, 0);
        m_saveLoad->fn_80031220();
        break;
    case 22:
        m_saveLoad->fn_80030440(1);
        m_manager->SelectCard(&m_info, this);
        break;
    case 23:
        m_saveLoad->fn_80030440(1);
        m_card->Delete(INFO_NAME(m_info), this);
        break;
    case 24:
        m_saveLoad->SetTitle(SLOT_NAME, 3);
        m_saveLoad->ShowMessage0D84(lbl_8027ADAC.GetString(0x64), lbl_8027ADAC.GetString(0x65),
                                    lbl_8027ADAC.GetString(0x66), 1, 1);
        m_saveLoad->fn_80031220();
        break;
    case 25:
        m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x77), "", "", 1);
        break;
    case 15:
        switch (GetSlotInfo().m_status) {
        case 8:
            if (!m_newFile) {
                m_saveLoad->SetTitle(SLOT_NAME, 2);
                m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x31),
                                            lbl_8027ADAC.GetString(0x32),
                                            lbl_8027ADAC.GetString(0x33), 1);
            } else {
                m_saveLoad->SetTitle(SLOT_NAME, 1);
                m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x2E),
                                            lbl_8027ADAC.GetString(0x2F),
                                            lbl_8027ADAC.GetString(0x30), 1);
            }
            m_saveLoad->fn_80031220();
            break;
        case 7:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x70), lbl_8027ADAC.GetString(0x71),
                                        lbl_8027ADAC.GetString(0x72), 1);
            GetSlotInfo().m_unk8 = true;
            break;
        case 4:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x67), lbl_8027ADAC.GetString(0x68),
                                        lbl_8027ADAC.GetString(0x69), 1);
            break;
        case 5:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x6A), lbl_8027ADAC.GetString(0x6B),
                                        lbl_8027ADAC.GetString(0x6C), 1);
            GetSlotInfo().m_unk8 = true;
            break;
        case 6:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x6D), lbl_8027ADAC.GetString(0x6E),
                                        lbl_8027ADAC.GetString(0x6F), 1);
            GetSlotInfo().m_unk8 = true;
            break;
        default:
            m_saveLoad->SetTitle(SLOT_NAME, 3);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x43), lbl_8027ADAC.GetString(0x44),
                                        lbl_8027ADAC.GetString(0x45), 1);
            GetSlotInfo().m_unk8 = true;
            break;
        }
        break;
    }
}

// @rename 0x800472D0 __sinit_CGuiScreenSave_cpp

// (merged from game/CGuiScreenSave_2.cpp)
// @rename 0x800472D0 __sinit_CGuiScreenSave_cpp
// (merged from game/CGuiScreenSave_3.cpp)
// @rename 0x8004730C @56@OnMemoryCardSave__14CGuiScreenSaveFi
// @rename 0x80047314 @60@OnMemoryCardSelectCard__14CGuiScreenSaveFi
// @rename 0x8004731C @64@OnMemoryCardFileList__14CGuiScreenSaveFiRQ23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>
// @rename 0x80047324 @68@OnMemoryCardAndFileList__14CGuiScreenSaveFiRQ23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>RQ23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>
// @rename 0x8004732C @72@OnMemoryCardFormat__14CGuiScreenSaveFi
// @rename 0x80047334 @76@OnMemoryCardDelete__14CGuiScreenSaveFi
// @rename 0x8004733C @80@OnSaveLoadRetry__14CGuiScreenSaveFv
// @rename 0x80047344 @80@OnSaveLoadBack__14CGuiScreenSaveFv
// @rename 0x8004734C @80@OnSaveLoadCardChanged__14CGuiScreenSaveFb
// @rename 0x80047354 @80@OnSaveLoadConfirm__14CGuiScreenSaveFv
// @rename 0x8004735C @80@OnSaveLoadUnk1__14CGuiScreenSaveFPCc
// @rename 0x80047364 @80@OnSaveLoadSelect__14CGuiScreenSaveFP16CGuiSaveLoadMenuii
