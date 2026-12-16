// The CGuiScreenBackground TU: .text 0x80032230-0x80032DF8 (ending with its __sinit),
// .rodata 0x801FC6F8-0x801FC850, .data 0x80208610-0x802086B8, .sdata 0x802A0E58-0x802A0E98,
// .sbss 0x802A8DF0-0x802A8E0C, .sdata2 0x802A9DF8-0x802A9E20.
#include "game/CGuiScreenBackground.h"
#include "game/CGameSettings.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): MSL srand/rand
extern "C" void fn_800FF944(unsigned int seed); // srand
extern "C" int fn_800FF94C();                   // rand
// end TODO(header)

// TODO(header): render engine (global lbl_8026A700); only the screen size
struct cRenderEngineScreenView {
    unsigned char m_pad0[0x10C];
    int m_width;  // 0x10C
    int m_height; // 0x110

    int GetWidth() { return m_width; }
};
extern "C" cRenderEngineScreenView lbl_8026A700;
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector, unknown 8-byte handle
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// TODO(header): Scrooby header-level constants (also in the rodata of the Scrooby TUs; unused here)
static const char s_languageCodes[] = "EFGUDNISRJ";
static const char s_unkBuffer[256] = {0};
// end TODO(header)

static const char kBackgroundPage[] = "Backgrnd";
static const char kCloudFormat[] = "spt_Cloud_%d";
static const char kLogoGlow[] = "LogoGlow";
static const int kUnkFlags[] = {1, 4, 0x20, 0x40, 0x800, 0x1000, 0x2000, 0x4000, 0};

// The clouds are shared by every background screen.
static int s_refCount;
static bool s_initialized;
static int s_numClouds;
static Scrooby::Drawable** s_clouds;
static float* s_cloudX;
static float* s_cloudSpeed;
// @data 0x801FC804 kBackgroundPage
// @data 0x802A8DF4 s_refCount
// @data 0x802A8DF8 s_initialized
// @data 0x802A8DFC s_numClouds
// @data 0x802A8E00 s_clouds
// @data 0x802A8E04 s_cloudX
// @data 0x802A8E08 s_cloudSpeed

// 0x80032230
CGuiScreenBackground::CGuiScreenBackground(Scrooby::Screen* screen, CGuiEntity* parent, int id)
    : CGuiScreen(screen, parent, id) {
    m_time = 0;
    m_logoGlow = 0;
    s_refCount++;
    Scrooby::Page* page = m_screen->GetPage(kBackgroundPage);
    if (!s_initialized) {
        s_initialized = true;
        int i;
        bool done = false;
        char name[24];
        for (i = 0; i < 20 && !done; i++) {
            sprintf(name, kCloudFormat, i + 1);
            Scrooby::Drawable* cloud = page->GetSprite(name);
            if (cloud == 0) {
                done = true;
            }
        }
        s_numClouds = i - 1;
        s_clouds = new Scrooby::Drawable*[s_numClouds];
        s_cloudX = new float[s_numClouds];
        s_cloudSpeed = new float[s_numClouds];
        fn_800FF944(fn_80018A7C());
        for (i = 0; i < s_numClouds; i++) {
            sprintf(name, kCloudFormat, i + 1);
            s_clouds[i] = page->GetSprite(name);
            int x1, y1, x2, y2;
            s_clouds[i]->GetBoundingBox(x1, y1, x2, y2);
            s_cloudX[i] = 0.0f;
            s_cloudSpeed[i] = (float)x2 - (float)x1;
            if (fn_800FF94C() % 2 == 0) {
                s_cloudSpeed[i] *= -1.0f;
            }
        }
    }
    m_logoGlow = page->GetSprite(kLogoGlow);
}

// 0x800324BC
CGuiScreenBackground::~CGuiScreenBackground() {
    s_refCount--;
    if (s_refCount <= 0) {
        delete[] s_clouds;
        delete[] s_cloudX;
        delete[] s_cloudSpeed;
        s_initialized = false;
    }
}

// 0x80032558
void CGuiScreenBackground::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 0:
        Update(param1);
        break;
    }
    CGuiScreen::HandleMessage(message, param1, param2);
}

// 0x800325CC
// NONMATCHING: reloc names only; the filler reproduces 8 unidentified bytes of frame.
void CGuiScreenBackground::Update(unsigned int elapsed) {
    m_time += elapsed;
    for (int i = 0; i < s_numClouds; i++) {
        float delta = (float)elapsed / 6000.0f * s_cloudSpeed[i];
        s_cloudX[i] += delta;
#ifdef PORT
        s_clouds[i]->SetTranslation((int)s_cloudX[i], 0);
        rmt::Matrix* matrix = &s_clouds[i]->GetMatrix();
#else
        s_clouds[i]->SetPosition((int)s_cloudX[i], 0);
        rmt::Matrix* matrix = s_clouds[i]->GetMatrix();
#endif
        matrix->m[3][1] = 0.0f;
        int x1, x2, y1, y2;
        int filler[2]; // frame filler
        s_clouds[i]->GetBoundingBox(x1, y1, x2, y2);
        int offset = (int)(matrix->m[3][0] * lbl_8026A700.GetWidth());
        if (x1 + offset > lbl_8026A700.GetWidth()) {
            s_cloudX[i] = -((float)x2 - (float)x1) - (float)x1;
        } else if (x2 + offset < 0) {
            s_cloudX[i] = (float)lbl_8026A700.GetWidth() - (float)x1;
        }
    }
    int phase = m_time % 2500;
    if (phase < 1500) {
        m_logoGlow->SetVisible(true);
    } else {
        m_logoGlow->SetVisible(false);
    }
}

// 0x80032834
void CGuiScreenBackground::Reset() {
    CGuiSequencer* sequencer;
    CGuiSequencerStep* step;
    Scrooby::Group* sign = m_screen->GetPage(kBackgroundPage)->GetGroup("grp_StreetSign");
    Scrooby::Drawable* title = GetTitle();
    if (title) {
        sign->SetVisible(true);
        sequencer = new CGuiSequencer(this);
        step = new CGuiSequencerStep(sign, 300, sequencer);
        step->Move(0, 0, 125, 0);
        sequencer->AddStep(step);
        step = new CGuiSequencerStep(sign, 75, sequencer);
        step->Move(0, 0, 0, 10);
        sequencer->AddStep(step);
        step = new CGuiSequencerStep(sign, 75, sequencer);
        step->Move(0, 0, 10, 0);
        sequencer->AddStep(step);
        AddSequencer(sequencer);

        sequencer = new CGuiSequencer(this);
        step = new CGuiSequencerStep(title, 300, sequencer);
        step->Move(0, 0, 125, 0);
        sequencer->AddStep(step);
        step = new CGuiSequencerStep(title, 75, sequencer);
        step->Move(0, 0, 0, 10);
        sequencer->AddStep(step);
        step = new CGuiSequencerStep(title, 75, sequencer);
        step->Move(0, 0, 10, 0);
        sequencer->AddStep(step);
        AddSequencer(sequencer);
    } else {
        sign->SetVisible(false);
    }
}

// 0x80032B34
void CGuiScreenBackground::Show() {
}

// 0x80032B38
void CGuiScreenBackground::Hide() {
    Scrooby::Drawable* title = GetTitle();
    CGuiSequencer* sequencer;
    CGuiSequencerStep* step;
    if (title) {
        Scrooby::Group* sign = m_screen->GetPage(kBackgroundPage)->GetGroup("grp_StreetSign");
        sequencer = new CGuiSequencer(this);
        step = new CGuiSequencerStep(sign, 300, sequencer);
        step->Move(0, 0, 0, 125);
        sequencer->AddStep(step);
        AddSequencer(sequencer);

        sequencer = new CGuiSequencer(this);
        step = new CGuiSequencerStep(title, 300, sequencer);
        step->Move(0, 0, 0, 125);
        sequencer->AddStep(step);
        AddSequencer(sequencer);
    }
}

// 0x80032CAC
void CGuiScreenBackground::fn_80032CAC(int unk) {
    Scrooby::Page* page = m_screen->GetPage("Icons");
    if (page) {
        page->GetGroup("Accept")->SetVisible((unk & 1) != 0);
        page->GetGroup("Back")->SetVisible((unk & 2) != 0);
        page->GetGroup("Options")->SetVisible((unk & 4) != 0);
    }
}

// @rename 0x80032DBC __sinit_CGuiScreenBackground_cpp
