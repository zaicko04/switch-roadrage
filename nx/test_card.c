#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include "../port/src/sdk/card.c"
const char *port_save_dir(void){return ".";}
int64_t port_unix_time_us(void){return (int64_t)time(NULL)*1000000;}
void port_log(const char *fmt,...){
    va_list a;va_start(a,fmt);vfprintf(stderr,fmt,a);va_end(a);fputc('\n',stderr);
}
void port_fatal(const char *fmt,...){fprintf(stderr,"%s\n",fmt);abort();}
void port_mutex_lock(PortMutex *m){abort();}
void port_mutex_unlock(PortMutex *m){abort();}
void port_cond_broadcast(PortCond *c){abort();}
int main(int argc,char **argv){
    CARDFileInfo f;
    unsigned char expected[8192],actual[8192];
    for(int i=0;i<8192;i++)expected[i]=(i*13+7)&255;
    assert(fn_800E30D8(0,NULL,NULL,NULL)==0);
    if(argc==1){
        assert(fn_800E4128(0,"nx-test",8192,&f,NULL)==0);
        assert(fn_800E4998(&f,expected,8192,0,NULL)==0);
        assert(fn_800E4998(&f,expected,10,0,NULL)<0);
    }else{
        assert(fn_800E3E24(0,"nx-test",&f)==0);
        assert(fn_800E4630(&f,actual,8192,0,NULL)==0);
        assert(!memcmp(actual,expected,8192));
        puts("OK host: PAL save roundtrip across processes, 8192 bytes");
    }
    assert(fn_800E3F9C(&f)==0 && fn_800E3314(0)==0);
}
