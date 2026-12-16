#ifndef GAME_CNAMEENTRY_H
#define GAME_CNAMEENTRY_H

// Also the guard of the CNameEntry stand-in in game/CGuiScreenHighScores.h, so that one is
// skipped when this header comes first.
#ifndef GAME_CNAMEENTRY_TODO_GUISCR
#define GAME_CNAMEENTRY_TODO_GUISCR

// On-screen position of a key of the name entry grid (returned packed in one word).
struct CNameEntryPos {
    short x; // 0x0
    short y; // 0x2
};

// Name entry grid: a cursor over the letters "A".."Z" in rows of 11 (row 2 holds "W".."Z";
// row 3 holds the "delete" (column 0) and "end" (column 1) keys) and the name being typed.
// size 0xC
class CNameEntry {
public:
    CNameEntry();
    ~CNameEntry();
    void MoveLeft();  // the four Move* names are guesses; MoveLeft actually steps a row down
    void MoveUp();
    void MoveDown();
    void MoveRight();
    int GetCursorPos(); // a CNameEntryPos packed in one word
    bool Select();      // types the letter under the cursor, or deletes one
    void SetName(const char* name);

    short m_row;    // 0x0
    short m_col;    // 0x2
    char* m_name;   // 0x4 (new char[0x101])
    short m_length; // 0x8
    short m_maxLen; // 0xA
};

#endif
#endif
