// The FeString TU: .text 0x8011D2F0-0x8011D890 (FeString, then the case-insensitive strcmp
// 0x8011D7F8; no data).

#include "scrooby/FeStringBuffer.h"
#include "scrooby/FeString.h"
#include "scrooby/UnicodeChar.h"
#include "scrooby/AsyncFileLoader.h"
#include "scrooby/FeTextStyle.h"
#include "scrooby/XMLTree.h"
#include "scrooby/App.h"

// TODO(header): MSL C
extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* fn_80100A78(const char* s, const char* find);          // strstr
extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy
extern "C" unsigned char lbl_801FE6F8[256];                             // __upper_map
inline int msl_toupper(int c) {
    return c == -1 ? -1 : lbl_801FE6F8[(unsigned char)c];
}
// end TODO(header)

// TODO(header): FeApp / FeResourceManager (only what the text style needs; FeResourceManager.h
// can't be included next to scrooby/rVector.h, see there)
class FeApp : public Scrooby::App {};
class FeResourceManager {
public:
    int AddFont(const FeStringBuffer& name, int size); // 0x80117FA0
};
extern "C" FeApp* fn_80104A3C();                         // FeApp::GetInstance (creates it)
extern "C" void fn_80104AD8();                           // FeApp::DeleteInstance
extern "C" FeResourceManager* fn_80105090(FeApp* app);   // FeApp::GetResourceManager
// end TODO(header)

#include "radcore/radcementlibrary.h"

// TODO(header): radLoadCementLibrary (0x801DA9AC) is not declared in radcore/radcementlibrary.h yet
extern "C" void fn_801DA9AC(IRadCementLibrary** library, const char* name, int, int, int);
// end TODO(header)

// Scrooby heaps and debug output (defined further down, in their own TUs).
extern "C" int lbl_802A4D48;
extern "C" int lbl_802A4D4C;
extern "C" bool lbl_802A4D18;
extern "C" void fn_8011DD8C(const char* message);
extern "C" void fn_8011DD90(bool condition, const char* message);


// 0x8011D2F0
FeString::FeString() {
    m_data = 0;
    m_capacity = 0;
}

// 0x8011D300
FeString::FeString(const FeString& other) {
    m_data = 0;
    if (this != &other) {
        *this = other;
    }
}

// 0x8011D344
FeString::~FeString() {
    fn_8011DE4C(m_data);
    m_data = 0;
}

// 0x8011D398
FeString& FeString::operator=(const FeString& other) {
    if (&other == this) {
        return *this;
    }
    int length = other.m_capacity;
    Clear();
    if (length > 0) {
        m_data = (UnicodeChar*)fn_8011DE6C(lbl_802A4D4C, length * 2);
        memset(m_data, 0, length * 2);
        m_capacity = length;
        if (other.m_data) {
            for (int i = 0; i < length; i++) {
                m_data[i] = other.m_data[i];
                if (other.m_data[i] == UnicodeChar(0)) {
                    break;
                }
            }
        }
    }
    return *this;
}

// 0x8011D474
void FeString::Append(const UnicodeChar& c) {
    int unused[2]; // stack padding
    int length = Length();
    int capacity = m_capacity;
    int needed = (length + 2) * 2;
    if (capacity < needed) {
        int size = (needed + 1) * 2;
        UnicodeChar* data = (UnicodeChar*)fn_8011DE6C(lbl_802A4D4C, size);
        memset(data, 0, size);
        memcpy(data, m_data, length * 2);
        data[length] = c;
        data[length + 1] = UnicodeChar(0);
        fn_8011DE4C(m_data);
        m_data = 0;
        m_data = data;
        m_capacity = capacity * 2 + 4;
    } else {
        m_data[length] = c;
        m_data[length + 1] = UnicodeChar(0);
    }
}

// 0x8011D57C
void FeString::Clear() {
    fn_8011DE4C(m_data);
    m_data = 0;
}

// 0x8011D5B4
const char* FeString::c_str() const {
    return (const char*)m_data;
}

// 0x8011D5BC
int FeString::Length() const {
    if (m_data == 0) {
        return 0;
    }
    int i = 0;
    while (m_data[i] != UnicodeChar(0)) {
        i++;
    }
    return i;
}

inline UnicodeChar ToUnicode(char c) {
    return UnicodeChar((unsigned char)c);
}

// 0x8011D634
void FeString::Set(const char* string, int length) {
    UnicodeChar unused;
    int pad; // stack padding
    Clear();
    int count;
    if (length == -1) {
        count = strlen(string);
    } else {
        count = length;
    }
    m_data = (UnicodeChar*)fn_8011DE6C(lbl_802A4D4C, (count + 1) * 2);
    memset(m_data, 0, (count + 1) * 2);
    m_capacity = count + 1;
    for (int i = 0; i < count; i++) {
        UnicodeChar ch = ToUnicode(string[i]);
        m_data[i] = ch;
    }
    m_data[count] = UnicodeChar(0);
}

// 0x8011D734
void FeString::SetUnicode(const char* text, int size) {
    Clear();
    if (size == -1) {
#ifdef PORT
        // the string is big-endian UTF-16 (as the GameCube reads it natively)
        for (const unsigned char* p = (const unsigned char*)text; p[0] != 0 || p[1] != 0; p += 2) {
            Append(UnicodeChar((short)((p[0] << 8) | p[1])));
        }
#else
        for (const short* p = (const short*)text; *p != 0; p++) {
            Append(UnicodeChar(*p));
        }
#endif
        Append(UnicodeChar(0));
    } else {
        for (int i = 0; i < size; i += 2) {
            UnicodeChar c(text[i + 1], text[i]);
            Append(c);
        }
    }
}

// NONMATCHING: 99%: two registers are swapped.
// 0x8011D7F8
extern "C" int fn_8011D7F8(const char* a, const char* b) {
    for (; *a != 0 && *b != 0; a++, b++) {
        char ca = msl_toupper(*a);
        char cb = msl_toupper(*b);
        if (ca > cb) {
            return 1;
        }
        if (ca < cb) {
            return -1;
        }
    }
    return 0;
}
