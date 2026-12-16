#ifndef GAME_CGUISCREENLOAD_H
#define GAME_CGUISCREENLOAD_H

#include "game/CGuiScreen.h"
#include "game/CMemoryCard.h"
#include "game/CGameSettings.h"
#include "msl/list"

// TODO(header): the memory card manager's card / file records (CMemoryCardManager unit)
// One memory card slot as reported by the manager. size 0x110
struct CMemoryCardSlotInfo {
    int m_unk0;               // 0x0
    int m_slot;               // 0x4 (1 = slot A, 2 = slot B)
    bool m_unk8;              // 0x8
    bool m_unformatted;       // 0x9 (meaning guessed)
    bool m_unkA;              // 0xA
    int m_status;             // 0xC (error code)
    struct {
        unsigned char m_pad[0x100];
    } m_unk10;                // 0x10
};
// end TODO(header)

// TODO(header): CMemoryCardAndFileListCallback (memory card manager)
class CMemoryCardAndFileListCallback {
public:
    virtual void OnMemoryCardAndFileList(int result, std::list<CMemoryCardSlotInfo>& cards,
                                         std::list<MemCardInfo>& files) = 0;
};
// end TODO(header)

// TODO(header): CMemoryCardManager (TU around 0x800C4E74-0x800C56B0; global lbl_8027AB68)
class CMemoryCardManagerView {
public:
    void SelectCard(MemCardInfo* info, CMemoryCardSelectCardCallback* cb); // 0x800C5040
    void GetCardsAndFiles(CMemoryCardAndFileListCallback* cb);              // 0x800C51D4
    void Cancel();                                                          // 0x800C5280

    unsigned char m_pad0[0x100]; // real size unknown (keeps it out of small data)
};
extern "C" CMemoryCardManagerView lbl_8027AB68;
// end TODO(header)

// TODO(header): CGuiSaveLoad (TU 0x8002CCF4-..., the save/load page controller) and its callback
class CGuiSaveLoadMenu {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual bool IsItemEnabled(int index); // +0x24
};

class CGuiSaveLoadCallback {
public:
    virtual void OnSaveLoadSelect(CGuiSaveLoadMenu* menu, int selection, int message) = 0;
    virtual void OnSaveLoadUnk1(const char* name) = 0;
    virtual void OnSaveLoadConfirm() = 0;
    virtual void OnSaveLoadCardChanged(bool removed) = 0;
    virtual void OnSaveLoadBack() = 0;
    virtual void OnSaveLoadRetry() = 0;
};

class CGuiSaveLoad {
public:
    CGuiSaveLoad(CGuiWindow* owner, Scrooby::Page* page, CGuiSaveLoadCallback* callback); // 0x8002CCF4
    virtual ~CGuiSaveLoad();                                                                // 0x8002D134

    void fn_8002D1B8(int unk1, int unk2);
    void ShowFileList(std::list<MemCardInfo>* files, bool haveCards); // 0x8002D76C
    void ShowMessage(const char* line1, const char* line2, const char* line3, int unk1, int unk2,
                     int unk3, int unk4);                              // 0x8002E858
    void ShowMessageEDE0(const char* line1, const char* line2, const char* line3, int unk); // 0x8002EDE0
    void ShowMessageF334(const char* line1, const char* line2, const char* line3, int unk); // 0x8002F334
    void fn_8002FCC4();
    void fn_80030074(int unk);
    void fn_80030440(int unk);
    void fn_800306F0(int unk);
    void ShowMessage092C(const char* line1, const char* line2, const char* line3, int unk); // 0x8003092C
    void ShowMessage0D84(const char* line1, const char* line2, const char* line3, int unk1,
                         int unk2);                                                      // 0x80030D84
    void SetTitle(const char* title, int unk);                         // 0x800311E0
    void fn_80031220();
    void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80031260
    void fn_80031994();

    unsigned char m_pad4[0x1DC]; // size 0x1E0
};
// end TODO(header)

// The load-game screen (page "SaveLoad"): finds the memory cards and save files, lets the player
// pick one and loads it into the game settings. A state machine (m_state) whose states each show
// one message through the CGuiSaveLoad page controller. vtable 0x80209658. size 0x1AC
class CGuiScreenLoad : public CGuiScreen,
                       public CMemoryCardLoadCallback,
                       public CMemoryCardSelectCardCallback,
                       public CMemoryCardAndFileListCallback,
                       public CMemoryCardDeleteCallback,
                       public CMemoryCardStatusCallback,
                       public CMemoryCardFormatCallback,
                       public CGuiSaveLoadCallback {
public:
    CGuiScreenLoad(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiScreenLoad();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();

    virtual void OnSaveLoadSelect(CGuiSaveLoadMenu* menu, int selection, int message);
    virtual void OnSaveLoadUnk1(const char* name) {}
    virtual void OnSaveLoadConfirm();
    virtual void OnSaveLoadCardChanged(bool removed);
    virtual void OnSaveLoadBack();
    virtual void OnSaveLoadRetry();
    virtual void OnMemoryCardSelectCard(int result);
    virtual void OnMemoryCardAndFileList(int result, std::list<CMemoryCardSlotInfo>& cards,
                                         std::list<MemCardInfo>& files);
    virtual void OnMemoryCardLoad(int result);
    virtual void OnMemoryCardStatus(int result, int mediaState);
    virtual void OnMemoryCardDelete(int result);
    virtual void OnMemoryCardFormat(int result);

    void Update(); // shows the current state's message

    CMemoryCardSlotInfo& GetSlotInfo() { return *(CMemoryCardSlotInfo*)&m_info; }

    CMemoryCard* m_card;                      // 0x54
    CMemoryCardManagerView* m_manager;        // 0x58
    int m_state;                              // 0x5C
    int m_nextState;                          // 0x60 (entered when m_timer runs out; 0x1A = none)
    int m_timer;                              // 0x64
    CGuiSaveLoad* m_saveLoad;                 // 0x68
    std::list<CMemoryCardSlotInfo> m_cards;   // 0x6C
    unsigned char m_allUnformatted;           // 0x78 (a bool combined with &)
    std::list<MemCardInfo> m_files;           // 0x7C
    MemCardInfo m_info;                       // 0x88 (starts with a CMemoryCardSlotInfo; name at 0x110)
    bool m_unk1A8;                            // 0x1A8
    bool m_firstScan;                         // 0x1A9
    bool m_slotAChecked;                      // 0x1AA
    bool m_slotBChecked;                      // 0x1AB
};

#endif
