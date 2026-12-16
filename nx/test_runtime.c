#include "runtime.c"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <setjmp.h>
static jmp_buf bad_index;
void port_fatal(const char *fmt,...){assert(strstr(fmt,"TPL"));longjmp(bad_index,1);}
int main(void){
    unsigned char save[0x108]; assert(save_data(save)==save);
    assert(isnan(__float_nan[0]));
    char s[8]="ab";
    assert(fn_80100E48(s,"cd")==s && !fn_80100CD8(s,"abcd"));
    assert(!fn_80100C98(s,"abef",2) && fn_80100C98(s,"abef",3)<0);
    Descriptor descriptors[2]={0};
    Palette p={0,2,descriptors};
    assert(fn_800EC970(&p,1)==descriptors+1);
    if(!setjmp(bad_index)){fn_800EC970(&p,2);abort();}
    FILE *f=tmpfile();
    assert(f && __wrap_fprintf(f,"%d",42)==2);
    rewind(f);
    assert(fgetc(f)=='4' && fgetc(f)=='2');
    fclose(f);
    assert(__wrap_fprintf((FILE*)__files[2],"MSL %d\n",42)==7);
}
