#ifndef GAME_CGUISEQUENCERACTION_H
#define GAME_CGUISEQUENCERACTION_H

// The GUI sequencer TU (.text 0x80048218-0x80048E68): a CGuiSequencer plays a list of timed
// CGuiSequencerActions one after the other, each animating one Scrooby drawable.
//
// This header supersedes the CGuiSequencer / CGuiSequencerStep stand-ins carried by the GUI
// headers (guard GAME_CGUISEQUENCER_TODO_GUI2): include it before them. CGuiSequencerStep is the
// stand-ins' name for CGuiSequencerAction.
#define GAME_CGUISEQUENCER_TODO_GUI2

#include "game/CGuiScreen.h"
#include "sr/CArray.h"

namespace Scrooby {
class Drawable;
}

class CGuiSequencerAction;

// Receives the progress of an action (flag 0x400). Real name unknown.
class CGuiSequencerCallback {
public:
    virtual void OnUpdate(unsigned int elapsed, unsigned int duration, float progress); // +0x8
    virtual void OnDone();                                                              // +0xC
};

// vtable 0x8020AAB8: { dtor, HandleMessage }. size 0x2C
class CGuiSequencer : public CGuiEntity {
public:
    CGuiSequencer(CGuiWindow* owner);                                                  // 0x80048218
    virtual ~CGuiSequencer();                                                          // 0x8004828C
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80048368

    void AddStep(CGuiSequencerAction* action); // 0x80048474
    bool IsLoopingForever();                   // 0x800484BC
    void Start();                              // 0x800484D8

    sr::CArray<CGuiSequencerAction*> m_actions; // 0x8 (vtable 0x8020AAEC)
    unsigned int m_current;                     // 0x18
    int m_unk1C;                                // 0x1C
    int m_loopsLeft;                            // 0x20 (< 0: forever)
    int m_loops;                                // 0x24 (-1: forever)
    bool m_done;                                // 0x28
    bool m_enabled;                             // 0x29
};

// One timed step: when its time is up the next action of the sequencer starts.
// vtable 0x8020AB84: { dtor, HandleMessage, Update }. size 0x74
class CGuiSequencerAction : public CGuiEntity {
public:
    enum {
        kMoveTo = 0x1,      // absolute position
        kMove = 0x2,        // offset from the original position
        kRotateX = 0x4,     // (meaning guessed)
        kRotateY = 0x8,     // (meaning guessed)
        kRotateZ = 0x10,    // (meaning guessed)
        kScale = 0x20,
        kTransform = 0x3F,
        kVisible = 0x40,
        kFade = 0x80,
        kSound = 0x100,
        kSpriteIndex = 0x200,
        kCallback = 0x400
    };

    CGuiSequencerAction(Scrooby::Drawable* drawable, unsigned int duration,
                        CGuiSequencer* sequencer); // 0x80048758
    virtual ~CGuiSequencerAction();                // 0x800487F4
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80048858
    virtual void Update(unsigned int elapsed);     // 0x80048984

    void Reset();                                       // 0x80048894
    bool IsDone() { return m_done; }
    void Move(int x0, int x1, int y0, int y1);          // 0x800488A4
    void MoveTo(int x0, int x1, int y0, int y1);        // 0x800488C4
    void Scale(float x0, float x1, float y0, float y1); // 0x800488E4
    void RotateZ(float from, float to);                 // 0x80048904
    void SetVisible(bool visible);                      // 0x8004891C
    void Fade(float from, float to);                    // 0x80048930
    void PlaySound(int sound);                          // 0x80048948
    void SetSpriteIndex(int index);                     // 0x8004895C
    void SetCallback(CGuiSequencerCallback* callback);  // 0x80048970

    Scrooby::Drawable* m_drawable;     // 0x8
    unsigned int m_duration;           // 0xC
    unsigned int m_elapsed;            // 0x10
    bool m_done;                       // 0x14
    int m_x;                           // 0x18 (original position)
    int m_y;                           // 0x1C
    int m_flags;                       // 0x20
    int m_moveX0;                      // 0x24
    int m_moveX1;                      // 0x28
    int m_moveY0;                      // 0x2C
    int m_moveY1;                      // 0x30
    bool m_visible;                    // 0x34
    float m_scaleX0;                   // 0x38
    float m_scaleX1;                   // 0x3C
    float m_scaleY0;                   // 0x40
    float m_scaleY1;                   // 0x44
    float m_rotX0;                     // 0x48
    float m_rotX1;                     // 0x4C
    float m_rotY0;                     // 0x50
    float m_rotY1;                     // 0x54
    float m_rotZ0;                     // 0x58
    float m_rotZ1;                     // 0x5C
    float m_alpha0;                    // 0x60
    float m_alpha1;                    // 0x64
    int m_sound;                       // 0x68
    int m_spriteIndex;                 // 0x6C
    CGuiSequencerCallback* m_callback; // 0x70
};

typedef CGuiSequencerAction CGuiSequencerStep;

#endif
