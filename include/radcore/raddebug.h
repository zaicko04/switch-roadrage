#ifndef RADCORE_RADDEBUG_H
#define RADCORE_RADDEBUG_H

// radcore debug output. Both functions sit in the asm-only range before 0x801D03E4 (not
// decompiled) and are called by their fn_ names (symbols.txt has them unmangled), so they keep
// those names here. Probably radcore's rDebugString / rReleaseString-style helpers; the real
// names are unconfirmed.
extern "C" {
void fn_801D038C(const char* message); // debug print (radFile, radCementLibrary, radSound*, radMovie)
void fn_801D03B4(const char* message); // fatal error print + halt (radFile "Too many open files")
}

#endif
