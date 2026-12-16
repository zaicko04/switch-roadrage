// The FeStringBuffer TU: .text 0x8011C720-0x8011D2F0, .sdata 0x802A4CE8-0x802A4CF0 ("").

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


// 0x8011C720
FeStringBuffer::FeStringBuffer() : m_length(0), m_grow(16) {
    m_capacity = m_grow;
    m_buffer = (char*)fn_8011DE6C(lbl_802A4D4C, m_capacity);
    strcpy(m_buffer, "");
}

// 0x8011C780
FeStringBuffer::~FeStringBuffer() {
    delete[] m_buffer;
}

// 0x8011C7CC
FeStringBuffer::FeStringBuffer(const char* str) : m_grow(16) {
    if (str) {
        m_length = strlen(str);
        m_capacity = m_length + 1;
        m_buffer = (char*)fn_8011DE6C(lbl_802A4D4C, m_capacity);
        strcpy(m_buffer, str);
    } else {
        m_buffer = 0;
        m_length = 0;
        m_capacity = 0;
    }
}

// 0x8011C850
FeStringBuffer::FeStringBuffer(const FeStringBuffer& other) {
    m_grow = other.m_grow;
    m_length = other.m_length;
    m_capacity = other.m_capacity;
    m_buffer = (char*)fn_8011DE6C(lbl_802A4D4C, m_capacity);
    strcpy(m_buffer, other.m_buffer);
}

// 0x8011C8B4
FeStringBuffer& FeStringBuffer::operator=(const FeStringBuffer& other) {
    if (this != &other) {
        char* buffer = (char*)fn_8011DE6C(lbl_802A4D4C, other.m_capacity);
        fn_8011DE4C(m_buffer);
        m_buffer = buffer;
        m_grow = other.m_grow;
        m_length = other.m_length;
        m_capacity = other.m_capacity;
        strcpy(m_buffer, other.m_buffer);
    }
    return *this;
}

// 0x8011C92C
FeStringBuffer& FeStringBuffer::operator=(const char* str) {
    if (str) {
        m_length = strlen(str);
        Grow(m_length);
        strcpy(m_buffer, str);
    } else {
        m_length = 0;
        Grow(m_length);
        m_buffer[0] = 0;
    }
    return *this;
}

// 0x8011C9A4
void FeStringBuffer::Grow(unsigned int length) {
    if (m_capacity <= length) {
        m_capacity = length + 1;
        if (m_capacity < m_grow) {
            m_capacity = m_grow;
        }
        char* buffer = (char*)fn_8011DE6C(lbl_802A4D4C, m_capacity);
        if (m_buffer) {
            strcpy(buffer, m_buffer);
            delete[] m_buffer;
            m_buffer = 0;
        }
        m_buffer = buffer;
    }
}

// 0x8011CA2C
FeStringBuffer& FeStringBuffer::operator+=(const FeStringBuffer& other) {
    m_length += other.m_length;
    Grow(m_length);
    strcat(m_buffer, other.m_buffer);
    return *this;
}

// 0x8011CADC
FeStringBuffer& FeStringBuffer::Append(const char* str) {
    if (str) {
        m_length += strlen(str);
        Grow(m_length);
        strcat(m_buffer, str);
    }
    return *this;
}

// 0x8011CB94
FeStringBuffer& FeStringBuffer::operator+=(char c) {
    m_length++;
    Grow(m_length);
    m_buffer[m_length - 1] = c;
    m_buffer[m_length] = 0;
    return *this;
}

// 0x8011CC54
bool FeStringBuffer::operator==(const FeStringBuffer& other) const {
    if (m_length == other.m_length) {
        return strcmp(m_buffer, other.m_buffer) == 0;
    }
    return false;
}

// 0x8011CCA0
bool FeStringBuffer::operator==(const char* str) const {
    if (str) {
        return strcmp(m_buffer, str) == 0;
    }
    return false;
}

// 0x8011CCE0
bool FeStringBuffer::operator!=(const char* str) const {
    return !(*this == str);
}

// 0x8011CD2C
char* FeStringBuffer::At(int index) const {
    return m_buffer + index;
}

// 0x8011CD38
int FeStringBuffer::Length() const {
    return m_length;
}

// 0x8011CD40
void FeStringBuffer::Reserve(unsigned int length) {
    if (m_capacity <= length) {
        m_capacity = length + 1;
        if (m_capacity < m_grow) {
            m_capacity = m_grow;
        }
        char* buffer = (char*)fn_8011DE6C(lbl_802A4D4C, m_capacity);
        if (m_buffer) {
            strcpy(buffer, m_buffer);
            delete[] m_buffer;
            m_buffer = 0;
        }
        m_buffer = buffer;
    }
}

// 0x8011CDC8
char* FeStringBuffer::GetBuffer() {
    return m_buffer;
}

// 0x8011CDD0
const char* FeStringBuffer::c_str() const {
    return m_buffer;
}

// 0x8011CDD8
FeStringBuffer FeStringBuffer::SubString(int start, int length) const {
    char* text = (char*)fn_8011DE6C(lbl_802A4D4C, length + 1);
    fn_80100E74(text, m_buffer + start, length);
    text[length] = 0;
    FeStringBuffer result(text);
    delete[] text;
    return result;
}

// NONMATCHING: 94%: target runs the search loop in r5 and copies it to r29 after the loop (ours keeps it in r29), and the token sits 4 bytes higher (sp+0x38). Tried separate loop var, static inline finder, for+break: no change.
// 0x8011CECC
FeStringBuffer FeStringBuffer::Token(char delimiter) {
    unsigned int pos = 0;
    while (pos < m_length && delimiter != m_buffer[pos]) {
        pos++;
    }
    FeStringBuffer token = SubString(0, pos);
    int rest = m_length - (pos + 1);
    if (rest > 0) {
        *this = SubString(pos + 1, rest);
    } else {
        *this = "";
    }
    return token;
}

// 0x8011D050
bool FeStringBuffer::Contains(char c) const {
    for (int i = 0; i < Length(); i++) {
        if (c == m_buffer[i]) {
            return true;
        }
    }
    return false;
}

// 0x8011D094
bool FeStringBuffer::EqualsNoCase(const char* str) const {
    if (m_length == strlen(str)) {
        return fn_8011D7F8(m_buffer, str) == 0;
    }
    return false;
}

// NONMATCHING: reloc names only.
// 0x8011D0F4
void FeStringBuffer::Replace(const FeStringBuffer& from, const FeStringBuffer& to) {
    if (from.Length() > Length()) {
        return;
    }
    char* start = m_buffer;
    char* found = fn_80100A78(start, from.m_buffer);
    if (found == 0) {
        return;
    }
    FeStringBuffer result("");
    int filler; // frame filler
    while (found != 0) {
        *found = 0;
        result.Append(start);
        result += to;
        start = found + from.m_length;
        found = fn_80100A78(start, from.m_buffer);
    }
    result.Append(start);
    *this = result;
}

// 0x8011D298
void FeStringBuffer::ToUpper() {
    for (int i = 0; i < Length(); i++) {
        char* c = m_buffer + i;
        *c = msl_toupper(*c);
    }
}
