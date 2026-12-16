#ifndef GAME_LANGUAGESELECT_H
#define GAME_LANGUAGESELECT_H

#include "game/Task.h"

class tView;
class tPointCamera;
class tSprite;

// The language-selection screen shown at boot: one flag sprite per language ("cflag?.png" from
// loading.rcf), cycled with the d-pad / stick (LanguageSelectControllerWatcher). The global
// instance is lbl_8027AD74.
// size 0x2C
class LanguageSelect : public Task {
public:
    LanguageSelect();
    virtual ~LanguageSelect();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual const char* GetName() { return "Language Select"; }

    void Next();     // 0x800C8D50
    void Previous(); // 0x800C8D80
    void Select();   // 0x800C8DB0

    tView* m_view;          // 0x4
    tPointCamera* m_camera; // 0x8
    tSprite* m_flags[5];    // 0xC
    int m_selection;        // 0x20
    bool m_done;            // 0x24
    int m_time;             // 0x28 ms since the screen was entered
};

#endif
