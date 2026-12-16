#ifndef GAME_FMVPLAYER_H
#define GAME_FMVPLAYER_H

#include "game/Task.h"

#include "radcore/radmovie.h" // IRadMoviePlayer, IRadMoviePlayerCallback, fn_801F9D84

class tView;
class tPointCamera;
class tDirectionalLight;

struct FMVMovie {
    const char* name; // 0x0
    bool skippable;   // 0x4
};

// Plays the intro movies (and the movies of the front-end / the ending). The global instance is
// lbl_8026ADCC.
// size 0x30
class FMVPlayer : public Task, public IRadMoviePlayerCallback {
public:
    FMVPlayer();
    virtual ~FMVPlayer();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y, unsigned int state, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnMovieEvent(IRadMoviePlayer* player, int event);
    virtual const char* GetName() { return "FMV Player"; }

    void Skip();
    void Pause(bool pause);
    void fn_8004EBF8();
    void fn_8004EC7C();

    static const char* GetMovieName(int index) { return s_movies[index].name; }

    static FMVMovie s_movies[3];

    tView* m_view;                 // 0x8
    tPointCamera* m_camera;        // 0xC
    tDirectionalLight* m_light;    // 0x10
    IRadMoviePlayer* m_player;     // 0x14
    bool m_done;                   // 0x18
    int m_index;                   // 0x1C
    int m_count;                   // 0x20
    int m_mode;                    // 0x24
    float m_volume;                // 0x28
    int m_skipDelay;               // 0x2C
};

extern "C" FMVPlayer lbl_8026ADCC;

#endif
