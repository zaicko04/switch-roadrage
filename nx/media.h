#pragma once
#include <stdint.h>
static inline int8_t nx_axis(int v){
    if(v>32767)v=32767;
    if(v< -32767)v=-32767;
    if(v>-4096 && v<4096)return 0;
    return (v+(v<0?4096:-4096))*127/(32767-4096);
}
// 320 stereo frames at 32 kHz to 480 at 48 kHz. The last frame joins the next block.
static inline void nx_resample(const int16_t *src,int16_t *dst){
    static int16_t prev[2];
    for(int i=0;i<320;i+=2)for(int c=0;c<2;c++){
        int a=src[2*i+c],b=src[2*i+2+c];
        dst[i*3+c]=(prev[c]+2*a)/3;
        dst[i*3+2+c]=(2*a+b)/3;
        dst[i*3+4+c]=b;
        prev[c]=b;
    }
}
