// The CGuiScreenLoad TU: .text 0x8003B100-0x8003D6E0, .data 0x80209478-0x802097E8.
// UNIT-NOTE: the provisional units CGuiScreenLoad.cpp (0x8003B100-0x8003CCA4),
// CGuiScreenLoad_2.cpp (0x8003CCA4-0x8003CCE0, this TU's __sinit) and CGuiScreenLoad_3.cpp
// (0x8003CCE0-0x8003D6E0: the this-adjusting thunks of the callback interfaces, then the weak
// std::list<> template instances and the inline OnSaveLoadUnk1) are this one TU; the other two files
// #include this one.
#include "sdk/os.h" // OSResetSystem
#include "game/CGuiScreenLoad.h"

// TODO(header): sound wrapper (CSoundWrapper_2 unit); plays a front-end sound
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

// TODO(header): globals used here
extern "C" bool lbl_802A8E94; // set when a game has already been loaded (meaning guessed)
struct CGuiSystemView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" CGuiSystemView lbl_8026A1E4;
// end TODO(header)

// TODO(header): the save block's out-of-line accessor of its data, 0x800184B8
struct LoadedSettingsSave : public GameSettingsSave {
    void* GetData(); // returns this
};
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
    kLoadScreenId = 0x11,
    kNoState = 0x1A,
};

// TODO(header): MSL advance() (msl/iterator has no advance yet); the tag-dispatching inline
// matters: its tag temporary is part of the caller's frame.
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

// 0x8003B100
CGuiScreenLoad::CGuiScreenLoad(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreen(screen, parent, kLoadScreenId) {
    Scrooby::Page* page = screen->GetPage("SaveLoad");
    m_saveLoad = new CGuiSaveLoad(this, page, this);
    m_card = &lbl_802778AC;
    m_manager = &lbl_8027AB68;
}

// 0x8003B274
CGuiScreenLoad::~CGuiScreenLoad() {
    delete m_saveLoad;
}

// 0x8003B350
void CGuiScreenLoad::HandleMessage(int message, unsigned int param1, unsigned int param2) {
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
    }
    if (m_saveLoad != 0 && CGuiWindow::m_state == 2) {
        m_saveLoad->HandleMessage(message, param1, param2);
    }
    CGuiScreen::HandleMessage(message, param1, param2);
}

// 0x8003B42C
void CGuiScreenLoad::OnSaveLoadSelect(CGuiSaveLoadMenu* menu, int selection, int message) {
    int state = m_state;
    if (state == 2 || state == 1) {
        if (m_files.size() == 0 && m_cards.size() == 0) {
            if (message == 11) {
                if (state == 1) {
                    m_manager->Cancel();
                }
                if (lbl_802A8E94) {
                    fn_8006F3C8(0);
                    m_saveLoad->fn_8002D1B8(0, 0);
                    m_state = 6;
                } else {
                    fn_8006F3C8(0);
                    m_saveLoad->fn_8002D1B8(0, 0);
                    lbl_80269DA4.fn_80017634(true);
                    m_state = 0x19;
                }
            } else {
                if (state == 1) {
                    m_manager->Cancel();
                }
                m_unk1A8 = false;
                m_state = 1;
            }
        } else if (selection == 0) {
            if (message == 11) {
                if (state == 1) {
                    m_manager->Cancel();
                }
                fn_8006F3C8(0);
                if (lbl_802A8E94) {
                    m_saveLoad->fn_8002D1B8(0, 0);
                    m_state = 6;
                } else {
                    m_saveLoad->fn_8002D1B8(0, 0);
                    lbl_80269DA4.fn_80017634(true);
                    m_state = 0x19;
                }
            } else {
                return;
            }
        } else {
            if (!menu->IsItemEnabled(selection)) {
                fn_8006F3C8(6);
                return;
            }
            if (!menu->IsItemEnabled(1)) {
                selection--;
            }
            if (m_state == 1) {
                m_manager->Cancel();
            }
            std::list<MemCardInfo>::iterator it = m_files.begin();
            advance(it, selection - 1);
            m_info = *it;
            if (message == 11) {
                fn_8006F3C8(0);
                m_saveLoad->fn_8002D1B8(0, 0);
                m_state = 4;
            } else if (message == 9) {
                fn_8006F3C8(0);
                m_state = 9;
            }
        }
    } else if (state == 9) {
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                m_state = 10;
            } else {
                m_state = 2;
            }
        } else {
            return;
        }
    } else if (state == 0x15) {
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                m_state = 0x16;
            } else {
                m_state = 1;
            }
        } else {
            return;
        }
    } else if (state == 5) {
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                m_timer = 3000;
                m_state = 8;
            } else {
                m_state = 2;
            }
        } else {
            return;
        }
    } else if (state == 6) {
        if (message == 11) {
            fn_8006F3C8(0);
            if (selection == 0) {
                lbl_80269DA4.fn_80017634(true);
                m_state = 0x19;
            } else {
                m_state = 2;
            }
        } else {
            return;
        }
    } else if (state == 0xF) {
        if (message == 11) {
            switch (selection) {
            case 0:
                m_slotAChecked = false;
                m_slotBChecked = false;
                m_state = 1;
                break;
            case 1:
                m_state = 1;
                break;
            case 2:
                OSResetSystem(1, 1, 1);
                break;
            }
        }
    } else if (state == 0xD) {
        if (message == 11) {
            switch (selection) {
            case 0:
                m_slotAChecked = false;
                m_slotBChecked = false;
                m_state = 1;
                break;
            case 1:
                m_state = 1;
                break;
            case 2:
                OSResetSystem(1, 1, 1);
                break;
            }
        } else {
            return;
        }
    }
    Update();
}

// 0x8003B8B8
void CGuiScreenLoad::OnSaveLoadConfirm() {
    int state = m_state;
    if (state == 0x13) {
        fn_8006F3C8(0);
        m_state = 0x19;
    } else if (state == 0x14) {
        fn_8006F3C8(0);
        m_unk1A8 = false;
        m_state = 1;
    } else if (state == 0xE) {
        fn_8006F3C8(0);
        m_state = 0x15;
    } else if (state == 0xD) {
        fn_8006F3C8(0);
        if (GetSlotInfo().m_status == 4) {
            m_state = 0x15;
        } else {
            m_state = 1;
        }
    } else if (state == 0x11) {
        fn_8006F3C8(0);
        m_state = 10;
    } else if (state == 0x18) {
        fn_8006F3C8(0);
        m_state = 1;
    } else {
        return;
    }
    Update();
}

// 0x8003B9B8
void CGuiScreenLoad::OnSaveLoadCardChanged(bool removed) {
    if (removed) {
        fn_8006F3C8(8);
        m_unk1A8 = false;
        m_state = 1;
    } else if (m_state == 0xC || m_state == 0x10) {
        fn_8006F3C8(0);
        m_state = 0x19;
    } else {
        return;
    }
    Update();
}

// 0x8003BA38
void CGuiScreenLoad::OnSaveLoadBack() {
    if (lbl_802A8E94) {
        if (m_state == 1) {
            m_manager->Cancel();
        }
        if (m_state == 2 || m_state == 1) {
            fn_8006F3C8(8);
            m_parent->HandleMessage(0x1E, 0xF, 0);
        }
    }
}

// 0x8003BABC
void CGuiScreenLoad::OnSaveLoadRetry() {
    if (m_state == 2) {
        m_unk1A8 = true;
        m_state = 1;
        Update();
    }
}

// 0x8003BAF4
void CGuiScreenLoad::OnMemoryCardFormat(int result) {
    if (result != 0) {
        m_state = 0x18;
    } else {
        m_state = 1;
        if (GetSlotInfo().m_slot == 1) {
            m_slotAChecked = false;
        } else {
            m_slotBChecked = false;
        }
    }
    Update();
}

// 0x8003BB50
void CGuiScreenLoad::OnMemoryCardSelectCard(int result) {
    int state = m_state;
    if (state == 0x16) {
        m_state = 0x17;
    } else if (result != 0) {
        if (state == 10) {
            m_state = 0x12;
        } else if (state == 0x16) {
            m_state = 0x18;
        } else {
            m_state = 0xD;
        }
    } else if (state == 4) {
        if (lbl_802A8E94) {
            m_state = 5;
        } else {
            m_timer = 3000;
            m_state = 8;
        }
    } else if (state == 10) {
        m_state = 0xB;
    }
    Update();
}

// 0x8003BC08
// NONMATCHING: frame 0xC0 vs 0xD8; the temporaries of the two inlined list operator= calls sit
// lower in the target's frame (code is otherwise identical)
void CGuiScreenLoad::OnMemoryCardAndFileList(int result, std::list<CMemoryCardSlotInfo>& cards,
                                             std::list<MemCardInfo>& files) {
    if (result != 0) {
        m_state = 0xC;
    } else if (m_state == 1) {
        if (cards.size() != m_cards.size()) {
            m_slotAChecked = false;
            m_slotBChecked = false;
        }
        m_allUnformatted = true;
        for (std::list<CMemoryCardSlotInfo>::iterator it = cards.begin(); m_state == 1 && it != cards.end();
             ++it) {
            m_allUnformatted = m_allUnformatted & it->m_unformatted;
            CMemoryCardSlotInfo& info = *it;
            if (!m_slotAChecked && info.m_slot == 1) {
                GetSlotInfo() = info;
                m_slotAChecked = true;
                if (info.m_status != 0 || info.m_unformatted) {
                    m_state = 0xD;
                }
            } else if (!m_slotBChecked && info.m_slot == 2) {
                GetSlotInfo() = info;
                m_slotBChecked = true;
                if (info.m_status != 0 || info.m_unformatted) {
                    m_state = 0xD;
                }
            }
        }
        if (cards.size() == 0) {
            m_allUnformatted = false;
        }
        m_cards = cards;
        m_files = files;
        if (m_state != 0xD) {
            if (m_firstScan && !lbl_802A8E94 && cards.size() != 0 && files.size() == 0) {
                m_state = 0x19;
            } else {
                m_state = 2;
                m_firstScan = false;
            }
        }
    } else {
        return;
    }
    Update();
}

// 0x8003BE94
void CGuiScreenLoad::OnMemoryCardStatus(int result, int mediaState) {
}

// 0x8003BE98
void CGuiScreenLoad::OnMemoryCardLoad(int result) {
    if (result != 0) {
        if (m_state == 8) {
            if (m_card->m_result == 9) {
                m_state = 0x11;
            } else {
                m_nextState = 0xC;
            }
        }
    } else if (m_state == 8) {
        CMemoryCardBuffer* buffer = CMemoryCardBuffer::GetInstance();
        LoadedSettingsSave save;
        int unused[3]; // 12 unknown bytes of locals (the frame layout needs them)
        buffer->Read(save.GetData(), sizeof(GameSettingsSave));
        CGameSettings::fn_800184BC(&save);
        m_nextState = 0x13;
        return;
    }
    Update();
}

// 0x8003BF4C
void CGuiScreenLoad::OnMemoryCardDelete(int result) {
    if (result != 0) {
        m_state = 0x12;
    } else if (m_state == 0xB) {
        m_state = 0x14;
    }
    Update();
}

// 0x8003BF94
void CGuiScreenLoad::Reset() {
    lbl_8026A1E4.m_unk28 = false;
    m_unk1A8 = false;
    m_firstScan = true;
    m_nextState = kNoState;
    m_timer = 0;
    m_slotAChecked = false;
    m_slotBChecked = false;
    m_state = 1;
    Update();
}

// 0x8003BFE8
void CGuiScreenLoad::Show() {
}

// 0x8003BFEC
void CGuiScreenLoad::Hide() {
}

// The name of the card slot the current file / card is in ("Memory Card Slot A/B").
#define SLOT_NAME     (((CMemoryCardSlotInfo&)m_info).m_slot == 1 ? lbl_8027ADAC.GetString(0x80) : lbl_8027ADAC.GetString(0x81))

// 0x8003BFF0
void CGuiScreenLoad::Update() {
    switch (m_state) {
    case 1:
        if (!m_unk1A8) {
            if (m_firstScan && !lbl_802A8E94) {
                m_saveLoad->fn_8002D1B8(0, 1);
            } else {
                m_saveLoad->fn_800306F0(0);
            }
        }
        m_manager->GetCardsAndFiles(this);
        break;
    case 2:
        m_saveLoad->ShowFileList(&m_files, !m_cards.empty());
        if (!lbl_802A8E94) {
            m_saveLoad->fn_80031994();
        }
        break;
    case 9:
        m_saveLoad->SetTitle((const char*)&m_info + 0x110, 2);
        m_saveLoad->ShowMessage(lbl_8027ADAC.GetString(0x5B), lbl_8027ADAC.GetString(0x5C), "", 0, 0, 0, 0);
        m_saveLoad->fn_80031220();
        break;
    case 11:
        m_saveLoad->fn_80030440(0);
        m_card->Delete((const char*)&m_info + 0x110, this);
        break;
    case 4:
        m_saveLoad->fn_8002D1B8(0, 0);
        m_manager->SelectCard(&m_info, this);
        break;
    case 5:
    case 6:
        m_saveLoad->ShowMessage(lbl_8027ADAC.GetString(0x55), lbl_8027ADAC.GetString(0x56), "", 0, 0, 0, 0);
        break;
    case 10:
        m_saveLoad->fn_80030440(0);
        m_manager->SelectCard(&m_info, this);
        break;
    case 8:
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        m_saveLoad->fn_8002FCC4();
        m_saveLoad->fn_80031220();
        m_card->Load((const char*)&m_info + 0x110, this);
        break;
    case 13:
        switch (((CMemoryCardSlotInfo&)m_info).m_status) {
        case 8:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x52), lbl_8027ADAC.GetString(0x53),
                                        lbl_8027ADAC.GetString(0x54), 0);
            m_saveLoad->fn_80031220();
            break;
        case 4:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x67), lbl_8027ADAC.GetString(0x68),
                                        lbl_8027ADAC.GetString(0x69), 0);
            break;
        case 5:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x6A), lbl_8027ADAC.GetString(0x6B),
                                        lbl_8027ADAC.GetString(0x6C), 0);
            ((CMemoryCardSlotInfo&)m_info).m_unk8 = true;
            break;
        case 7:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x70), lbl_8027ADAC.GetString(0x71),
                                        lbl_8027ADAC.GetString(0x72), 0);
            ((CMemoryCardSlotInfo&)m_info).m_unk8 = true;
            break;
        case 6:
            m_saveLoad->SetTitle(SLOT_NAME, 1);
            m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x6D), lbl_8027ADAC.GetString(0x6E),
                                        lbl_8027ADAC.GetString(0x6F), 0);
            ((CMemoryCardSlotInfo&)m_info).m_unk8 = true;
            break;
        default:
            if (((CMemoryCardSlotInfo&)m_info).m_unformatted) {
                m_saveLoad->SetTitle(SLOT_NAME, 1);
                m_saveLoad->ShowMessageEDE0(lbl_8027ADAC.GetString(0x52), lbl_8027ADAC.GetString(0x53),
                                            lbl_8027ADAC.GetString(0x54), 0);
                m_saveLoad->fn_80031220();
            } else {
                if (lbl_80269DA4.GetLanguage() == 2) {
                    m_saveLoad->SetTitle(SLOT_NAME, 2);
                } else {
                    m_saveLoad->SetTitle(SLOT_NAME, 3);
                }
                m_saveLoad->ShowMessageF334(lbl_8027ADAC.GetString(0x5E), lbl_8027ADAC.GetString(0x5F),
                                            lbl_8027ADAC.GetString(0x60), 0);
                ((CMemoryCardSlotInfo&)m_info).m_unk8 = true;
            }
            break;
        }
        break;
    case 12:
        if (lbl_80269DA4.GetLanguage() == 2) {
            m_saveLoad->SetTitle(SLOT_NAME, 2);
        } else {
            m_saveLoad->SetTitle(SLOT_NAME, 3);
        }
        m_saveLoad->ShowMessage0D84(lbl_8027ADAC.GetString(0x5E), lbl_8027ADAC.GetString(0x5F),
                                    lbl_8027ADAC.GetString(0x60), 0, 1);
        break;
    case 16:
        m_saveLoad->SetTitle(SLOT_NAME, 1);
        m_saveLoad->ShowMessage0D84(lbl_8027ADAC.GetString(0x61), lbl_8027ADAC.GetString(0x62),
                                    lbl_8027ADAC.GetString(0x63), 0, 1);
        m_saveLoad->fn_80031220();
        break;
    case 18:
        m_saveLoad->SetTitle(SLOT_NAME, 3);
        m_saveLoad->ShowMessage0D84(lbl_8027ADAC.GetString(0x64), lbl_8027ADAC.GetString(0x65),
                                    lbl_8027ADAC.GetString(0x66), 0, 0);
        m_saveLoad->fn_80031220();
        break;
    case 19:
        lbl_80269DA4.m_memCard = m_info;
        m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x76), "", "", 0);
        break;
    case 20:
        m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x77), "", "", 0);
        break;
    case 25:
        m_parent->HandleMessage(0x1E, 2, 0);
        break;
    case 21:
        m_saveLoad->SetTitle(SLOT_NAME, 1);
        m_saveLoad->ShowMessage(lbl_8027ADAC.GetString(0x29), lbl_8027ADAC.GetString(0x2A),
                                lbl_8027ADAC.GetString(0x2B), 1, 0, 0, 1);
        m_saveLoad->fn_80031220();
        break;
    case 22:
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        m_saveLoad->fn_80030074(0);
        m_saveLoad->fn_80031220();
        m_manager->SelectCard(&m_info, this);
        break;
    case 23:
        m_card->Format(this);
        break;
    case 24:
        m_saveLoad->SetTitle(SLOT_NAME, 2);
        m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x49), lbl_8027ADAC.GetString(0x4A),
                                    lbl_8027ADAC.GetString(0x4B), 0);
        m_saveLoad->fn_80031220();
        break;
    case 17:
        m_saveLoad->SetTitle(SLOT_NAME, 1);
        m_saveLoad->ShowMessage092C(lbl_8027ADAC.GetString(0x73), lbl_8027ADAC.GetString(0x74),
                                    lbl_8027ADAC.GetString(0x75), 0);
        m_saveLoad->fn_80031220();
        break;
    }
}

// (merged from game/CGuiScreenLoad_2.cpp)
// @rename 0x8003CCA4 __sinit_CGuiScreenLoad_cpp
// (merged from game/CGuiScreenLoad_3.cpp)
// @rename 0x8003CCE0 @56@OnMemoryCardLoad__14CGuiScreenLoadFi
// @rename 0x8003CCE8 @60@OnMemoryCardSelectCard__14CGuiScreenLoadFi
// @rename 0x8003CCF0 @64@OnMemoryCardAndFileList__14CGuiScreenLoadFiRQ23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>RQ23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>
// @rename 0x8003CCF8 @68@OnMemoryCardDelete__14CGuiScreenLoadFi
// @rename 0x8003CD00 @72@OnMemoryCardStatus__14CGuiScreenLoadFii
// @rename 0x8003CD08 @76@OnMemoryCardFormat__14CGuiScreenLoadFi
// @rename 0x8003CD10 @80@OnSaveLoadRetry__14CGuiScreenLoadFv
// @rename 0x8003CD18 @80@OnSaveLoadBack__14CGuiScreenLoadFv
// @rename 0x8003CD20 @80@OnSaveLoadCardChanged__14CGuiScreenLoadFb
// @rename 0x8003CD28 @80@OnSaveLoadConfirm__14CGuiScreenLoadFv
// @rename 0x8003CD30 @80@OnSaveLoadUnk1__14CGuiScreenLoadFPCc
// @rename 0x8003CD38 @80@OnSaveLoadSelect__14CGuiScreenLoadFP16CGuiSaveLoadMenuii
// @rename 0x8003CD40 __assign<Q33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iterator>__Q23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>FQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iteratorQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iteratorQ23std18input_iterator_tag
// @rename 0x8003CEE0 __assign<Q33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iterator>__Q23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>FQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iteratorQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iteratorQ23std18input_iterator_tag
// @rename 0x8003D070 __ct__Q23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>FRCQ23std32allocator<19CMemoryCardSlotInfo>
// @rename 0x8003D0A0 __ct__Q23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>FRCQ23std24allocator<11MemCardInfo>
// @rename 0x8003D0D0 __ct<Q33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iterator>__Q23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>FQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iteratorQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iteratorRCQ23std24allocator<11MemCardInfo>
// @rename 0x8003D150 __ct<Q33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iterator>__Q23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>FQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iteratorQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iteratorRCQ23std32allocator<19CMemoryCardSlotInfo>
// @rename 0x8003D1D0 splice__Q23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>FQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>8iteratorRQ23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>
// @rename 0x8003D29C erase__Q23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>FQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>8iteratorQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>8iterator
// @rename 0x8003D34C splice__Q23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>FQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>8iteratorRQ23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>
// @rename 0x8003D418 erase__Q23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>FQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>8iteratorQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>8iterator
// @rename 0x8003D4C8 __init<Q33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iterator>__Q23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>FQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iteratorQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>14const_iteratorQ23std18input_iterator_tag
// @rename 0x8003D540 __init<Q33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iterator>__Q23std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>FQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iteratorQ33std52list<11MemCardInfo,Q23std24allocator<11MemCardInfo>>14const_iteratorQ23std18input_iterator_tag
// @rename 0x8003D5B8 insert__Q23std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>FQ33std68list<19CMemoryCardSlotInfo,Q23std32allocator<19CMemoryCardSlotInfo>>8iteratorRC19CMemoryCardSlotInfo
// @rename 0x8003D6DC OnSaveLoadUnk1__14CGuiScreenLoadFPCc
