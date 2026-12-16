// UNIT-NOTE: the CGuiScreenCredits TU: .text 0x80037B38-0x800398B4. The first function of this
// provisional unit (0x80037B30) is CGuiScreenChooseLocation's weak GetMenu(); the TU's __sinit is
// 0x80039698 and the weak std::list members emitted after it (0x800396E0-0x800398B4) sit in the
// provisional CGuiScreenGameLength unit. .rodata 0x801FC900 ("credits.txt"), .sdata2 0x802A9E78.
#include "game/CGuiScreenCredits.h"
#include "game/CGameSettings.h"
#ifdef PORT
extern "C" void port_LevelSound_Release(void* sound); // game/LevelSound.cpp
#endif

// TODO(header): MSL C library (the string functions have no names in symbols.txt yet)
extern "C" char* strcpy(char* dst, const char* src);
extern "C" unsigned int strlen(const char* s);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int strncmp(const char* a, const char* b, unsigned int n);
extern "C" char* strcat(char* dst, const char* src);
extern "C" char* strtok(char* s, const char* delim);
extern "C" int atoi(const char* s);
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// TODO(header): CGuiWindow helpers shared by the screens
// end TODO(header)

// TODO(header): CGuiSequencerStep::Fade (0x80048930): fades the drawable's alpha (from, to)
extern "C" void fn_80048930(CGuiSequencerStep* step, float from, float to);
// end TODO(header)

// TODO(header): front-end flow state (lbl_8026A1E4); only the flag cleared here
struct CreditsFlowView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" CreditsFlowView lbl_8026A1E4;
// end TODO(header)

// TODO(header): front-end animation/sound object (0x80065EF0, 0x80066C20); meaning unknown
class CUnkFrontEndObj {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void Play(); // +0x3C (meaning guessed)
};
extern "C" void fn_80066C20(CUnkFrontEndObj** out, int unk1, int unk2, int unk3);
extern "C" void fn_80065EF0(CUnkFrontEndObj* obj, const char* name);
// end TODO(header)

// TODO(header): Scrooby slots missing from the stand-ins in game/CGuiScreen.h (same layouts,
// used through casts).
class CreditsDrawable {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void GetPosition(int& x, int& y); // +0x10
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void SetPosition(int x, int y); // +0x48
};
class CreditsBoundedDrawable : public virtual Scrooby::Drawable {
public:
    virtual void bvf08();
    virtual void bvf0C();
    virtual void bvf10();
    virtual void GetSize(int& width, int& height); // +0x14
};
// end TODO(header)

static tColour s_nameColour(0xFF000000);
static tColour s_titleColour(0xFFFFFFFF);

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

static const char s_none[] = "NONE";
static const char s_scriptName[] = "credits.txt";
static const int kCreditsId = 0x12;

// 0x80037B38
// NONMATCHING: the loop counters get other registers (r27/r29/r28 order); frame now matches.
CGuiScreenCredits::CGuiScreenCredits(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreen(screen, parent, kCreditsId) {
    char buf[256];
    strcpy(m_sound, "");
    m_page = screen->GetPage("credits");
    m_logo = m_page->GetSprite("spt_Logo");
    m_caption = m_page->GetText("txt_Title");
    m_pictureLayer = m_page->GetLayer("Pictures");
    m_groupHigh = m_page->GetText("txt_GroupHigh");
    m_groupLow = m_page->GetText("txt_GroupLow");
    for (int i = 0; i < 12; i++) {
        sprintf(buf, "txt_Line%d", i + 1);
        m_lines[i] = m_page->GetText(buf);
    }
    for (int i = 0; i < 6; i++) {
        sprintf(buf, "%dUp", i + 1);
        m_groups[i] = m_page->GetGroup(buf);
        for (int j = 0; j < 6; j++) {
            if (j <= i) {
                sprintf(buf, "txt_%dUp_Name%d_16", i + 1, j + 1);
                m_names16[i][j] = m_page->GetText(buf);
                sprintf(buf, "txt_%dUp_Name%d_13", i + 1, j + 1);
                m_names13[i][j] = m_page->GetText(buf);
                sprintf(buf, "txt_%dUp_Name%d_13_DL1", i + 1, j + 1);
                m_names13DL1[i][j] = m_page->GetText(buf);
                sprintf(buf, "txt_%dUp_Name%d_13_DL2", i + 1, j + 1);
                m_names13DL2[i][j] = m_page->GetText(buf);
                sprintf(buf, "txt_%dUp_Title%d", i + 1, j + 1);
                m_titles[i][j] = m_page->GetText(buf);
                sprintf(buf, "txt_%dUp_Title%d_Sm1", i + 1, j + 1);
                m_titlesSm1[i][j] = m_page->GetText(buf);
                sprintf(buf, "txt_%dUp_Title%d_Sm2", i + 1, j + 1);
                m_titlesSm2[i][j] = m_page->GetText(buf);
                sprintf(buf, "spt_%dUp_Picture%d", i + 1, j + 1);
                m_pictures[i][j] = m_page->GetSprite(buf);
            } else {
                m_names16[i][j] = 0;
                m_names13[i][j] = 0;
                m_titles[i][j] = 0;
                m_titlesSm1[i][j] = 0;
                m_titlesSm2[i][j] = 0;
                m_pictures[i][j] = 0;
            }
        }
    }
}

// 0x80037F1C
CGuiScreenCredits::~CGuiScreenCredits() {
}

// 0x80037F98
void CGuiScreenCredits::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        switch (message) {
        case 0:
            switch (m_creditsState) {
            case 1:
                if (UpdateSequencers()) {
                    m_creditsState = 3;
                    m_timer = 0;
                }
                break;
            case 0:
                if (UpdateSequencers()) {
                    Clear();
                    if (!NextCommand()) {
                        m_creditsState = 4;
                    }
                }
                break;
            case 2:
                m_timer += param1;
                if (m_timer > 1000) {
                    if (!NextCommand()) {
                        m_creditsState = 4;
                    }
                }
                break;
            case 3:
                m_timer += param1;
                if (m_timer > 800 && strlen(m_sound) != 0) {
                    CUnkFrontEndObj* obj = 0;
                    fn_80066C20(&obj, 0, 0, 0);
                    fn_80065EF0(obj, m_sound);
#ifdef PORT
                    // obj is the LevelSound singleton; CW slot 0x3C of its vtable is LevelSound::Release, which
                    // GCC's layout (three bases, two destructor slots) puts elsewhere.
                    port_LevelSound_Release(obj);
#else
                    obj->Play();
#endif
                    strcpy(m_sound, "");
                }
                if (m_timer > 4000) {
                    FadeOut();
                }
                break;
            case 4:
                if (*(int*)lbl_80269DA4.m_pad2EC == 3) {
                    m_parent->HandleMessage(0x1E, 0x10, 0);
                } else {
                    m_parent->HandleMessage(0x1E, 2, 0);
                }
                break;
            }
            break;
        case 11:
            if (m_creditsState == 3 || m_creditsState == 1 || m_creditsState == 2) {
                if (m_creditsState != 2) {
                    m_creditsState = 3;
                }
                m_timer = 4000;
            }
            break;
        case 8:
            CloseScript();
            m_creditsState = 4;
            break;
        }
    }
    CGuiScreen::HandleMessage(message, param1, param2);
}

// 0x80038214
void CGuiScreenCredits::Reset() {
    lbl_8026A1E4.m_unk28 = false;
    Clear();
    strcpy(m_sound, "");
    OpenScript();
    NextCommand();
}

// 0x8003826C
void CGuiScreenCredits::Show() {
}

// 0x80038270
void CGuiScreenCredits::Hide() {
    Clear();
}

// 0x80038290
bool CGuiScreenCredits::NextCommand() {
    char line[256];
    bool more = ReadLine(line, 256);
    if (strlen(line) < 2) {
        CloseScript();
        return false;
    }
    if (line[0] == '\\') {
        switch (line[1]) {
        case 'L':
            ShowLogo(line + 3);
            break;
        case 'C':
            ShowCaption(line + 3);
            return NextCommand();
        case 'T':
            ShowLines(line + 3);
            break;
        case 'P':
            ShowPeople(line + 3);
            break;
        case 'B':
            ShowBlank();
            break;
        default:
            CloseScript();
            return false;
        }
    } else {
        CloseScript();
        return false;
    }
    if (!more) {
        CloseScript();
        return false;
    }
    return true;
}

// 0x800383B8
void CGuiScreenCredits::ShowLogo(const char* sound) {
    if (strcmp(sound, s_none) == 0) {
        strcpy(m_sound, "");
    } else {
        strcpy(m_sound, sound);
    }
    m_logo->SetVisible(true);
    m_logo->SetAlpha(0.0f);
    m_shown.push_back(m_logo);
    FadeIn();
}

// 0x800384A0
void CGuiScreenCredits::ShowCaption(const char* text) {
    m_caption->SetString(0, text);
}

// 0x800384D8
// NONMATCHING: register swap between the line count and the centring offset.
void CGuiScreenCredits::ShowLines(const char* sound) {
    char lines[12][256];
    char buf[256];
    if (strcmp(sound, s_none) == 0) {
        strcpy(m_sound, "");
    } else {
        strcpy(m_sound, sound);
    }
    for (int i = 0; i < 12; i++) {
        m_lines[i]->SetVisible(true);
        m_lines[i]->SetAlpha(0.0f);
        m_lines[i]->SetString(0, "");
        m_shown.push_back(m_lines[i]);
        strcpy(lines[i], "");
    }
    int count = 0;
    bool done = false;
    while (!done) {
        if (!ReadLine(buf, 256) || strncmp(buf, "\\E", 2) == 0) {
            done = true;
        }
        if (!done) {
            strcpy(lines[count], buf);
            count++;
        }
    }
    int first = (12 - count) / 2;
    for (int i = 0; i < count; i++) {
        m_lines[i + first]->SetString(0, lines[i]);
    }
    FadeIn();
}

// 0x800386D8
// NONMATCHING: register allocation and stack layout of this 0xA1C-byte function
void CGuiScreenCredits::ShowPeople(char* args) {
    char sound[256];
    char groupName[256];
    char pictureName[256];
    char name[256];
    char name2[256];
    char title[256];
    char subtitle[256];
    char tmp1[256];
    char tmp2[256];
    int count;
    int n = 0;
    char* tok = strtok(args, " ");
    while (tok != 0 && n < 2) {
        switch (n) {
        case 0:
            count = atoi(tok);
            break;
        case 1:
            strcpy(sound, tok);
            break;
        }
        tok = strtok(0, " ");
        n++;
    }
    strcpy(groupName, "");
    while (tok != 0) {
        strcat(groupName, tok);
        tok = strtok(0, " ");
        if (tok != 0) {
            strcat(groupName, " ");
        }
    }
    if (n != 2) {
        m_creditsState = 4;
        return;
    }
    if (strcmp(sound, s_none) == 0) {
        strcpy(m_sound, "");
    } else {
        strcpy(m_sound, sound);
    }
    m_groups[count - 1]->SetVisible(true);
    m_groups[count - 1]->SetAlpha(0.0f);
    m_shown.push_back(m_groups[count - 1]);
    for (int j = 0; j < count; j++) {
        ReadLine(pictureName, 256);
        ReadLine(name, 256);
        ReadLine(title, 256);
        ReadLine(subtitle, 256);
        strcpy(name2, "");
        Scrooby::Drawable* picture = m_page->GetSprite(pictureName);
        if (picture != 0) {
            picture->SetVisible(true);
            picture->SetAlpha(0.0f);
            m_shown.push_back(picture);
            rmt::Matrix matrix;
            matrix.Identity();
            picture->SetTransform(matrix);
            int frameX, frameY;
            ((CreditsDrawable*)(Scrooby::Drawable*)m_pictures[count - 1][j])->GetPosition(frameX, frameY);
            int groupX, groupY;
            ((CreditsDrawable*)(Scrooby::Drawable*)m_groups[count - 1])->GetPosition(groupX, groupY);
            ((CreditsDrawable*)picture)->SetPosition(groupX + frameX, groupY + frameY);
            int width, height;
            picture->GetBoundingBoxSize(width, height);
            int frameWidth, frameHeight;
            ((CreditsBoundedDrawable*)(Scrooby::BoundedDrawable*)m_pictures[count - 1][j])
                ->GetSize(frameWidth, frameHeight);
            if (height != frameHeight) {
                picture->Scale((float)frameHeight / (float)height);
            }
        }
        bool single = false;
        bool split = false;
        if (strlen(name) != 0) {
            if (name[0] == '*') {
                single = true;
                strcpy(tmp1, name + 1);
                strcpy(name, tmp1);
            } else if (name[0] == '+') {
                split = true;
                strcpy(tmp2, name + 1);
                strcpy(name, tmp2);
                for (unsigned int i = 0; i < strlen(name); i++) {
                    if (name[i] == '+') {
                        strcpy(name2, name + i + 1);
                        name[i] = 0;
                        break;
                    }
                }
            }
        }
        if (single) {
            m_names13[count - 1][j]->SetVisible(true);
            m_names13[count - 1][j]->SetString(0, name);
            m_names13[count - 1][j]->SetColour(s_nameColour);
            m_names16[count - 1][j]->SetVisible(false);
            m_names13DL1[count - 1][j]->SetVisible(false);
            m_names13DL2[count - 1][j]->SetVisible(false);
        } else if (split) {
            m_names13DL1[count - 1][j]->SetVisible(true);
            m_names13DL2[count - 1][j]->SetVisible(true);
            m_names13DL1[count - 1][j]->SetString(0, name);
            m_names13DL2[count - 1][j]->SetString(0, name2);
            m_names13DL1[count - 1][j]->SetColour(s_nameColour);
            m_names13DL2[count - 1][j]->SetColour(s_nameColour);
            m_names16[count - 1][j]->SetVisible(false);
            m_names13[count - 1][j]->SetVisible(false);
        } else {
            m_names16[count - 1][j]->SetVisible(true);
            m_names16[count - 1][j]->SetString(0, name);
            m_names16[count - 1][j]->SetColour(s_nameColour);
            m_names13[count - 1][j]->SetVisible(false);
            m_names13DL1[count - 1][j]->SetVisible(false);
            m_names13DL2[count - 1][j]->SetVisible(false);
        }
        bool hasSubtitle = false;
        if (strlen(subtitle) != 0) {
            hasSubtitle = true;
        }
        if (hasSubtitle) {
            m_titles[count - 1][j]->SetVisible(false);
            m_titlesSm1[count - 1][j]->SetVisible(true);
            m_titlesSm1[count - 1][j]->SetString(0, title);
            m_titlesSm1[count - 1][j]->SetColour(s_titleColour);
            m_titlesSm2[count - 1][j]->SetVisible(true);
            m_titlesSm2[count - 1][j]->SetString(0, subtitle);
            m_titlesSm2[count - 1][j]->SetColour(s_titleColour);
        } else {
            m_titles[count - 1][j]->SetVisible(true);
            m_titles[count - 1][j]->SetString(0, title);
            m_titles[count - 1][j]->SetColour(s_titleColour);
            m_titlesSm1[count - 1][j]->SetVisible(false);
            m_titlesSm2[count - 1][j]->SetVisible(false);
        }
    }
    if (count <= 3) {
        m_groupLow->SetString(0, groupName);
        m_groupLow->SetVisible(true);
        m_groupLow->SetAlpha(0.0f);
        m_shown.push_back(m_groupLow);
    } else {
        m_groupHigh->SetString(0, groupName);
        m_groupHigh->SetVisible(true);
        m_groupHigh->SetAlpha(0.0f);
        m_shown.push_back(m_groupHigh);
    }
    FadeIn();
}

// 0x800390F4
void CGuiScreenCredits::ShowBlank() {
    m_creditsState = 2;
    m_timer = 0;
    m_caption->SetString(0, "");
}

// 0x8003913C
// NONMATCHING: the target keeps the iterator on the stack, calls end() out of line (0x800396E0)
// and converts it through the weak copy at 0x8003924C (looks like a list const_iterator, which
// msl/list does not have yet).
void CGuiScreenCredits::FadeIn() {
    m_creditsState = 1;
    for (std::list<Scrooby::Drawable*>::const_iterator it = m_shown.begin(); it != m_shown.end(); ++it) {
        Scrooby::Drawable* drawable = *it;
        if (drawable != 0) {
            CGuiSequencer* sequencer = new CGuiSequencer(this);
            CGuiSequencerStep* step = new CGuiSequencerStep(drawable, 50, sequencer);
            fn_80048930(step, 0.0f, 1.0f);
            sequencer->AddStep(step);
            AddSequencer(sequencer);
        }
    }
}

// 0x80039258
// NONMATCHING: as FadeIn.
void CGuiScreenCredits::FadeOut() {
    m_creditsState = 0;
    for (std::list<Scrooby::Drawable*>::const_iterator it = m_shown.begin(); it != m_shown.end(); ++it) {
        Scrooby::Drawable* drawable = *it;
        if (drawable != 0) {
            CGuiSequencer* sequencer = new CGuiSequencer(this);
            CGuiSequencerStep* step = new CGuiSequencerStep(drawable, 150, sequencer);
            fn_80048930(step, 1.0f, 0.0f);
            sequencer->AddStep(step);
            AddSequencer(sequencer);
        }
    }
}

// 0x80039368
// NONMATCHING: the target builds end() with the out-of-line iterator(node*) at 0x800396EC.
void CGuiScreenCredits::Clear() {
    HideAll();
    for (std::list<Scrooby::Drawable*>::iterator it = m_shown.begin(); it != m_shown.end(); ++it) {
        (*it)->SetAlpha(0.0f);
    }
    m_shown.clear();
}

// 0x800393EC
void CGuiScreenCredits::HideAll() {
    m_logo->SetVisible(false);
    for (int i = 0; i < 6; i++) {
        m_groups[i]->SetVisible(false);
    }
    for (int i = 0; i < 12; i++) {
        m_lines[i]->SetVisible(false);
    }
    m_groupHigh->SetVisible(false);
    m_groupLow->SetVisible(false);
}

// 0x800394FC
void CGuiScreenCredits::OpenScript() {
    m_script = new tFileStream(s_scriptName, true);
    m_script->Open();
}

// 0x80039568
void CGuiScreenCredits::CloseScript() {
    m_script->Release();
    m_script = 0;
}

// 0x800395AC
// NONMATCHING: register permutation (ok/c/max/p).
bool CGuiScreenCredits::ReadLine(char* buf, int size) {
    bool ok = true;
    strcpy(buf, "");
    if (m_script != 0) {
        char* p = buf;
        int max = size - 1;
        int length = 0;
        bool done = false;
        while (!done) {
            char c = m_script->GetChar();
            if (m_script->IsEof()) {
                done = true;
                ok = false;
            } else if (c == '\n') {
                done = true;
            } else if (c != '\r') {
                length++;
                *p++ = c;
                if (length == max) {
                    done = true;
                    ok = false;
                }
            }
        }
        buf[length] = 0;
    }
    return ok;
}

// Library functions without names in symbols.txt
// @rename 0x80100AE4 strtok
// @rename 0x80100C98 strncmp
// @rename 0x80100E48 strcat
// @rename 0x801016FC atoi
// @rename 0x801482F0 __ct__11tFileStreamFPCcb
// @rename 0x80048930 fn_80048930
// @rename 0x80039698 __sinit_CGuiScreenCredits_cpp
// weak std::list<Scrooby::Drawable*> members emitted at the end of this TU
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
