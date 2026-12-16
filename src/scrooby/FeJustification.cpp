// The justification names TU: .text 0x8011DD98-0x8011DE4C, .sdata 0x802A4D20-0x802A4D48,
// .sdata2 0x802AB558-0x802AB570.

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


// (its own TU: the case-insensitive compare is called, not inlined)
#pragma dont_inline on

const char* const JUSTIFY_LEFT = "left";
const char* const JUSTIFY_RIGHT = "right";
const char* const JUSTIFY_TOP = "top";
const char* const JUSTIFY_BOTTOM = "bottom";
const char* const JUSTIFY_CENTRE = "centre";
// @data 0x802AB558 JUSTIFY_LEFT
// @data 0x802AB55C JUSTIFY_RIGHT
// @data 0x802AB560 JUSTIFY_TOP
// @data 0x802AB564 JUSTIFY_BOTTOM
// @data 0x802AB568 JUSTIFY_CENTRE

// 0x8011DD98
extern "C" int fn_8011DD98(const char* justification) {
    if (fn_8011D7F8(justification, JUSTIFY_LEFT) == 0) {
        return 0;
    }
    if (fn_8011D7F8(justification, JUSTIFY_RIGHT) == 0) {
        return 1;
    }
    if (fn_8011D7F8(justification, JUSTIFY_TOP) == 0) {
        return 2;
    }
    if (fn_8011D7F8(justification, JUSTIFY_BOTTOM) == 0) {
        return 3;
    }
    if (fn_8011D7F8(justification, JUSTIFY_CENTRE) == 0) {
        return 4;
    }
    return 0;
}

#pragma dont_inline reset
