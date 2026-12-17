#include "port/platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
extern int RoadRageMain(int,char **) __asm__("_Z12RoadRageMainiPPc");
extern unsigned script_hash(const char *) __asm__("_Z10HashStringPKc");
static void check_keywords(void){
#define KEY(addr,word) do { extern unsigned lbl_##addr; \
    if(lbl_##addr!=script_hash(word))port_fatal("radScript key mismatch %s: %08x",word,lbl_##addr); } while(0)
    KEY(802A9AC0,"create"); KEY(802A9AC4,"with");
    KEY(802A9AC8,"named"); KEY(802A9ACC,"option");
    KEY(802A9AE4,"{"); KEY(802A9AE8,"}");
    KEY(802A9AEC,"("); KEY(802A9AF0,")");
#undef KEY
    port_log("R22 radScript: 8 keywords verified");
}
int main(int argc,char **argv){
    port_save_dir();
    if(!freopen("sdmc:/switch/RoadRage-NX/boot.log","w",stderr)){
        // freopen may have closed stderr. Avoid writing to it on failure.
        extern void nx_boot_log_failed(void);
        nx_boot_log_failed();
        return 1;
    }
    setvbuf(stderr,NULL,_IONBF,0);
    { extern void nx_crash_init(void); nx_crash_init(); } // R8: crash.log on a fault
    { extern void nx_pad_init(void); nx_pad_init(); } // R22: controllers before anything reads them
    // R14: sd:/switch/RoadRage-NX/env.txt, KEY=VALUE per line ('#' comments): the port's PORT_*
    // options (the Vita reads the same file format from ux0:data/roadrage/env.txt).
    {
        FILE *env=fopen("sdmc:/switch/RoadRage-NX/env.txt","r");
        char line[256];
        while(env && fgets(line,sizeof line,env)){
            char *p=line; while(*p==' '||*p=='\t') p++;
            if(*p=='#'||!*p||*p=='\n'||*p=='\r') continue;
            char *eq=strchr(p,'=');
            if(!eq) continue;
            *eq=0;
            char *v=eq+1, *e=v+strlen(v);
            while(e>v && (e[-1]=='\n'||e[-1]=='\r'||e[-1]==' ')) *--e=0;
            char *k=eq; while(k>p && k[-1]==' ') *--k=0;
            setenv(p,v,1);
            fprintf(stderr,"[R14] env %s=%s\n",p,v);
        }
        if(env) fclose(env);
    }
    port_log("RoadRage-NX R22 ARM32 entered main");
    char path[512];
    snprintf(path,sizeof path,"%s/always.rcf",port_data_dir());
    FILE *file=fopen(path,"rb");
    if(!file)port_fatal("Missing PAL data: %s",path);
    uint8_t block[4096];
    uint32_t crc=~0u;
    size_t bytes=0,n;
    while((n=fread(block,1,sizeof block,file))){
        bytes+=n;
        for(size_t j=0;j<n;j++){
            crc^=block[j];
            for(int b=0;b<8;b++)crc=(crc>>1)^(0xedb88320u & -(crc&1u));
        }
    }
    int failed=ferror(file);
    fclose(file);
    if(failed||bytes!=161792 || ~crc!=0x2D18FE93u)port_fatal("Unexpected always.rcf for GSPP69");
    port_log("RoadRage-NX PAL data checked, save directory: %s",port_save_dir());
    check_keywords();
    int result=RoadRageMain(argc,argv);
    port_log("RoadRageMain returned %d",result);
    return result;
}
