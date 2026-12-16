// UNIT-NOTE: the real TU is .text 0x8004CD18-0x8004D8E0: it also covers game/CNisPlayer_2.cpp
// (the base-adjusting thunks 0x8004D890-0x8004D8D8, emitted after __sinit). .data
// 0x8020B420-0x8020B8C8, .ctors 0x801FC3CC.
#include "game/CNisPlayer.h"

// NIS file per character (m_type == kNisSetCharacter)
static const char* s_nisFiles[25] = {
    "fshomer.p3d", "Bart.p3d",    "Marge.p3d",   "Lisa.p3d",     "grampa.p3d",   "willie.p3d",
    "krusty.p3d",  "apu.p3d",     "plowking.p3d", "moe.p3d",     "otto.p3d",     "Wiggum.p3d",
    "flanders.p3d", "mphomer.p3d", "lovejoy.p3d", "snake.p3d",   "frink.p3d",    "hween.p3d",
    "thanksgv.p3d", "xmas.p3d",   "newyear.p3d", "cbfHomer.p3d",
};

// Dialogue stream per character (m_type == kNisSetCharacter)
static const char* s_nisStreams[25] = {
    "HomerNIS", "BartNIS", "MargeNIS", "LisaNIS",  "GrampNIS", "WillyNIS", "KrustNIS", "ApuNIS",
    "BarNIS",   "MoeNIS",  "OttoNIS",  "WiggNIS",  "FlandNIS", "PlowNIS", "LovejNIS", "SnakeNIS",
    "FrinkNIS", "BartNIS", "MargeNIS", "ApuNIS",   "KrustNIS", "TCBHNIS",
};

// 0x8004CD18
CNisPlayer::CNisPlayer()
    : m_state(kNisPlayerIdle), m_nisDone(true), m_streamDone(true), m_type(0), m_timer(0), m_delay(1000),
      m_library(0) {}

// 0x8004CD98
CNisPlayer::~CNisPlayer() {
    lbl_8026A260.CancelLoad();
    lbl_8026A260.Stop();
    if (m_library) {
        m_library->Release();
        m_library = 0;
    }
}

// 0x8004CE60
void CNisPlayer::Init() {}

// 0x8004CE64
void CNisPlayer::SetDelay(unsigned int delay) {
    m_delay = delay;
}

// 0x8004CE6C
void CNisPlayer::Play(int index, bool unkA4) {
    fn_8005B3F8(&lbl_8026A700);
    lbl_8026A700.GetFullView()->SetUnkA4(unkA4);
    lbl_8026A260.SetView(lbl_8026A700.GetFullView());
    lbl_8026A260.SetFullViewport();
    Reset();
    m_state = kNisPlayerWaiting;
    m_type = kNisSetCharacter;
    m_index = index;
}

// 0x8004CEFC
void CNisPlayer::Play(int index, int left, int top, int right, int bottom, bool unkA4) {
    fn_8005B444(&lbl_8026A700);
    lbl_8026A700.GetSplitView()->SetUnkA4(unkA4);
    lbl_8026A260.SetView(lbl_8026A700.GetSplitView());
    lbl_8026A260.SetViewport(left, top, right, bottom);
    Reset();
    m_state = kNisPlayerWaiting;
    m_type = kNisSetBurns;
    m_index = index;
}

// 0x8004CF98
void CNisPlayer::PlayRandom(int min, int max, int left, int top, int right, int bottom, bool unkA4) {
    fn_8005B444(&lbl_8026A700);
    lbl_8026A700.GetSplitView()->SetUnkA4(unkA4);
    lbl_8026A260.SetView(lbl_8026A700.GetSplitView());
    lbl_8026A260.SetViewport(left, top, right, bottom);
    Reset();
    m_state = kNisPlayerWaiting;
    fn_800FF944(fn_80018A7C());
    int r = fn_800FF94C() % (max - min - 1) + 1;
    m_type = kNisSetBurns;
    m_index = min + r;
}

// 0x8004D060
void CNisPlayer::Reset() {
    m_state = kNisPlayerIdle;
    m_timer = 0;
    LevelSound* stream = 0;
    fn_8006E384(lbl_8026A0A0, &stream);
    if (stream) {
        stream->QueueStream(0, this);
        stream->Release();
    }
    lbl_8026A260.CancelLoad();
    lbl_8026A260.Stop();
}

// 0x8004D0F8
void CNisPlayer::OnNisLoaded() {
    LevelSound* stream = 0;
    fn_8006E384(lbl_8026A0A0, &stream);
    if (stream) {
        char name[256];
        GetStreamName(name);
        stream->QueueStream(0, this);
        if (!stream->QueueStream(name, this)) {
            OnStreamQueued(true);
        }
        stream->Release();
    }
}

// 0x8004D1C0
void CNisPlayer::OnNisDone() {
    m_state = kNisPlayerDone;
    lbl_8026A260.Finish();
    m_nisDone = true;
    if (m_streamDone) {
        lbl_80269D84.TriggerEvent(0x40, 0);
    }
}

// 0x8004D224
void CNisPlayer::OnStreamQueued(bool failed) {
    if (!failed) {
        LevelSound* stream = 0;
        fn_8006E384(lbl_8026A0A0, &stream);
        if (stream) {
            m_streamDone = false;
            stream->PlayDialog();
            stream->Release();
        }
    } else {
        m_streamDone = true;
    }
    m_state = kNisPlayerPlaying;
    rmt::Vector position(0.0f, 0.0f, 0.0f);
    if (m_type == kNisSetBurns) {
        lbl_8026A700.GetSplitView()->SetUnkA4(true);
    } else {
        lbl_8026A700.GetFullView()->SetUnkA4(true);
    }
    m_nisDone = false;
    lbl_8026A260.Play(position, false, this);
    lbl_80269D84.TriggerEvent(0x3F, 0);
}

// 0x8004D354
void CNisPlayer::OnStreamPlaying() {}

// 0x8004D358
void CNisPlayer::OnStreamDone() {
    m_streamDone = true;
    if (m_nisDone) {
        lbl_80269D84.TriggerEvent(0x40, 0);
    }
}

// 0x8004D39C
void CNisPlayer::OnUpdate(FlowServer*, int, unsigned int elapsedMs, unsigned int, unsigned int, int) {
    if (m_state == kNisPlayerWaiting) {
        m_timer += elapsedMs;
        if (m_timer >= m_delay) {
            char file[256];
            m_timer = 0;
            m_state = kNisPlayerLoading;
            GetFileName(file);
            lbl_8026A260.Load(file, "Scene", "MasterController", "cameraShape1", "Cam_cameraShape1", "Scene", this, 0);
        }
    }
}

// 0x8004D44C
void CNisPlayer::OnUpdate2(FlowServer*, int, unsigned int, unsigned int, unsigned int, unsigned int, int) {}

// 0x8004D450
void CNisPlayer::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x8004D454
bool CNisPlayer::OnInput(FlowServer*, int, unsigned int newState, unsigned int oldState, int) {
    if (!(newState & 0x480C) && (oldState & 0x480C)) {
        if (!m_library) {
            fn_801DA9AC(&m_library, "nis.rcf", 0, 0, 0);
        }
        m_library->WaitForCompletion();
    }
    return true;
}

// 0x8004D4C8
void CNisPlayer::OnLeave(FlowServer*, int, unsigned int newState, unsigned int oldState, int) {
    if ((newState & 0x480C) && !(oldState & 0x480C)) {
        if (m_library) {
            m_library->Release();
            m_library = 0;
        }
    }
}

// 0x8004D524
void CNisPlayer::GetFileName(char* out) {
    if (m_type == kNisSetCharacter) {
        strcpy(out, s_nisFiles[m_index]);
        return;
    }
    if (m_type == kNisSetBurns) {
        if (m_index > 0 && m_index < 10) {
            strcpy(out, "rating.p3d");
            return;
        }
        if (m_index > 11 && m_index < 22) {
            strcpy(out, "");
            int index = m_index;
            switch (index) {
            case 11:
                break;
            case 12:
                strcpy(out, "burns03.p3d");
                break;
            case 13:
                strcpy(out, "burns04.p3d");
                break;
            case 14:
                strcpy(out, "burns05.p3d");
                break;
            case 15:
                strcpy(out, "burns06.p3d");
                break;
            case 16:
                strcpy(out, "burns12.p3d");
                break;
            case 17:
                strcpy(out, "burns14.p3d");
                break;
            case 18:
                strcpy(out, "burns15.p3d");
                break;
            case 19:
                strcpy(out, "burns16.p3d");
                break;
            case 20:
                strcpy(out, "burns17.p3d");
                break;
            case 21:
                strcpy(out, "burns19.p3d");
                break;
            }
            return;
        }
        if (m_index == 23) {
            strcpy(out, "burns21.p3d");
            return;
        }
    }
    strcpy(out, "");
}

// 0x8004D6C4
// NONMATCHING: register allocation only (the original keeps m_index in r3 and copies it to r5
// for sprintf; here it lives in r5). Tried a local copy and an inline formatter.
void CNisPlayer::GetStreamName(char* out) {
    if (m_type == kNisSetCharacter) {
        strcpy(out, s_nisStreams[m_index]);
        return;
    }
    if (m_type == kNisSetBurns) {
        if (m_index > 0 && m_index < 10) {
            if (m_index < 10) {
                sprintf(out, "Krusty0%d", m_index);
            } else {
                sprintf(out, "Krusty%d", m_index);
            }
            return;
        }
        if (m_index > 11 && m_index < 22) {
            int index = m_index;
            switch (index) {
            case 11:
                break;
            case 12:
                strcpy(out, "Burns03");
                break;
            case 13:
                strcpy(out, "Burns04");
                break;
            case 14:
                strcpy(out, "Burns05");
                break;
            case 15:
                strcpy(out, "Burns06");
                break;
            case 16:
                strcpy(out, "Burns12");
                break;
            case 17:
                strcpy(out, "Burns14");
                break;
            case 18:
                strcpy(out, "Burns15");
                break;
            case 19:
                strcpy(out, "Burns16");
                break;
            case 20:
                strcpy(out, "Burns17");
                break;
            case 21:
                strcpy(out, "Burns19");
                break;
            }
            return;
        }
        if (m_index == 23) {
            strcpy(out, "Burns21");
            return;
        }
    }
    strcpy(out, "");
}

// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8004D854
// (__sinit_CNisPlayer_cpp)

// (merged from game/CNisPlayer_2.cpp)
// @rename 0x8004D890 @4@OnNisDone__10CNisPlayerFv
// @rename 0x8004D898 @8@OnStreamDone__10CNisPlayerFv
// @rename 0x8004D8A0 @8@OnStreamPlaying__10CNisPlayerFv
// @rename 0x8004D8A8 @8@OnStreamQueued__10CNisPlayerFb
// @rename 0x8004D8B0 @12@OnLeave__10CNisPlayerFP10FlowServeriUiUii
// @rename 0x8004D8B8 @12@OnInput__10CNisPlayerFP10FlowServeriUiUii
// @rename 0x8004D8C0 @12@OnEnter__10CNisPlayerFP10FlowServeriUiUii
// @rename 0x8004D8C8 @12@OnUpdate2__10CNisPlayerFP10FlowServeriUiUiUiUii
// @rename 0x8004D8D0 @12@OnUpdate__10CNisPlayerFP10FlowServeriUiUiUii
// @rename 0x8004D8D8 @12@__dt__10CNisPlayerFv
