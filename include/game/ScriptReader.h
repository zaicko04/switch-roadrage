#ifndef GAME_SCRIPTREADER_H
#define GAME_SCRIPTREADER_H

// Text script tokenizer (mission scripts: tScriptLoader::Process). Its code opens the
// CPrimGroupShadow unit (src/game/CPrimGroupShadow.cpp, .text 0x800BC38C-0x800BCAA8); the
// real class name is unknown (no vtable, no RTTI). Size 0x2C.
// Tokens are separated by anything but letters, digits and _ + - { } / . : \;
// "//" and "#" start a comment that runs to the end of the line.

class tFile;

class ScriptReader {
public:
    ScriptReader(tFile* file);
    ~ScriptReader();
    void Reset();
    bool Next();
    bool Find(const char* token);
    int GetToken(char* buf, int size);
    bool IsSeparator(char c);
    bool IsComment();
    int Count(const char* token);
    bool Save();
    bool Restore();
    bool More() const { return m_pos < m_count; }

    char* m_buf;      // 0x0 the whole file
    int m_count;      // 0x4 file length
    int m_pos;        // 0x8 start of the current token (-1 before the first)
    int m_tokLen;     // 0xC length of the current token
    int m_line;       // 0x10
    int m_depth;      // 0x14 { } nesting depth
    bool m_saved;     // 0x18 a position is saved (Save/Restore)
    int m_savedPos;   // 0x1C
    int m_savedLen;   // 0x20
    int m_savedLine;  // 0x24
    int m_savedDepth; // 0x28
};

#endif
