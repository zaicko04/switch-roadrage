#ifndef GAME_CGUISCREENSAVE_H
#define GAME_CGUISCREENSAVE_H

#include "game/CGuiScreenLoad.h"

// TODO(header): CMemoryCardFileListCallback (memory card manager); its vtable is emitted here
#ifndef GAME_CMEMORYCARDFILELISTCALLBACK_TODO
#define GAME_CMEMORYCARDFILELISTCALLBACK_TODO
class CMemoryCardFileListCallback {
public:
    virtual void OnMemoryCardFileList(int result, std::list<MemCardInfo>& files) = 0;
};
#endif
// end TODO(header)

// The save-game screen (page "SaveLoad"), the counterpart of CGuiScreenLoad: re-saves to the
// last used file when there is one (state 0), otherwise lists the memory cards, then the save
// files of the chosen card (plus a "new file" entry while there is room), takes a name, checks
// the card and writes the game settings. A state machine (m_state, 0..0x19) whose states each
// show one message through the CGuiSaveLoad page controller (Update()).
// TU 0x800452D8-0x8004736C, vtable 0x8020A598. size 0x1B8
class CGuiScreenSave : public CGuiScreen,
                       public CMemoryCardSaveCallback,
                       public CMemoryCardSelectCardCallback,
                       public CMemoryCardFileListCallback,
                       public CMemoryCardAndFileListCallback,
                       public CMemoryCardFormatCallback,
                       public CMemoryCardDeleteCallback,
                       public CGuiSaveLoadCallback {
public:
    CGuiScreenSave(Scrooby::Screen* screen, CGuiEntity* parent); // 0x800452D8
    virtual ~CGuiScreenSave();                                    // 0x80045458
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80045544
    virtual void Reset(); // 0x80046120
    virtual void Show();  // 0x80046164
    virtual void Hide();  // 0x80046168

    virtual void OnSaveLoadSelect(CGuiSaveLoadMenu* menu, int selection, int message); // 0x80045A20
    virtual void OnSaveLoadUnk1(const char* name);          // 0x80045E50 (the name was entered)
    virtual void OnSaveLoadConfirm();                       // 0x80045F08
    virtual void OnSaveLoadCardChanged(bool removed);       // 0x80045FC4
    virtual void OnSaveLoadBack();                          // 0x80046080
    virtual void OnSaveLoadRetry();                         // 0x800460E4
    virtual void OnMemoryCardSelectCard(int result);        // 0x80045640
    virtual void OnMemoryCardFileList(int result, std::list<MemCardInfo>& files); // 0x800457A8
    virtual void OnMemoryCardAndFileList(int result, std::list<CMemoryCardSlotInfo>& cards,
                                         std::list<MemCardInfo>& files); // 0x80045894
    virtual void OnMemoryCardFormat(int result);            // 0x80045988
    virtual void OnMemoryCardSave(int result);              // 0x800459D4
    virtual void OnMemoryCardDelete(int result);            // 0x8004617C

    void Update(); // 0x800461C4 (shows the current state's message)

    CMemoryCardSlotInfo& GetSlotInfo() { return *(CMemoryCardSlotInfo*)&m_info; }

    CMemoryCard* m_card;               // 0x54
    CMemoryCardManagerView* m_manager; // 0x58
    int m_state;                       // 0x5C
    int m_nextState;                   // 0x60 (entered when m_timer runs out; 0x14 = none)
    int m_timer;                       // 0x64
    bool m_overwrite;                  // 0x68 the file to write already exists on the card
    bool m_newFile;                    // 0x69 saving under a new name
    CGuiSaveLoad* m_saveLoad;          // 0x6C
    MemCardInfo m_info;                // 0x70 (starts with a CMemoryCardSlotInfo; name at 0x180)
    std::list<CMemoryCardSlotInfo> m_cards; // 0x190
    std::list<MemCardInfo> m_files;         // 0x19C every save file found
    std::list<MemCardInfo> m_cardFiles;     // 0x1A8 the files on the chosen card
    bool m_quiet;                      // 0x1B4 rescan without the "please wait" message
};

#endif
