#ifndef SDK_AI_H
#define SDK_AI_H

// Dolphin SDK AI (audio interface) prototypes (the SDK stays linked from asm). Not named in
// symbols.txt yet: fn_ names with the SDK name in a comment.
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

void fn_800DCC9C(void* stack); // AIInit

#ifdef __cplusplus
}
#endif

#endif
