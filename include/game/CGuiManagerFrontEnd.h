#ifndef GAME_CGUIMANAGERFRONTEND_H
#define GAME_CGUIMANAGERFRONTEND_H

#include "game/CGuiManager.h"
#include "game/EventListener.h"

// The front-end (menus) GUI manager. size 0x40
class CGuiManagerFrontEnd : public CGuiManager, public EventListener {
public:
    CGuiManagerFrontEnd(Scrooby::Project* project, CGuiManagerUnk24* unk, CGuiEntity* parent);
    virtual ~CGuiManagerFrontEnd();
    virtual void Populate();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void OnGotoScreenComplete();
    void RegisterEvents();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    const char* GetScreenName(int screen);

    // 0x28 EventListener
    int m_currentScreen; // 0x30
    int m_nextScreen;    // 0x34
    int m_state;         // 0x38
    bool m_unk3C;        // 0x3C
};

#endif
