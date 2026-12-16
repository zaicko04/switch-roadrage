#include "port/platform.h"
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

float __float_nan[] = { __builtin_nanf("") };
int fn_80100C98(const char *a,const char *b,unsigned n){return strncmp(a,b,n);}
int fn_80100CD8(const char *a,const char *b){return strcmp(a,b);}
char *fn_80100E48(char *a,const char *b){return strcat(a,b);}

typedef struct {void *texture,*clut;} Descriptor;
typedef struct {uint32_t version,count; Descriptor *entries;} Palette;
#ifdef __SWITCH__
_Static_assert(sizeof(Descriptor)==8 && sizeof(Palette)==12,"TPL ABI");
#endif
Descriptor *fn_800EC970(Palette *palette,unsigned id){
    if(!palette || !palette->entries || id>=palette->count)
        port_fatal("Invalid TPL index %u",id);
    return palette->entries+id;
}

// MSL passes stream addresses using the stride in include/msl/mslconfig.
_Alignas(8) unsigned char __files[3][0x48];
int __wrap_fprintf(FILE *stream,const char *fmt,...){
    if((void*)stream==__files[2]) stream=stderr;
    else if((void*)stream==__files[1]) stream=stdout;
    else if((void*)stream==__files[0]) stream=stdin;
    va_list ap;
    va_start(ap,fmt);
    int count=vfprintf(stream,fmt,ap);
    va_end(ap);
    return count;
}

// PAL 800184B8 leaves the save record address in r3.
void *save_data(void *record) asm("_ZN18LoadedSettingsSave7GetDataEv");
void *save_data(void *record){return record;}
