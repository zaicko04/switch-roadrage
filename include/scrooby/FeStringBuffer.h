#ifndef SCROOBY_FESTRINGBUFFER_H
#define SCROOBY_FESTRINGBUFFER_H

// FeStringBuffer: Scrooby's growable char string (real name unknown; the stand-in name used by the
// Fe* headers is kept). Heap buffer allocated on the Scrooby heap lbl_802A4D4C through
// fn_8011DE6C, capacity grown to at least m_grow (16) bytes.
// TU src/scrooby/FeStringBuffer.cpp: .text 0x8011C720-0x8011D2F0, .sdata 0x802A4CE8 (""). No vtable, 0x10 bytes.

// Case-insensitive strcmp (1, -1 or 0), 0x8011D7F8 (scrooby/FeString.cpp).
extern "C" int fn_8011D7F8(const char* a, const char* b);

class FeStringBuffer {
public:
    FeStringBuffer();                                   // 0x8011C720
    ~FeStringBuffer();                                  // 0x8011C780
    FeStringBuffer(const char* str);                    // 0x8011C7CC
    FeStringBuffer(const FeStringBuffer& other);        // 0x8011C850
    FeStringBuffer& operator=(const FeStringBuffer& other); // 0x8011C8B4
    FeStringBuffer& operator=(const char* str);         // 0x8011C92C
    void Grow(unsigned int length);                     // 0x8011C9A4 (room for length chars + 0)
    FeStringBuffer& operator+=(const FeStringBuffer& other); // 0x8011CA2C
    FeStringBuffer& Append(const char* str);            // 0x8011CADC
    FeStringBuffer& operator+=(char c);                 // 0x8011CB94
    bool operator==(const FeStringBuffer& other) const; // 0x8011CC54
    bool operator==(const char* str) const;             // 0x8011CCA0
    bool operator!=(const char* str) const;             // 0x8011CCE0
    char* At(int index) const;                          // 0x8011CD2C
    int Length() const;                                 // 0x8011CD38
    void Reserve(unsigned int length);                  // 0x8011CD40 (same code as Grow)
    char* GetBuffer();                                  // 0x8011CDC8
    const char* c_str() const;                          // 0x8011CDD0
    FeStringBuffer SubString(int start, int length) const; // 0x8011CDD8
    // Returns the text before the first `delimiter` and removes it (and the delimiter) from this
    // string; without a delimiter the whole string is returned and this one becomes empty.
    FeStringBuffer Token(char delimiter);               // 0x8011CECC
    bool Contains(char c) const;                        // 0x8011D050
    bool EqualsNoCase(const char* str) const;           // 0x8011D094
    void Replace(const FeStringBuffer& from, const FeStringBuffer& to); // 0x8011D0F4 (all)
    void ToUpper();                                     // 0x8011D298

    char* m_buffer;          // 0x0
    unsigned int m_length;   // 0x4
    unsigned int m_capacity; // 0x8
    unsigned int m_grow;     // 0xC
};

#endif
