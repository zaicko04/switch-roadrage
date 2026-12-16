#ifndef GAME_CGUISCREENCREDITS_H
#define GAME_CGUISCREENCREDITS_H

#include "game/CGuiScreen.h"
#include "msl/list"

// TODO(header): text file stream (pure3d; constructor 0x801482F0 is tFile(const char*, bool)).
// Only the virtual slots the credits screen uses.
#ifndef GAME_TFILESTREAM_TODO_GUISCR
#define GAME_TFILESTREAM_TODO_GUISCR
class tFileStream {
public:
    tFileStream(const char* name, bool sync); // 0x801482F0
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual bool IsEof(); // +0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual char GetChar(); // +0x20
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void Open();    // +0x54 (meaning guessed)
    virtual void Release(); // +0x58 (frees the stream)

    unsigned char m_pad4[0x70];
};
#endif
// end TODO(header)

// The credits screen (vtable 0x80209148). Plays "credits.txt", a script of commands:
//   \L <sound>                   logo
//   \C <text>                    caption (then the next command runs at once)
//   \T <sound>, lines..., \E     up to 12 centred text lines
//   \P <count> <sound> <group>   <count> people: picture, name, title, subtitle lines each
//   \B                           blank pause
// Every shown element fades in (FadeIn) and out (FadeOut) through sequencers.
// size 0x630
class CGuiScreenCredits : public CGuiScreen {
public:
    CGuiScreenCredits(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiScreenCredits();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();

    bool NextCommand();
    void ShowLogo(const char* sound);
    void ShowCaption(const char* text);
    void ShowLines(const char* sound);
    void ShowPeople(char* args);
    void ShowBlank();
    void FadeIn();
    void FadeOut();
    void Clear();
    void HideAll();
    void OpenScript();
    void CloseScript();
    bool ReadLine(char* buf, int size);

    Scrooby::Page* m_page;                 // 0x38
    Scrooby::Sprite* m_logo;               // 0x3C
    Scrooby::Text* m_caption;              // 0x40
    Scrooby::Text* m_groupHigh;            // 0x44
    Scrooby::Text* m_groupLow;             // 0x48
    Scrooby::Layer* m_pictureLayer;        // 0x4C
    Scrooby::Text* m_lines[12];            // 0x50
    Scrooby::Group* m_groups[6];           // 0x80 (one per group size)
    Scrooby::Text* m_names16[6][6];        // 0x98
    Scrooby::Text* m_names13[6][6];        // 0x128
    Scrooby::Text* m_names13DL1[6][6];     // 0x1B8
    Scrooby::Text* m_names13DL2[6][6];     // 0x248
    Scrooby::Text* m_titles[6][6];         // 0x2D8
    Scrooby::Text* m_titlesSm1[6][6];      // 0x368
    Scrooby::Text* m_titlesSm2[6][6];      // 0x3F8
    Scrooby::Sprite* m_pictures[6][6];     // 0x488
    int m_creditsState;                    // 0x518 (0 fading out, 1 fading in, 2 blank, 3 hold, 4 done)
    tFileStream* m_script;                 // 0x51C
    std::list<Scrooby::Drawable*> m_shown; // 0x520
    int m_timer;                           // 0x52C
    char m_sound[256];                     // 0x530
};

#endif
