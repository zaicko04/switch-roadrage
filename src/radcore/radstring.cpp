// UNIT-NOTE: radcore radString TU: .text 0x801E29A8-0x801E33B0, .data 0x80265548-0x802656B8,
// .sdata 0x802A82B0-0x802A82D0 (+ RTTI 0x802A8288-0x802A82B0).
#include "radcore/radstring.h"
#include "radcore/ref.hpp"

extern "C" {
unsigned long strlen(const char* s);
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
int strcmp(const char* a, const char* b);
char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy
int sprintf(char* buffer, const char* format, ...);
extern unsigned char lbl_801FE5F8[256]; // __lower_map
extern unsigned char lbl_801FE6F8[256]; // __upper_map
}

static inline int radToLower(int c) {
    return c == -1 ? -1 : (int)lbl_801FE5F8[(unsigned char)c];
}

static inline int radToUpper(int c) {
    return c == -1 ? -1 : (int)lbl_801FE6F8[(unsigned char)c];
}

// 0x801E29A8
void fn_801E29A8(IRadString** string, radMemoryAllocator allocator) {
    *string = new (allocator) radString;
}

// 0x801E29F0
radString::radString() : radRefCount(1), m_pString(0) {}

// 0x801E2A50
// radStringMatch. Wildcard match: '*' matches any run of characters, '?' any one character.
bool fn_801E2A50(const char* string, const char* pattern) {
    for (;;) {
        int p = *pattern;
        int s = *string;
        if (p == 0) {
            if (s == 0) {
                return true;
            }
            return false;
        }
        if (s == 0 && p != '*') {
            return false;
        }
        if (p == '*') {
            if (pattern[1] == 0) {
                return true;
            }
            for (;;) {
                int unused; // frame filler (the original reserves 8 more bytes; source unknown)
                if (fn_801E2A50(string, pattern + 1)) {
                    return true;
                }
                if (*string == 0) {
                    return false;
                }
                string++;
            }
        }
        if (p == '?') {
            pattern++;
            string++;
        } else {
            if (s != p) {
                return false;
            }
            pattern++;
            string++;
        }
    }
}

// 0x801E2B44
void radString::AddRef() {
    radRefCount::AddRef();
}

// 0x801E2B54
void radString::Release() {
    radRefCount::Release();
}

// 0x801E2BB0
bool radString::Equals(IRadString* string) {
    if (string != 0) {
        return Equals(string->GetChars());
    }
    return false;
}

// 0x801E2C14
bool radString::Equals(const char* string) {
    if (string != 0) {
        if (m_pString != 0) {
            return strcmp(m_pString, string) == 0;
        }
    } else if (m_pString == 0) {
        return true;
    }
    return false;
}

// 0x801E2C70
void radString::Copy(IRadString* string) {
    if (string != 0 && string != this) {
        Copy(string->GetChars());
    }
}

// 0x801E2CD4
void radString::Copy(const char* string) {
    if (m_pString != 0) {
        fn_801D1508(m_thisAllocator, m_pString);
        m_pString = 0;
    }
    if (string != 0) {
        m_pString = (char*)fn_801D1564(GetThisAllocator(), strlen(string) + 1);
        strcpy(m_pString, string);
    }
}

// 0x801E2D54
const char* radString::GetChars() {
    return m_pString;
}

// 0x801E2D5C
void radString::GetChars(char* buffer, unsigned int size) {
    if (buffer != 0 && size != 0) {
        if (m_pString != 0) {
            fn_80100E74(buffer, m_pString, size);
        } else {
            buffer[0] = 0;
        }
    }
}

// 0x801E2DAC
unsigned int radString::GetLength() {
    if (m_pString != 0) {
        return strlen(m_pString);
    }
    return 0;
}

// 0x801E2DE0
void radString::Append(bool value) {
    Append(value ? "true" : "false");
}

// 0x801E2E20
void radString::Append(float value) {
    char buffer[64];
    sprintf(buffer, "%f", value);
    Append(buffer);
}

// 0x801E2E70
void radString::Append(long value) {
    Append((unsigned int)value);
}

// 0x801E2E9C
void radString::Append(char value) {
    char buffer[2];
    buffer[0] = value;
    buffer[1] = 0;
    Append(buffer);
}

// 0x801E2ED8
void radString::Append(int value) {
    char buffer[256];
    sprintf(buffer, "%d", value);
    Append(buffer);
}

// 0x801E2F2C
void radString::Append(unsigned int value) {
    Append((int)value);
}

// 0x801E2F58
void radString::Append(const char* string) {
    if (string != 0) {
        if (m_pString == 0) {
            m_pString = (char*)fn_801D1564(GetThisAllocator(), strlen(string) + 1);
            strcpy(m_pString, string);
        } else {
            char* newString = (char*)fn_801D1564(GetThisAllocator(),
                                                  strlen(string) + strlen(m_pString) + 1);
            strcpy(newString, m_pString);
            strcat(newString, string);
            fn_801D148C(m_pString);
            m_pString = newString;
        }
    }
}

// 0x801E3010
void radString::Append(IRadString* string) {
    if (string != 0) {
        Append(string->GetChars());
    }
}

// 0x801E306C
void radString::ToLower() {
    if (m_pString != 0) {
        for (char* p = m_pString; *p != 0; p++) {
            *p = radToLower(*p);
        }
    }
}

// 0x801E30C4
void radString::ToUpper() {
    if (m_pString != 0) {
        for (char* p = m_pString; *p != 0; p++) {
            *p = radToUpper(*p);
        }
    }
}

// 0x801E311C
void radString::Indent(unsigned int spaces) {
    if (m_pString != 0) {
        ref<IRadString> indented;
        fn_801E29A8(indented.Address(), m_thisAllocator);
        if (indented != 0) {
            unsigned int i;
            for (i = 0; i < spaces; i++) {
                indented.Get()->Append(" ");
            }
            for (const char* p = m_pString; *p != 0; p++) {
                if (*p == '\n' && p[1] != 0) {
                    indented.Get()->Append(*p);
                    for (i = 0; i < spaces; i++) {
                        indented->Append(' ');
                    }
                } else {
                    indented->Append(*p);
                }
            }
            Copy(indented);
        }
    }
}

// 0x801E3278
bool radString::Matches(IRadString* pattern) {
    if (pattern != 0) {
        return Matches(pattern->GetChars());
    }
    return false;
}

// 0x801E32DC
bool radString::Matches(const char* pattern) {
    return fn_801E2A50(m_pString, pattern);
}

// 0x801E3300
radString::~radString() {
    if (m_pString != 0) {
        fn_801D1508(m_thisAllocator, m_pString);
        m_pString = 0;
    }
}

// @rename 0x801E33A8 @4@__dt__9radStringFv
