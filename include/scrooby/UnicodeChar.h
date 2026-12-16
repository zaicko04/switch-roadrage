#ifndef SCROOBY_UNICODECHAR_H
#define SCROOBY_UNICODECHAR_H

// UnicodeChar: one UTF-16 character of a Scrooby string (scrooby/FeString.h), stored big-endian
// (high byte first). Real name unknown. No vtable, 2 bytes, trivial copy constructor.
// TU .text 0x8011C5D0-0x8011C720 (inside the provisional unit game/AsyncFileLoader.cpp; no data).

class UnicodeChar {
public:
    UnicodeChar();                                   // 0x8011C5D0 (0)
    UnicodeChar(unsigned char low, unsigned char high); // 0x8011C5E0
    UnicodeChar(int c);                              // 0x8011C5EC
    UnicodeChar& operator=(const UnicodeChar& other); // 0x8011C5FC
    bool operator==(const UnicodeChar& other) const; // 0x8011C610
    bool operator!=(const UnicodeChar& other) const; // 0x8011C670
    bool operator<(const UnicodeChar& other) const;  // 0x8011C6DC (low byte first)

#ifdef PORT
    // Low byte first: arrays of these are handed to pure3d as native unsigned short strings
    // (FeText -> tTextString, the font's character set), which on GameCube means big-endian.
    unsigned char m_low;  // 0x0
    unsigned char m_high; // 0x1
#else
    unsigned char m_high; // 0x0
    unsigned char m_low;  // 0x1
#endif
};

#endif
