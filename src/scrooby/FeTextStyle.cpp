// The FeTextStyle TU: .text 0x8011C350-0x8011C50C, .data 0x8024B440-0x8024B470,
// .sdata 0x802A4C98-0x802A4CE0, .sdata2 0x802AB550-0x802AB558.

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


// 0x8011C350
FeTextStyle::FeTextStyle(char* data, int size) {
    XMLTree tree;
    int unused1;
    tree.Parse(data, size, "TextStyle");
    tree.Find("Font");
    FeStringBuffer fontName;
    int unused2;
    tree.GetAttribute("data", fontName);
    tree.Find("size");
    int pointSize;
    tree.GetAttribute("value", pointSize);
    m_size = pointSize;
    m_font = fn_80105090(fn_80104A3C())->AddFont(fontName, pointSize);
    tree.Find("Colour");
    int red;
    int green;
    int blue;
    int alpha;
    int unused3[5];
    tree.GetAttribute("red", red);
    tree.GetAttribute("green", green);
    tree.GetAttribute("blue", blue);
    tree.GetAttribute("alpha", alpha);
    m_colour.c = (alpha << 24) | ((red << 16) | (blue | (green << 8)));
}

// 0x8011C4B0
FeTextStyle::~FeTextStyle() {}

// 0x8011C4F0
float FeTextStyle::GetSize() {
    return m_size;
}

// 0x8011C4F8
tColour FeTextStyle::GetColour() {
    return m_colour;
}

// 0x8011C504
int FeTextStyle::GetFont() {
    return m_font;
}
