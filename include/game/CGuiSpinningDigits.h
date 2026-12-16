#ifndef GAME_CGUISPINNINGDIGITS_H
#define GAME_CGUISPINNINGDIGITS_H

// The CGuiSpinningDigits TU (.text 0x80048E68-0x800496CC): a number drawn with a row of ten
// sprites ("<format>%d", digit 0 rightmost); changed digits spin through random digits for a
// while before settling (one CGuiSequencer per digit, owned by the window).
//
// This header supersedes the CGuiSpinningDigits stand-ins of the screen headers (guard
// GAME_CGUISPINNINGDIGITS_TODO_GUISCR): include it before them.
#define GAME_CGUISPINNINGDIGITS_TODO_GUISCR

class CGuiWindow;
namespace Scrooby {
class Page;
}

// vtable 0x8020ABAC. size 0x50
class CGuiSpinningDigits {
public:
    enum {
        kNumDigits = 10,
        kBlank = -1,       // hidden sprite
        kSpinFirst = 10,   // sprite frames 10-19: spinning digit (meaning guessed)
        kMinus = 20,       // sprite frame 20 (meaning guessed)
        kSeparator = 22    // sprite frame 22: thousands separator
    };

    CGuiSpinningDigits(CGuiWindow* owner, Scrooby::Page* page, const char* format); // 0x80048E68
    virtual ~CGuiSpinningDigits();                                                   // 0x80048F3C
    virtual void Reset();                                     // 0x80048F88
    virtual void SetValue(int value);                         // 0x80048FBC
    virtual void SetDuration(int time) { m_duration = time; } // weak, 0x80044C38
    virtual void SetValue(int value, bool immediate);         // 0x80048FEC
    virtual bool IsSpinning();                                // 0x800495FC

    CGuiWindow* m_owner;          // 0x4
    Scrooby::Page* m_page;        // 0x8
    char m_format[0x18];          // 0xC
    int m_digits[kNumDigits];     // 0x24 (sprite frame per position, kBlank when hidden)
    int m_duration;               // 0x4C (spin time in ms)
};

// Maps a sprite position to its decimal digit index, skipping the separator positions
// (every fourth one, which give -1). 0x8004964C
int GetDigitIndex(int position);

#endif
