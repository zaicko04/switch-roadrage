#ifndef GAME_TEXTBIBLE_H
#define GAME_TEXTBIBLE_H

// The localised string tables (UI text and destination names) for the five PAL languages,
// selected by CGameSettings::GetLanguage() (1 English, 2 French, 3 German, 4 Italian,
// 5 Spanish; anything else falls back to English). Stateless; the global instance is
// lbl_8027ADAC.

// The global instance (.bss 0x8027ADAC). It is declared while the class is still incomplete, as
// the original did: CW then addresses it with lis/addi instead of through .sbss (@sda21).
class TextBible;
extern "C" TextBible lbl_8027ADAC;

class TextBible {
public:
    TextBible();
    ~TextBible();
    void fn_800C91BC();
    const char* GetString(int id);          // 0x800C91C0
    const char* GetDestinationName(int id); // 0x800C9288
};

#endif
