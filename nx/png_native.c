// R14: the GameCube button pictures are swapped for the Switch ones of nx/nx_glyphs.c
// (port/tools/nxglyphs.py). PORT_GC_PROMPTS=1 in env.txt keeps the GameCube originals.
#include <stdlib.h>
static int port_gc_prompts(void){
    static int keep=-1;
    if(keep<0){ const char *e=getenv("PORT_GC_PROMPTS"); keep=e&&e[0]=='1'; }
    return keep;
}
#include "../port/src/sdk/png_shim.c"
