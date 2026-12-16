// The FMVPlayer TU: .text 0x8004E470-0x8004ED28, .data 0x8020BC80-0x8020BDD0.
// UNIT-NOTE: the provisional units FMVPlayer.cpp (0x8004E470-0x8004ED10, ending with this TU's
// __sinit at 0x8004ECD4) and FMVPlayer_2.cpp (0x8004ED10-0x8004ED28: the
// IRadMoviePlayerCallback this-adjusting thunk and the two in-class inlines) are this one TU.
// FMVPlayer_2.cpp includes this file so the tool can check its range.
#include "game/FMVPlayer.h"
#include "game/GameLoopInfo.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"

#include "pddi/gc/gcDisplay.h" // gcDisplay (dynamic_cast target), fn_80196D68

// TODO(header): pure3d context (only the display pointer)
class tContext {
public:
    pddiDisplay* GetDisplay() { return m_display; }
    unsigned char m_pad0[0xF0];
    pddiDisplay* m_display; // 0xF0
};
extern "C" tContext** fn_801402F0();
inline tContext* GetContext() { return *fn_801402F0(); }

// TODO(header): tColour (pure3d), packed ARGB
struct tColour {
    tColour(int r, int g, int b, int a) : c((a << 24) | (r << 16) | (g << 8) | b) {}
    unsigned int c;
};

// TODO(header): tRefCounted / tView / tPointCamera / tDirectionalLight (pure3d)
class tRefCounted {
public:
    virtual void vf08();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
class tView : public tRefCounted {
public:
    tView(); // 0x8016443C
#ifdef PORT
    void SetBackgroundColour(tColour c); // pure3d/tView.cpp
#else
    void SetBackgroundColour(tColour c) { m_background = c; }
#endif
    unsigned char m_pad8[0x18];
    tColour m_background; // 0x20
    unsigned char m_pad24[0x9C];
};
class tPointCamera : public tRefCounted {
public:
    tPointCamera(); // 0x80155774
    unsigned char m_pad8[0x110];
};
class tDirectionalLight : public tRefCounted {
public:
    tDirectionalLight(); // 0x80145608
    unsigned char m_pad8[0x28];
};
extern "C" void fn_80164638(tView* view, tColour colour);
extern "C" void fn_801645CC(tView* view, tPointCamera* camera);
extern "C" void fn_80164644(tView* view, tDirectionalLight* light);
extern "C" void fn_80155868(tPointCamera* camera, const rmt::Vector& position);
extern "C" void fn_80145658(tDirectionalLight* light, float x, float y, float z);
extern "C" void fn_80150E38(tDirectionalLight* light, tColour colour);
extern "C" void fn_8015A4C0(tRefCounted* object); // release
// @rename 0x8016443C __ct__5tViewFv
// @rename 0x80155774 __ct__12tPointCameraFv
// @rename 0x80145608 __ct__17tDirectionalLightFv
// end TODO(header)

extern "C" GameLoop lbl_80269D14;
extern "C" bool lbl_802A8D0A;
extern "C" bool lbl_802A8D0B;

// Header-level statics seen in many game TUs (each TU has its own copy).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// @data 0x8020BCC8 s_movies__9FMVPlayer
// @data 0x8020BD9C __vt__23IRadMoviePlayerCallback
FMVMovie FMVPlayer::s_movies[3] = {
    { "movies\\pal\\radlogo.h4m", false },
    { "movies\\pal\\roadrage.h4m", true },
    { "movies\\pal\\frontend.h4m", true },
};

static const char s_frontendMovie[] = "movies\\pal\\frontend.h4m";
static const char s_backendMovie[] = "movies\\pal\\backend.h4m";

inline pddiDisplay* GetDisplay() { return GetContext()->GetDisplay(); }
inline gcDisplay* ToGCDisplay(pddiDisplay* display) { return dynamic_cast<gcDisplay*>(display); }
inline gcDisplay* GetGCDisplay() { return ToGCDisplay(GetDisplay()); }

inline void CreatePlayer(IRadMoviePlayer** p) { fn_801F9D84(p, 0); }
inline GameLoop* GetGameLoop() { return &lbl_80269D14; }

inline void RefreshDisplay() {
    gcDisplay* display = GetGCDisplay();
    if (display) {
        display->fn_80196D68();
    }
}

// 0x8004E470
FMVPlayer::FMVPlayer()
    : m_view(0), m_camera(0), m_light(0), m_player(0), m_done(false), m_index(0), m_count(0),
      m_mode(0) {}

// 0x8004E4C4
FMVPlayer::~FMVPlayer() {
    if (m_player) {
        m_player->Release();
        m_player = 0;
    }
}

// 0x8004E55C
void FMVPlayer::OnUpdate(FlowServer*, int, unsigned int, unsigned int, unsigned int, int) {
    unsigned int nextState;
    if (lbl_802A8D0B) {
        nextState = 0x10;
    } else {
        nextState = 4;
    }
    if (m_done) {
        m_player->Stop();
        m_player->Unload();
        if (++m_index < m_count) {
            m_done = false;
            m_player->Load(s_movies[m_index].name);
            m_player->Play();
            m_skipDelay = 60;
        } else {
            m_player->Release();
            m_player = 0;
            RefreshDisplay();
            if (GetGameLoop()->GetState() == 0x4000) {
                GetGameLoop()->PopState(false);
            } else {
                GetGameLoop()->ResetState(nextState, false);
            }
        }
    } else if (lbl_802A8D0A) {
        lbl_80269D14.ResetState(nextState, false);
    } else if (m_skipDelay > 0) {
        m_skipDelay--;
    }
}

// 0x8004E700
// Matches ignoring reloc names with a frame filler (one inline-temp slot).
void FMVPlayer::OnEnter(FlowServer*, int, unsigned int, unsigned int newState, int) {
    if ((newState & 0x4002) && !lbl_802A8D0A) {
        m_index = 0;
        int pad; // frame filler
        switch (m_mode) {
        case 0:
            m_count = 3;
            break;
        case 1:
        case 2:
        case 3:
            m_count = 1;
            break;
        }
        fn_801F9D84(&m_player, 0);
        static_cast<IRadMovieScreenPlayer*>(m_player)->vf54();
        m_player->SetCallback(this);
        RefreshDisplay();
        switch (m_mode) {
        case 0:
            m_player->Load(GetMovieName(m_index));
            break;
        case 1:
        case 3:
            m_player->Load(s_backendMovie);
            break;
        case 2:
            m_player->Load(s_frontendMovie);
            break;
        }
    }
}

// The new goes through an inline helper (its return temp is the original's extra frame slot).
inline tView* NewView() { return new tView; }

// 0x8004E87C
bool FMVPlayer::OnInput(FlowServer*, int, unsigned int, unsigned int newState, int) {
    if ((newState & 0x4002) && !lbl_802A8D0A) {
        m_view = NewView();
        m_view->AddRef();
        m_view->SetBackgroundColour(tColour(0x40, 0x40, 0x80, 0));
        fn_80164638(m_view, tColour(0x28, 0x28, 0x28, 0xFF));
        rmt::Vector position(0.0f, 0.0f, -300.0f);
        m_camera = new tPointCamera;
        m_camera->AddRef();
        fn_80155868(m_camera, position);
        fn_801645CC(m_view, m_camera);
        m_light = new tDirectionalLight;
        m_light->AddRef();
        fn_80145658(m_light, 0.0f, 0.0f, 1.0f);
        fn_80150E38(m_light, tColour(0xFF, 0xFF, 0, 0xFF));
        fn_80164644(m_view, m_light);
        m_done = false;
        m_player->Play();
        m_skipDelay = 60;
    }
    return true;
}

// 0x8004EA0C
void FMVPlayer::OnLeave(FlowServer*, int, unsigned int oldState, unsigned int, int) {
    if (oldState & 0x4002) {
        if (m_view) {
            fn_8015A4C0(m_view);
            m_view = 0;
        }
        if (m_camera) {
            fn_8015A4C0(m_camera);
            m_camera = 0;
        }
        if (m_light) {
            fn_8015A4C0(m_light);
            m_light = 0;
        }
    }
    if ((oldState & 4) || (oldState & 8)) {
        if (m_player) {
            if (m_player->GetState()) {
                m_player->Unload();
            }
            m_player->Release();
            m_player = 0;
            RefreshDisplay();
        }
    }
}

// 0x8004EB20
bool FMVPlayer::OnMovieEvent(IRadMoviePlayer* player, int event) {
    m_done = true;
    return true;
}

// 0x8004EB30
void FMVPlayer::Skip() {
    if (s_movies[m_index].skippable || (m_mode & 2) || (m_mode & 3)) {
        if (m_skipDelay <= 0) {
            m_done = true;
        }
    }
}

// 0x8004EB7C
void FMVPlayer::Pause(bool pause) {
    if (pause) {
        m_volume = m_player->GetVolume();
        m_player->SetVolume(0.0f);
    } else {
        m_player->SetVolume(m_volume);
    }
}

// 0x8004EBF8
void FMVPlayer::fn_8004EBF8() {
    if (m_player->GetState() == 2) {
        m_player->Pause();
        RefreshDisplay();
    }
}

// 0x8004EC7C
void FMVPlayer::fn_8004EC7C() {
    if (m_player->GetState() == 3) {
        m_player->Play();
    }
}

// 0x8004ECD4
// @rename 0x8004ECD4 __sinit_FMVPlayer_cpp

// (merged from game/FMVPlayer_2.cpp)
// @rename 0x8004ED10 @4@OnMovieEvent__9FMVPlayerFP15IRadMoviePlayeri
// @rename 0x8004ED18 OnUpdate2__9FMVPlayerFP10FlowServeriUiUiUiUii
// @rename 0x8004ED1C GetName__9FMVPlayerFv
