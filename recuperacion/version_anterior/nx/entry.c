#include "port/platform.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
extern int RoadRageMain(int,char **) __asm__("_Z12RoadRageMainiPPc");
int main(int argc,char **argv){
    port_save_dir();
    if(!freopen("sdmc:/switch/RoadRage-NX/boot.log","w",stderr)){
        // freopen may have closed stderr. Avoid writing to it on failure.
        extern void nx_boot_log_failed(void);
        nx_boot_log_failed();
        return 1;
    }
    setvbuf(stderr,NULL,_IONBF,0);
    port_log("RoadRage-NX ARM32 entered main");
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
    int result=RoadRageMain(argc,argv);
    port_log("RoadRageMain returned %d",result);
    return result;
}
