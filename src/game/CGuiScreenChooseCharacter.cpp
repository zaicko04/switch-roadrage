// UNIT-NOTE: the CGuiScreenChooseCharacter TU: .text 0x800332D8-0x8003623C, .data
// 0x80208778-0x80208AE8, .sdata 0x802A0EC0-0x802A0FD8. The provisional unit
// CGuiScreenChooseCharacterSinglePlayer.cpp starts with the tail of this TU (0x80035B80-0x8003623C:
// the Demo EventListener thunks and the weak MSL set/list instances and inline accessors).
#include "game/CGuiScreenChooseCharacter.h"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)
#include "game/CGuiMenuStatic.h"
#include "game/CGameSettings.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): CGuiWindow helpers and front-end globals shared by the screens
extern "C" void fn_8006F3C8(int sound);           // play a front-end sound
extern "C" int lbl_802A1298;                      // id of the screen that asked for "back"
struct GuiFlowView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" GuiFlowView lbl_8026A1E4;
// end TODO(header)

// TODO(header): CNisPlayer (movie player, global instance lbl_8026A2CC)
struct CNisPlayer;
extern "C" CNisPlayer lbl_8026A2CC;
extern "C" void fn_8004D060(CNisPlayer* self);                    // stop
extern "C" void fn_8004CE64(CNisPlayer* self, int unk);
extern "C" void fn_8004CE6C(CNisPlayer* self, int clip, bool loop); // play a driver clip
// end TODO(header)

// TODO(header): EventManager global instance (CGameSettings TU)
extern "C" EventManager lbl_80269D84;
// end TODO(header)

// TODO(header): MSL sinf? (0x801034A4)
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector, unknown 8-byte handle, 32-bit colour
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
struct UnkColour {
    UnkColour(unsigned int c) : m_c(c) {}
    unsigned int m_c;
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static UnkColour s_unkColour0(0xFFFFFFFF);
static UnkColour s_unkColour1(0xFF7F7F7F);

// Grid geometry, measured once from the "Homer", "Bart" and "Krusty" icons.
static int s_iconX = -1;
static int s_iconY = -1;
static int s_iconDX = -1;
static int s_iconDY = -1;
extern "C" {
int lbl_802A0ED0 = 1;
}

static const char s_buttonPageName[] = "ChButton";
static const char s_homer[] = "Homer";
static const char s_krusty[] = "Krusty";
static const char s_bart[] = "Bart";

static bool s_iconPositionsKnown;
extern "C" {
bool lbl_802A8E25;
}

static inline Scrooby::DrawableCC* ToDrawable(Scrooby::Drawable* drawable) {
    return (Scrooby::DrawableCC*)drawable;
}
static inline Scrooby::DrawableCC& ToDrawable(Scrooby::Drawable& drawable) {
    return (Scrooby::DrawableCC&)drawable;
}

static inline bool IsHolidayCharacter(int character) {
    return character >= 17;
}

static inline int GetSelection(CGuiMenuStatic* menu) { return menu->m_selection; }
static inline int GetDriver(int player) { return (&lbl_80269DA4.m_unk10)[player]; }
// 0x800332D8
CGuiScreenChooseCharacter::CGuiScreenChooseCharacter(Scrooby::Screen* screen, CGuiEntity* parent, int id)
    : CGuiScreenBackground(screen, parent, id), m_unk44(true), m_unk45(false), m_buttonPage(0), m_row(0), m_col(0),
      m_homerMenuOpen(false), m_menu(0), m_unk12C(true), m_unk12D(false), m_timer(0), m_lastSelection(-1) {
    m_buttonPage = m_screen->GetPage(s_buttonPageName);
    m_txtChoose = m_buttonPage->GetText("txt_Choose");
    m_txtSedan = m_buttonPage->GetText("txt_Sedan");
    m_txtCB4H = m_buttonPage->GetText("txt_CB4H");
    m_homerMenu = m_buttonPage->GetLayer("HomerMenu");
    m_iconsCharacters = m_buttonPage->GetLayer("Icons_Characters");
    m_iconsLocked = m_buttonPage->GetLayer("Icons_Locked");
    m_sign = m_screen->GetPage("2ChusCha")->GetSprite("mspt_signtext");
    m_driverName = m_screen->GetPage("CharText")->GetText("mtxt_DriverName");
    m_vehicleName = m_screen->GetPage("CharText")->GetText("mtxt_VehicleName");
    m_acceptText = m_screen->GetPage("Icons")->GetText("Accept_Text");
    m_backText = m_screen->GetPage("Icons")->GetText("Back_Text");
    m_optionsText = m_screen->GetPage("Icons")->GetText("Options_Text");
    strcpy(m_names[0], "Homer");
    strcpy(m_names[1], "Bart");
    strcpy(m_names[2], "Marge");
    strcpy(m_names[3], "Lisa");
    strcpy(m_names[4], "Grampa");
    strcpy(m_names[5], "Willie");
    strcpy(m_names[6], "Krusty");
    strcpy(m_names[7], "Apu");
    strcpy(m_names[8], "Barney");
    strcpy(m_names[9], "Moe");
    strcpy(m_names[10], "Otto");
    strcpy(m_names[11], "Chief");
    strcpy(m_names[12], "Flander");
    strcpy(m_names[13], "MrPlow");
    strcpy(m_names[14], "Lovejoy");
    strcpy(m_names[15], "Snake");
    strcpy(m_names[16], "Frink");
    strcpy(m_names[17], "Holiday");
    strcpy(m_names[18], "Holiday");
    strcpy(m_names[19], "Holiday");
    strcpy(m_names[20], "Holiday");
}

// 0x80033668
CGuiScreenChooseCharacter::~CGuiScreenChooseCharacter() {
}

// 0x800336F0
void CGuiScreenChooseCharacter::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        if (message > 1 && message < 16) {
            if (lbl_80269DA4.fn_80017948(m_player) == -1) {
                if (m_player == 1) {
                    if (param1 != lbl_80269DA4.fn_80017948(0)) {
                        lbl_80269DA4.m_unk120[m_player] = param1;
                    } else {
                        return;
                    }
                }
            } else if (param1 != lbl_80269DA4.fn_80017948(m_player)) {
                return;
            }
            if (!UpdateSequencers()) {
                return;
            }
        }
        switch (message) {
        case 11:
            if (m_homerMenuOpen) {
                if (GetSelection(m_menu) == 0) {
                    OnSelect(0);
                } else {
                    OnSelect(21);
                }
                m_homerMenu->SetVisible(false);
                m_iconsCharacters->SetVisible(true);
                m_iconsLocked->SetVisible(true);
                delete m_menu;
                m_menu = 0;
                m_homerMenuOpen = false;
            } else if (m_unk124 && m_grid[m_row][m_col] == 0) {
                m_homerMenuOpen = true;
                m_homerMenu->SetVisible(true);
                m_iconsCharacters->SetVisible(false);
                m_iconsLocked->SetVisible(false);
                m_menu = new CGuiMenuStatic(this);
                m_menu->AddItem(m_txtSedan);
                m_menu->AddItem(m_txtCB4H);
                if (GetDriver(m_player) == 0) {
                    m_menu->SetSelection(0);
                } else {
                    m_menu->SetSelection(1);
                }
                fn_8006F3C8(0);
            } else {
                OnSelect(m_grid[m_row][m_col]);
            }
            break;
        case 8:
            if (m_homerMenuOpen) {
                m_homerMenu->SetVisible(false);
                m_iconsCharacters->SetVisible(true);
                m_iconsLocked->SetVisible(true);
                delete m_menu;
                m_menu = 0;
                m_homerMenuOpen = false;
                fn_8006F3C8(8);
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            fn_8006F3C8(1);
            if (!m_homerMenuOpen) {
                int* pos;
                int start;
                int step;
                int count;
                if (message == 2 || message == 4) {
                    pos = &m_row;
                    count = 3;
                } else {
                    pos = &m_col;
                    count = 6;
                }
                start = *pos;
                if (message == 2 || message == 5) {
                    step = -1;
                } else {
                    step = 1;
                }
                bool done = false;
                while (!done) {
                    *pos += step;
                    if (*pos < 0) {
                        *pos = count - 1;
                    }
                    if (*pos >= count) {
                        *pos = 0;
                    }
                    if (*pos == start) {
                        done = true;
                    } else {
                        int index = m_row * 6 + m_col;
                        if (m_grid[m_row][m_col] != -1 && m_icons[index] != 0 && m_icons[index]->IsVisible()) {
                            m_unk12C = true;
                            done = true;
                        }
                    }
                }
            }
            break;
        case 0: {
            int character = m_grid[m_row][m_col];
            Pulse(param1);
            if (!m_homerMenuOpen && m_unk12C) {
                m_unk12C = false;
                if (!m_unk45) {
                    fn_8004D060(&lbl_8026A2CC);
                    bool known = !IsHolidayCharacter(character) || lbl_80269DA4.IsUnlocked(character);
                    m_driverName->SetVisible(known);
                    bool hasVehicle = true;
                    if (m_unk124 && character == 0) {
                        hasVehicle = false;
                    }
                    m_vehicleName->SetVisible(known && hasVehicle);
                    if (known) {
                        m_driverName->SetIndex(character);
                        m_vehicleName->SetIndex(character);
                    }
                    if ((character == 13 || character == 8) && IsSelectable(character)) {
                        tColour black(0xFF000000);
                        m_acceptText->SetColour(black);
                        m_backText->SetColour(black);
                        m_optionsText->SetColour(black);
                        m_driverName->SetColour(black);
                        m_vehicleName->SetColour(black);
                    } else {
                        tColour white(0xFFFFFFFF);
                        m_acceptText->SetColour(white);
                        m_backText->SetColour(white);
                        m_optionsText->SetColour(white);
                        m_driverName->SetColour(white);
                        m_vehicleName->SetColour(white);
                    }
                    m_unk12D = IsSelectable(character);
                }
                if (m_unk12D) {
                    int clip;
                    if ((clip = character) == 0 && m_unk124) {
                        clip = 21;
                    }
                    fn_8004CE64(&lbl_8026A2CC, 1000);
                    fn_8004CE6C(&lbl_8026A2CC, clip, true);
                    m_unk12D = false;
                }
            }
            break;
        }
        }
    }
    if (m_menu) {
        m_menu->HandleMessage(message, param1, param2);
    }
    CGuiScreenBackground::HandleMessage(message, param1, param2);
}

// 0x80033F2C
bool CGuiScreenChooseCharacter::IsSelectable(int character) {
    if (lbl_80269DA4.fn_800183E0() == 10 && character == 21) {
        return true;
    }
    if (character >= 17) {
        return character != 26 && character == CGameSettings::GetHoliday();
    }
    if (lbl_80269DA4.IsUnlocked(character) || lbl_80269DA4.fn_80017A8C(0x40000000)) {
        return true;
    }
    return false;
}

// 0x80033FE8
// NONMATCHING: register allocation: the cell counter and the grid pointer swap registers (99%)
void CGuiScreenChooseCharacter::BuildGrid() {
    int i;
    InitIconPositions();
    std::list<int> lists[3];
    for (i = 0; i < 18; i++) {
        if (m_unk45) {
            if (i == 0) {
                lists[1].push_back(i);
            } else {
                lists[0].push_back(i);
            }
        } else if (i >= 17) {
            lists[2].push_back(i);
        } else if (IsSelectable(i)) {
            lists[0].push_back(i);
        } else {
            lists[1].push_back(i);
        }
    }
    if (m_unk44) {
        LayoutAll(lists);
    } else {
        LayoutSelectable(lists);
    }
    fn_8003484C();
    if (m_unk45) {
        fn_80032CAC(0);
        OnSelect(0);
    }
}

// 0x80034200
// NONMATCHING: the target keeps the list iterators in stack slots and reloads them around each call; ours stay in registers (90%)
void CGuiScreenChooseCharacter::LayoutAll(std::list<int>* lists) {
    int n = 0;
    for (int k = 0; k <= 2; k++) {
        for (std::list<int>::iterator it = lists[k].begin(); it != lists[k].end(); ++it) {
            int row = n / 6;
            int col = n % 6;
            int character = *it;
            int holiday;
            m_grid[row][col] = character;
            if (character >= 17) {
                int h = CGameSettings::GetHoliday();
                switch (h) {
                case 17:
                case 18:
                case 19:
                case 20:
                    holiday = h - 17;
                    break;
                case 26:
                    holiday = -1;
                    break;
                }
                m_grid[row][col] = h;
            }
            char* name = m_names[character];
            Scrooby::Sprite* icon = m_buttonPage->GetSprite(name);
            if (character >= 17 && icon && holiday >= 0) {
                icon->SetIndex(holiday);
            }
            char buf[24];
            sprintf(buf, "L%s", name);
            Scrooby::Sprite* locked = m_buttonPage->GetSprite(buf);
            Scrooby::Sprite* shown;
            Scrooby::Sprite* hidden;
            if (k == 0 || (k == 2 && lbl_80269DA4.IsUnlocked(character))) {
                shown = icon;
                hidden = locked;
            } else {
                shown = locked;
                hidden = icon;
            }
            if (shown) {
                shown->SetVisible(true);
                ToDrawable(*shown).SetPosition(s_iconX + col * s_iconDX, s_iconY + row * s_iconDY);
            }
            m_icons[n] = ToDrawable(shown);
            if (hidden) {
                hidden->SetVisible(false);
            }
            n++;
        }
    }
    m_count = lists[0].size();
}

// 0x80034474
// NONMATCHING: same as LayoutAll: the target keeps the list iterators in memory (91%)
void CGuiScreenChooseCharacter::LayoutSelectable(std::list<int>* lists) {
    char buf[24];
    int n = 0;
    for (std::list<int>::iterator it = lists[1].begin(); it != lists[1].end(); ++it) {
        int row = n / 6;
        int col = n % 6;
        int character = *it;
        m_grid[row][col] = character;
        char* name = m_names[character];
        Scrooby::DrawableCC* icon = ToDrawable(m_buttonPage->GetSprite(name));
        sprintf(buf, "L%s", name);
        Scrooby::DrawableCC* locked = ToDrawable(m_buttonPage->GetSprite(buf));
        if (icon) {
            icon->SetVisible(true);
            icon->SetPosition(s_iconX + col * s_iconDX, s_iconY + row * s_iconDY);
        }
        m_icons[n] = icon;
        if (locked) {
            locked->SetVisible(false);
        }
        n++;
    }
    for (int k = 0; k <= 2; k++) {
        if (k != 1) {
            for (std::list<int>::iterator it = lists[k].begin(); it != lists[k].end(); ++it) {
                char* name = m_names[*it];
                Scrooby::DrawableCC* icon = ToDrawable(m_buttonPage->GetSprite(name));
                sprintf(buf, "L%s", name);
                Scrooby::DrawableCC* locked = ToDrawable(m_buttonPage->GetSprite(buf));
                if (icon) {
                    icon->SetVisible(false);
                }
                if (locked) {
                    locked->SetVisible(false);
                }
            }
        }
    }
    for (; n < 18; n++) {
        m_grid[n / 6][n % 6] = 26;
        m_icons[n] = 0;
    }
    m_count = lists[1].size();
}

// 0x8003484C
// NONMATCHING: the target's frame is 0x30 bigger (an extra iterator/temporary from the set find inline); the code is otherwise the same (96%)
void CGuiScreenChooseCharacter::fn_8003484C() {
    int firstRow = -1;
    int firstCol = -1;
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 6; col++) {
            bool usable = true;
            if (m_icons[row * 6 + col] != 0) {
                int character = m_grid[row][col];
                std::set<int>::iterator end = m_excluded.end();
                if (m_excluded.find(character) != end) {
                    m_icons[row * 6 + col]->SetVisible(false);
                    usable = false;
                }
            }
            if (usable && firstRow == -1) {
                firstRow = row;
                firstCol = col;
            }
        }
    }
    std::set<int>::iterator end = m_excluded.end();
    if (m_excluded.find(m_grid[m_row][m_col]) != end) {
        m_row = firstRow;
        m_col = firstCol;
    }
}

// 0x8003498C
void CGuiScreenChooseCharacter::InitIconPositions() {
    if (!s_iconPositionsKnown) {
        s_iconPositionsKnown = true;
        int x;
        int y;
        ((Scrooby::DrawableCC*)(Scrooby::Drawable*)m_buttonPage->GetSprite(s_homer))->GetPosition(x, y);
        s_iconX = x;
        s_iconY = y;
        int x2;
        int y2;
        ((Scrooby::DrawableCC*)(Scrooby::Drawable*)m_buttonPage->GetSprite(s_bart))->GetPosition(x2, y2);
        s_iconDX = x2 - x;
        ((Scrooby::DrawableCC*)(Scrooby::Drawable*)m_buttonPage->GetSprite(s_krusty))->GetPosition(x2, y2);
        s_iconDY = y2 - y;
    }
}

// 0x80034AB8
void CGuiScreenChooseCharacter::Pulse(int elapsed) {
    int selection = m_row * 6 + m_col;
    rmt::Matrix identity;
    identity.Identity();
    m_timer += elapsed;
    if (m_lastSelection != -1 && m_lastSelection != selection) {
        if (m_icons[m_lastSelection]) {
            m_icons[m_lastSelection]->SetTransform(identity);
        }
        m_timer = 500;
    }
    m_lastSelection = selection;
    float t = (float)(m_timer % 1000) / 1000.0f;
    float pulse = (1.3f - 1.0f) * fn_801034A4(3.1415927f * t);
    float scale = 1.0f + pulse;
    int width;
    int height;
    m_icons[m_lastSelection]->GetBoundingBoxSize(width, height);
    m_icons[m_lastSelection]->SetTransform(identity);
    m_icons[m_lastSelection]->Translate(-width / 2, -height / 2);
    m_icons[m_lastSelection]->Scale(scale);
    m_icons[m_lastSelection]->Translate(width / 2, height / 2);
}

// 0x80034CA8
// NONMATCHING: register allocation: the loop counter and the `new` result swap registers (99%)
void CGuiScreenChooseCharacter::AnimateIconsIn() {
    int n = 0;
    for (int i = 0; i < 18; i++) {
        if (m_icons[i]) {
            if (i < m_count || (i >= 17 && lbl_80269DA4.IsUnlocked(i))) {
                m_icons[i]->Scale(0.0f);
                CGuiSequencer* sequencer = new CGuiSequencer(this);
                CGuiSequencerStep* step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], n * 25, sequencer);
                step->Scale(0.0f, 0.0f, 0.0f, 0.0f);
                sequencer->AddStep(step);
                step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], 46, sequencer);
                step->Scale(0.0f, 1.25f, 0.0f, 1.25f);
                sequencer->AddStep(step);
                step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], 23, sequencer);
                step->Scale(1.25f, 1.0f, 1.25f, 1.0f);
                sequencer->AddStep(step);
                AddSequencer(sequencer);
                n++;
            } else {
                rmt::Matrix identity;
                identity.Identity();
                m_icons[i]->SetTransform(identity);
            }
        }
    }
}

// 0x80034E6C
// NONMATCHING: register allocation: the loop counter and the `new` result swap registers (98%)
void CGuiScreenChooseCharacter::AnimateIconsOut() {
    for (int i = 0; i < 18; i++) {
        if (m_icons[i]) {
            CGuiSequencer* sequencer = new CGuiSequencer(this);
            CGuiSequencerStep* step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], 70, sequencer);
            step->Scale(1.0f, 0.0f, 1.0f, 0.0f);
            sequencer->AddStep(step);
            AddSequencer(sequencer);
        }
    }
}

// 0x80034F2C
// NONMATCHING: register allocation: the loop counter and the `new` result swap registers (99%)
void CGuiScreenChooseCharacter::fn_80034F2C() {
    int n = 0;
    for (int i = 0; i < 18; i++) {
        if (m_icons[i]) {
            if (i < m_count || (i >= 17 && lbl_80269DA4.IsUnlocked(i))) {
                CGuiSequencer* sequencer = new CGuiSequencer(this);
                CGuiSequencerStep* step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], 70, sequencer);
                step->Scale(1.0f, 0.0f, 1.0f, 0.0f);
                sequencer->AddStep(step);
                step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], n * 25, sequencer);
                step->Scale(0.0f, 0.0f, 0.0f, 0.0f);
                sequencer->AddStep(step);
                step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], 46, sequencer);
                step->Scale(0.0f, 1.25f, 0.0f, 1.25f);
                sequencer->AddStep(step);
                step = new CGuiSequencerStep((Scrooby::Drawable*)m_icons[i], 23, sequencer);
                step->Scale(1.25f, 1.0f, 1.25f, 1.0f);
                sequencer->AddStep(step);
                AddSequencer(sequencer);
                n++;
            }
        }
    }
}

// 0x800350FC
void CGuiScreenChooseCharacter::Exclude(int character) {
    switch (character) {
    case 0:
    case 13:
    case 21:
        m_excluded.insert(0);
        m_excluded.insert(13);
        m_excluded.insert(21);
        break;
    case 1:
    case 17:
        m_excluded.insert(1);
        m_excluded.insert(17);
        break;
    case 2:
    case 18:
        m_excluded.insert(2);
        m_excluded.insert(18);
        break;
    case 7:
    case 19:
        m_excluded.insert(7);
        m_excluded.insert(19);
        break;
    case 6:
    case 20:
        m_excluded.insert(6);
        m_excluded.insert(20);
        break;
    case 26:
        m_excluded.clear();
        break;
    default:
        m_excluded.insert(character);
        break;
    }
}

// 0x8003522C
void CGuiScreenChooseCharacter::Reset() {
    lbl_8026A1E4.m_unk28 = true;
    m_unk12C = true;
    m_unk12D = false;
    m_unk124 = lbl_80269DA4.fn_800183E0() == 10;
    m_homerMenuOpen = false;
    m_menu = 0;
    m_homerMenu->SetVisible(false);
    m_iconsCharacters->SetVisible(true);
    m_iconsLocked->SetVisible(true);
    m_excluded.clear();
    BuildGrid();
    SetPlayer(0);
    AnimateIconsIn();
    CGuiScreenBackground::Reset();
    SelectCharacterOf(0);
}

// 0x80035340
void CGuiScreenChooseCharacter::SelectCharacterOf(int player) {
    if ((&lbl_80269DA4.m_unk10)[player] == 26) {
        m_row = 0;
        m_col = 0;
    } else {
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 6; col++) {
                if (m_grid[row][col] == (&lbl_80269DA4.m_unk10)[player]) {
                    m_row = row;
                    m_col = col;
                    break;
                }
            }
        }
    }
    fn_8003484C();
}

// 0x800353DC
void CGuiScreenChooseCharacter::Show() {
    CGuiScreenBackground::Show();
}

// 0x800353FC
void CGuiScreenChooseCharacter::Hide() {
    tColour white(0xFFFFFFFF);
    m_acceptText->SetColour(white);
    m_backText->SetColour(white);
    m_optionsText->SetColour(white);
    m_driverName->SetColour(white);
    m_vehicleName->SetColour(white);
    if (m_menu) {
        delete m_menu;
        m_menu = 0;
    }
    fn_8004D060(&lbl_8026A2CC);
    AnimateIconsOut();
    CGuiScreenBackground::Hide();
}

// 0x80035520
void CGuiScreenChooseCharacter::SetPlayer(int player) {
    m_player = player;
    m_row = 0;
    m_col = 0;
}

// 0x80035534
void CGuiScreenChooseCharacter::SetUnk12C(bool value) {
    m_unk12C = value;
}

// ---------------------------------------------------------------------------------------------
// CGuiScreenChooseCharacterDemo

// 0x8003553C
CGuiScreenChooseCharacterDemo::CGuiScreenChooseCharacterDemo(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenChooseCharacter(screen, parent, 7) {
    m_waiting = false;
    lbl_802A8E25 = false;
}

// 0x800355A0
void CGuiScreenChooseCharacterDemo::OnSelect(int character) {
}

// 0x800355A4
void CGuiScreenChooseCharacterDemo::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 0:
        if (m_waiting) {
            m_waitTime -= param1;
            if (m_waitTime < 0) {
                Advance();
            }
        }
        break;
    }
    if (message <= 1 || message >= 16) {
        CGuiScreenChooseCharacter::HandleMessage(message, param1, param2);
    }
}

// 0x80035648
void CGuiScreenChooseCharacterDemo::Reset() {
    lbl_80269D84.AddListener(this, 0x40, 0);
    m_sign->SetIndex(3);
    CGuiScreenChooseCharacter::Reset();
    fn_80032CAC(0);
    m_waiting = false;
    bool found = false;
    m_row = 0;
    m_col = 0;
    int index = m_row * 6 + m_col;
    if (m_grid[m_row][m_col] != -1 && m_icons[index] != 0 && m_icons[index]->IsVisible()) {
        found = IsSelectable(m_grid[m_row][m_col]);
        if (found) {
            m_unk12C = true;
        }
    }
    if (!found) {
        Advance();
    }
}

// 0x80035784
void CGuiScreenChooseCharacterDemo::Show() {
    if (lbl_802A8E25) {
        m_parent->HandleMessage(0x1E, lbl_802A0ED0, 0);
        lbl_802A8E25 = false;
    } else {
        CGuiScreenChooseCharacter::Show();
    }
}

// 0x800357DC
void CGuiScreenChooseCharacterDemo::Hide() {
    CGuiScreenChooseCharacter::Hide();
    lbl_80269D84.RemoveAll(this);
}

// 0x8003591C
// NONMATCHING: register allocation: two registers swap in the cell visibility test (99%)
void CGuiScreenChooseCharacterDemo::Advance() {
    bool done = false;
    m_waiting = false;
    while (!done) {
        int col = m_col;
        int row = m_row;
        m_col = col + 1;
        if (m_col >= 6) {
            m_col = 0;
            m_row++;
        }
        if (m_row >= 3) {
            m_row = 0;
            lbl_80269D84.TriggerEvent(0x3C, 0);
            return;
        }
        if (row == m_row && col == m_col) {
            done = true;
        } else {
            int index = m_row * 6 + m_col;
            if (m_grid[m_row][m_col] != -1 && m_icons[index] != 0 && m_icons[index]->IsVisible()) {
                done = IsSelectable(m_grid[m_row][m_col]);
                if (done) {
                    m_unk12C = true;
                }
            }
        }
    }
}

// 0x80035A74
void CGuiScreenChooseCharacterDemo::HandleEvent(int id, void* data, unsigned int userData) {
    if (id == 0x40) {
        m_waiting = true;
        m_waitTime = 3000;
    }
}

// 0x80035A90
CGuiScreenChooseCharacterDemo::~CGuiScreenChooseCharacterDemo() {
}

// @rename 0x80035B30 __sinit_CGuiScreenChooseCharacter_cpp

// Weak functions of this TU, emitted after __sinit (provisional unit
// CGuiScreenChooseCharacterSinglePlayer.cpp, 0x80035B80-0x8003623C).
// @rename 0x80035B80 @6712@HandleEvent__29CGuiScreenChooseCharacterDemoFiPvUi
// @rename 0x80035B88 @6712@__dt__29CGuiScreenChooseCharacterDemoFv
// @rename 0x80035B90 __dt__Q23std24__tree<i,Q23std7less<i>>Fv
// @rename 0x80035BF4 __ct__Q33std24__tree<i,Q23std7less<i>>8iteratorFPQ23std16__tree_node_base
// @rename 0x80035BFC destroy__Q23std24__tree<i,Q23std7less<i>>FPQ33std24__tree<i,Q23std7less<i>>4node
// @rename 0x80035D60 find<i>__Q23std24__tree<i,Q23std7less<i>>FRCi
// @rename 0x80035DD4 clear__Q23std24__tree<i,Q23std7less<i>>Fv
// @rename 0x80035EAC insert__Q23std24__tree<i,Q23std7less<i>>FRCi
// @rename 0x80035F68 __ct__Q23std24__tree<i,Q23std7less<i>>FRCQ23std7less<i>RCQ23std16__tree_allocator
// @rename 0x80035F90 create_node__Q23std24__tree<i,Q23std7less<i>>FPQ23std16__tree_node_basebbRCi
// @rename 0x80036094 clear__Q23std28list<i,Q23std12allocator<i>>Fv
// @rename 0x8003610C insert__Q23std28list<i,Q23std12allocator<i>>FQ33std28list<i,Q23std12allocator<i>>8iteratorRCi
// @rename 0x800361E4 __ct__Q23std28list<i,Q23std12allocator<i>>FRCQ23std12allocator<i>
// @rename 0x80036214 SetUnk44__25CGuiScreenChooseCharacterFb
// @rename 0x8003621C SetUnk45__25CGuiScreenChooseCharacterFb
// @rename 0x80036224 GetTitle__25CGuiScreenChooseCharacterFv
// CGuiScreenBackground (vtable slots and methods of a known class)
// @rename 0x80032230 __ct__20CGuiScreenBackgroundFPQ27Scrooby6ScreenP10CGuiEntityi
// @rename 0x800324BC __dt__20CGuiScreenBackgroundFv
// @rename 0x80032558 HandleMessage__20CGuiScreenBackgroundFiUiUi
// @rename 0x80032834 Reset__20CGuiScreenBackgroundFv
// @rename 0x80032B34 Show__20CGuiScreenBackgroundFv
// @rename 0x80032B38 Hide__20CGuiScreenBackgroundFv
// @rename 0x80032CAC fn_80032CAC__20CGuiScreenBackgroundFi
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
