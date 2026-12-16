// MSL C library and CodeWarrior runtime functions that the game calls through address-named
// stand-ins (symbols.txt has no names for them). Each forwards to the host C library with the
// signature the decomp declares (the comment next to each declaration names the MSL function).
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// --- CodeWarrior runtime conversions ---------------------------------------------------------
unsigned int fn_800FB278(float x) { return (unsigned int)x; }  // __cvt_fp2unsigned
float fn_800FB7F0(long long x) { return (float)x; }            // long long -> float
long long fn_800FB8A4(double x) { return (long long)x; }       // double -> long long

// --- stdlib / string / stdio -----------------------------------------------------------------
int fn_800FCC18(int x) { return abs(x); }
void fn_800FCE00(const char* msg) { fputs(msg, stdout); }      // default console output
int fn_800FD8EC(const void* a, const void* b, size_t n) { return memcmp(a, b, n); }
int fn_800FDDEC(char* buf, const char* fmt, va_list args) { return vsprintf(buf, fmt, args); }
void fn_800FF7DC(void* base, size_t count, size_t size, int (*compare)(const void*, const void*)) {
    qsort(base, count, size, compare);
}
void fn_800FF944(unsigned int seed) { srand(seed); }
int fn_800FF94C(void) { return rand(); }
int fn_800FF970(const char* s, const char* fmt, ...) {          // sscanf
    va_list args;
    va_start(args, fmt);
    int n = vsscanf(s, fmt, args);
    va_end(args);
    return n;
}
char* fn_80100A78(const char* s, const char* sub) { return strstr(s, sub); }
char* fn_80100C20(const char* s, int c) { return strchr(s, c); }
char* fn_80100DFC(char* d, const char* s, size_t n) { return strncat(d, s, n); }
char* fn_80100E74(char* d, const char* s, size_t n) { return strncpy(d, s, n); }
double fn_80100F8C(const char* s) { return atof(s); }
// time(): the game passes a 32-bit time_t (MinGW's is 64-bit).
void fn_80101ED4(void* t) {
    long long now = (long long)time(NULL);
    if (t) {
        *(int*)t = (int)now;
    }
}

// --- math ------------------------------------------------------------------------------------
double fn_80102C0C(double x, double y) { return pow(x, y); }
float fn_80102C34(float x) { return atanf(x); }
float fn_80102E28(float x) { return asinf(x); }
float fn_80102EF4(float x) { return acosf(x); }
float fn_80102F38(float y, float x) { return atan2f(y, x); }
float fn_80103010(float x) { return log10f(x); }
double fn_801031E4(double x) { return floor(x); }
float fn_8010328C(float x) { return tanf(x); }
float fn_80103310(float x) { return cosf(x); }
float fn_801034A4(float x) { return sinf(x); }
float fn_80103708(float x, float y) { return powf(x, y); }

// --- msl/list out-of-line helpers --------------------------------------------------------------
// Weak functions of the (not yet decompiled) CGuiScreenCredits TU that msl/list inlines; an
// iterator is a single node pointer (game/PtrListIterator.h).
void fn_8003924C(void** out, void* const* x) { *out = *x; } // iterator conversion
void fn_800396EC(void** out, void* node) { *out = node; }    // iterator(node*)
