#ifndef SCROOBY_FESTRING_H
#define SCROOBY_FESTRING_H

// FeString: the 8-byte UTF-16 string Scrooby passes by value (text bible strings, FeText).
// Real name unknown. Buffer of UnicodeChar on the Scrooby heap lbl_802A4D4C (fn_8011DE6C),
// freed with FeAllocatesMemory::operator delete (fn_8011DE4C); 0-terminated.
// TU .text 0x8011D2F0-0x8011D7F8 (inside the provisional unit game/AsyncFileLoader.cpp; no data).
// Created by the FeText worker; taken over by the owner of game/AsyncFileLoader.cpp.

#include "scrooby/UnicodeChar.h"

class FeString {
public:
    FeString();                                     // 0x8011D2F0
    FeString(const FeString& other);                // 0x8011D300
    ~FeString();                                    // 0x8011D344
    FeString& operator=(const FeString& other);     // 0x8011D398
    void Append(const UnicodeChar& c);              // 0x8011D474
    void Clear();                                   // 0x8011D57C
    const char* c_str() const;                      // 0x8011D5B4 (the UnicodeChar data)
    int Length() const;                             // 0x8011D5BC (characters before the 0)
    void Set(const char* string, int length = -1);  // 0x8011D634 (ASCII copy; -1 = strlen)
    void SetUnicode(const char* text, int size);    // 0x8011D734 (big-endian UTF-16; size in
                                                    // bytes, -1 = 0-terminated)

    FeString& operator=(const char* string) {
        Set(string);
        return *this;
    }

    UnicodeChar* m_data; // 0x0
    int m_capacity;      // 0x4 (in characters)
};

#endif
