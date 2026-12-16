// The Scrooby debug output TU (empty in this build): .text 0x8011DD8C-0x8011DD98,
// .sdata 0x802A4D18-0x802A4D20 (debug flag).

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


extern "C" bool lbl_802A4D18 = true;

// 0x8011DD8C
extern "C" void fn_8011DD8C(const char* message) {}

// 0x8011DD90
extern "C" void fn_8011DD90(bool condition, const char* message) {}

// 0x8011DD94
extern "C" void fn_8011DD94(const char* message) {}
