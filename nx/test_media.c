#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "media.h"
#include "movie.c"
static int phase;
static uint8_t captured[2][8];
static int dummy;
void port_fatal(const char *fmt,...){fprintf(stderr,"unexpected error %s\n",fmt);abort();}
static int acquired,starts,ends;
void port_log(const char *fmt,...){(void)fmt;}
int nx_target_open(void){return acquired;}
void nx_begin_target(void){assert(!acquired);acquired=1;starts++;}
void nx_clear_target(int c,int d,const uint8_t *rgba,float z,const unsigned *r){
    assert(acquired && phase<=1 && c && d && rgba[3]==255 && z==1 && r[2]>0);
    phase=1;
}
GfxTexture *gfx_texture_create(int w,int h,int levels,int format){
    assert(phase==1&&w==2&&h==2&&levels==1&&format==0);phase=2;
    return (GfxTexture*)&dummy;
}
void gfx_texture_upload_rows(GfxTexture *tex,int level,int y,int rows,const void *p){
    assert(tex==(GfxTexture*)&dummy&&level==0&&rows==1&&phase==2+y);
    memcpy(captured[y],p,8);phase++;
}
void gfx_draw(const GfxState *s,int prim,const GfxVertex *v,int n,const uint16_t *i,int ni){
    assert(phase==4 && n==4 && ni==6 && i[5]==0 && v[0].uv[0][0]==0 && prim==0 && s->textures[0]==(GfxTexture*)&dummy);
    phase++;
}
void gfx_present(void){assert(phase==5 && acquired);acquired=0;ends++;phase++;}
void gfx_texture_destroy(GfxTexture *t){assert(phase==6 && t==(GfxTexture*)&dummy);phase=0;}
int main(void){
    assert(nx_axis(-32768)==-127 && nx_axis(32767)==127 && !nx_axis(-4095));
    int16_t src[640],out[960];
    for(int i=0;i<320;i++){src[2*i]=3000;src[2*i+1]=-6000;}
    nx_resample(src,out);
    assert(out[0]==2000 && out[1]==-4000);
    nx_resample(src,out);
    for(int i=0;i<480;i++)assert(out[i*2]==3000 && out[i*2+1]==-6000);
    nx_frame_size(1280,720);
    const uint8_t yuv[]={16,235,235,16,128,128};
    const uint32_t words[]={0x1080eb80,0,0xeb801080,0};
    const uint8_t bw[]={0,0,0,255,255,255,255,255,255,255,255,255,0,0,0,255};
    assert(!gfx_present_yuv420(yuv,1,2));
    assert(gfx_present_yuv420(yuv,2,2)&&!memcmp(captured,bw,16));
    memset(captured,0,16);
    gfx_present_xfb(words,2,2,2);
    assert(!memcmp(captured,bw,16));
    const uint8_t red[]={81,81,81,81,90,240};
    assert(gfx_present_yuv420(red,2,2)&&captured[0][0]>=254&&captured[0][1]==0&&captured[0][2]==0);
    assert(starts==3 && ends==3 && !acquired);
    gfx_begin_frame();
    gfx_set_frame_extent(42.f);
    for(int i=0;i<240;i++){
        if(i&1) gfx_present_xfb(words,2,2,2);
        else assert(gfx_present_yuv420(yuv,2,2));
        assert(acquired && starts==ends+1 && nx_frame_extent()==42.f && phase==1);
    }
    assert(ends==243);
    nx_frame_release();
    puts("OK host: 3 standalone and 240 interleaved PDDI/VI frames, no double acquire");
    puts("OK host: axis, 32->48 kHz stereo, BT.601 YUV420, YUY2 with stride, draw order");
}
