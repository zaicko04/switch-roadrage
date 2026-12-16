#ifndef GAME_CGUISCREENRATINGS_H
#define GAME_CGUISCREENRATINGS_H

#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"
#include "game/EventListener.h"

// Front-end screen 9: the driver rating. Plays the rating NIS (movie clip GetRating()) inside
// the page's "TVScreen" sprite and, 1.9 seconds in, shows the rating text "mtxt_Rating".
// Leaves to screen 10 once the clip has finished (event 0x40).
// TU 0x80044C40-0x800452D8, vtable 0x8020A32C (EventListener-in part at 0x8020A34C). size 0x58
class CGuiScreenRatings : public CGuiScreenBackground, public EventListener {
public:
    CGuiScreenRatings(Scrooby::Screen* screen, CGuiEntity* parent); // 0x80044C40
    virtual ~CGuiScreenRatings();                                    // 0x80044CCC
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80044D44
    virtual void HandleEvent(int id, void* data, unsigned int userData); // 0x80044E48
    virtual Scrooby::Drawable* GetTitle(); // 0x80044EA4
    virtual void Reset();                  // 0x80044F00
    virtual void Show();                   // 0x80044F88
    virtual void Hide();                   // 0x80045184

    // The rating 0..9 for the money won in the last game (lbl_80269DA4.m_unk1C).
    int GetRating(); // 0x800451E0

    // 0x40 EventListener (vptr, m_manager)
    bool m_nisDone;          // 0x48 the rating clip has finished
    Scrooby::Text* m_rating; // 0x4C "mtxt_Rating" (string index = rating - 1)
    bool m_waiting;          // 0x50 the rating text is not shown yet
    int m_time;              // 0x54 time since Show() while m_waiting
};

#endif
