#ifndef GAME_CGUISCREENOPTIONS_H
#define GAME_CGUISCREENOPTIONS_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"
#include "game/EventListener.h"

// TODO(header): IGuiSequencerCallback (interface, no out-of-line members; its vtable copy that
// survived linking is 0x802072C0). Called by a sequencer step (fn_80048984): slot +0x8 every
// update while flag 0x400 is set, slot +0xC when the step finishes.
#ifndef GAME_IGUISEQUENCERCALLBACK_TODO_GUI3
#define GAME_IGUISEQUENCERCALLBACK_TODO_GUI3
class IGuiSequencerCallback {
public:
#ifdef PORT
// PORT: CGuiSequencerAction calls CGuiSequencerCallback::OnUpdate(unsigned elapsed, unsigned duration,
// float progress). PowerPC passes the float in f1 whatever the order; ARM softfp passes all three in
// core registers in order, so the provisional order read `elapsed` as the progress.
    virtual void OnStepUpdate(int unk, int duration, float t) = 0; // +0x8
#else
    virtual void OnStepUpdate(float t, int unk, int duration) = 0; // +0x8
#endif
    virtual void OnStepDone() = 0;                                 // +0xC
};
#endif
// end TODO(header)

class CGuiMenuScroll;

// The options front-end screen (page "Option"). A scrolling main menu (txt_Menu1..5) leads to
// the sub-screens: controller set-up, difficulty, high scores, sound and the two movies; a
// truck sprite drives across while a sub-screen opens. Also takes the button cheat codes.
// TU 0x8003EED8-0x80042FE4, vtable 0x80209F70. size 0xC8
class CGuiScreenOptions : public CGuiScreenBackground,
                          public IGuiSequencerCallback,
                          public EventListener {
public:
    // Values of m_mode
    enum {
        MODE_MAIN = 0,
        MODE_CONTROLLER = 1,
        MODE_DIFFICULTY = 2,
        MODE_HIGHSCORES = 3,
        MODE_MOVIES = 4,
        MODE_SOUND = 5,
        MODE_MOVIE_PLAYING = 8
    };

    CGuiScreenOptions(Scrooby::Screen* screen, CGuiEntity* parent); // 0x8003EED8
    virtual ~CGuiScreenOptions();                                    // 0x8003F0F4
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x8003F17C
    virtual void HandleEvent(int id, void* data, unsigned int userData); // 0x8003F4AC
    virtual void Reset(); // 0x8003F5B0
    virtual void Show();  // 0x8003FA34
    virtual void Hide();  // 0x8003FA74
#ifdef PORT
    virtual void OnStepUpdate(int unk, int duration, float t); // 0x80042F60
#else
    virtual void OnStepUpdate(float t, int unk, int duration); // 0x80042F60
#endif
    virtual void OnStepDone();                                 // 0x80042E08
    virtual Scrooby::Drawable* GetTitle() { return 0; }

    void ShowMainPage(bool show);        // 0x8003FDC8
    void ShowControllerPage(bool show);  // 0x8003FF64
    void ShowControllerConfig1(bool show); // 0x8004032C
    void ShowControllerConfig2(bool show); // 0x8004058C
    void ShowDifficultyPage(bool show);  // 0x800407EC
    void ShowHighScoresPage(bool show);  // 0x80040954
    void ShowMoviesPage(bool show);      // 0x800409F0
    void ShowSoundPage(bool show);       // 0x80040A9C
    void ShowPage6(bool show);           // 0x80040C14 (empty)
    void ShowPage7(bool show);           // 0x80040C18 (empty)
    void InitColours();                  // 0x80040C1C
    void TruckIn();                      // 0x80040F5C
    void TruckOut();                     // 0x80041054
    void HandleMainMessage(int message, unsigned int param1, unsigned int param2);       // 0x80041134
    void HandleControllerMessage(int message, unsigned int param1, unsigned int param2); // 0x8004126C
    void HandleDifficultyMessage(int message, unsigned int param1, unsigned int param2); // 0x800413FC
    void HandleHighScoresMessage(int message, unsigned int param1, unsigned int param2); // 0x800414D8
    void HandleMoviesMessage(int message, unsigned int param1, unsigned int param2);     // 0x80041588
    void HandleSoundMessage(int message, unsigned int param1, unsigned int param2);      // 0x80041728
    void HandlePage6Message(int message, unsigned int param1, unsigned int param2);      // 0x80041A60
    void HandlePage7Message(int message, unsigned int param1, unsigned int param2);      // 0x80041A64
    void SetControllerConfig(bool config); // 0x80041A68
    void UpdateDifficulty();               // 0x80041B90
    void UpdateVolumeBars();               // 0x80041C2C
    void SelectMainItem(int item, unsigned int controller); // 0x80041D04
    void BackToMain();                     // 0x80042204
    void CreateMainMenu();                 // 0x8004225C
    void CreateDifficultyMenu();           // 0x80042544
    void CreateMoviesMenu();               // 0x80042744
    void CreateSoundMenu();                // 0x800428C0
    void DestroyMenu();                    // 0x80042C30

    // 0x40 IGuiSequencerCallback (vptr)
    // 0x44 EventListener (vptr, m_manager)
    Scrooby::Drawable* m_volumeBars[9]; // 0x4C ("Vol1".."Vol9")
    int m_volume[4];                    // 0x70 (music, voice, effects)
    int m_savedVolume[4];               // 0x80 (restored on "back")
    unsigned char m_stereo;             // 0x90
    int m_mode;                         // 0x94
    Scrooby::Page* m_page;              // 0x98
    CGuiMenuScroll* m_menu;             // 0x9C
    int m_mainSelection;                // 0xA0
    int m_mainTop;                      // 0xA4
    int m_cheatCount;                   // 0xA8
    int m_cheatInput[4];                // 0xAC
    unsigned int m_controller;          // 0xBC
    int m_config;                       // 0xC0
    bool m_vibration;                   // 0xC4
    bool m_animating;                   // 0xC5 (the truck is driving; input ignored for cheats)
};

#endif
