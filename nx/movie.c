#include "frame.h"
#include "port/platform.h"
#include <stdlib.h>
#include <stdint.h>

static uint8_t sat(int n){return n<0?0:n>255?255:n;}
static void pixel(uint8_t *out,int y,int u,int v){
    int c=(y-16)*298;
    u-=128; v-=128;
    out[0]=sat((c+409*v+128)>>8);
    out[1]=sat((c-100*u-208*v+128)>>8);
    out[2]=sat((c+516*u+128)>>8);
    out[3]=255;
}
static void present(const uint8_t *planar,const uint32_t *xfb,int w,int h,int pitch){
    // PDDI opens the next target immediately after SwapBuffers. Use it
    // for the VI overlay and restore that contract after presentation.
    int resume=nx_target_open();
    float previous=nx_frame_extent();
    static unsigned frames;
    if(frames<3 || frames%120==0)
        port_log("[R7] VI %s %dx%d frame=%u reuse=%d",planar?"YUV420":"XFB",w,h,frames,resume);
    if(resume){
        nx_finish_jobs();
        gfx_set_frame_extent(0);
        const uint8_t black[]={0,0,0,255};
        gfx_clear(1,1,black,1.f);
    }else gfx_begin_frame();
    GfxTexture *tex=gfx_texture_create(w,h,1,GFX_FORMAT_RGBA8);
    uint8_t *row=malloc((size_t)w*4);
    if(!row||!tex)port_fatal("movie texture allocation");
    for(int y=0;y<h;y++){
        for(int x=0;x<w;x+=2){
            int l,r,u,v;
            if(planar){
                int off=w*h+(y/2)*(w/2)+x/2;
                l=planar[y*w+x];r=planar[y*w+x+1];
                u=planar[off];v=planar[off+w*h/4];
            }else{
                uint32_t word=xfb[y*pitch+x/2];
                l=word>>24;r=(word>>8)&255;u=(word>>16)&255;v=word&255;
            }
            pixel(row+4*x,l,u,v);pixel(row+4*x+4,r,u,v);
        }
        gfx_texture_upload_rows(tex,0,y,1,row);
    }
    free(row);
    GfxState s={.viewport={0,0,640,528},.scissor={0,0,640,528},.linear={1},
        .stencilFunc=7,.colourWrite=1,.alphaWrite=1,.textures={tex}};
    s.modelview[0]=s.modelview[5]=s.modelview[10]=1;
    s.projection[0]=s.projection[5]=s.projection[10]=s.projection[15]=1;
    s.texMtx[0][0]=s.texMtx[0][5]=1;
    s.tev.numStages=s.tev.numTexGens=1;
    s.tev.stages[0]=(GfxTevStage){.channel=255,.colorIn={15,15,15,8},.alphaIn={7,7,7,4}};
    const GfxVertex v[]={
        {.pos={-1,1,-.5f},.uv={{0,0}}},{.pos={1,1,-.5f},.uv={{1,0}}},
        {.pos={1,-1,-.5f},.uv={{1,1}}},{.pos={-1,-1,-.5f},.uv={{0,1}}}};
    const uint16_t idx[]={0,1,2,2,3,0};
    gfx_draw(&s,GFX_PRIM_TRIANGLES,v,4,idx,6);
    gfx_present();
    gfx_texture_destroy(tex);
    if(resume){
        gfx_begin_frame();
        gfx_set_frame_extent(previous);
    }
    if(!frames++) port_log("[R7] VI first present complete, PDDI resumed=%d",resume);
}
int gfx_present_yuv420(const uint8_t *src,int w,int h){
    if(!src||w<=0||h<=0||w>2048||h>2048||((w|h)&1))return 0;
    present(src,NULL,w,h,0);
    return 1;
}
void gfx_present_xfb(const uint32_t *src,int w,int h,int pitch){
    if(!src||w<=0||h<=0||w>2048||h>2048||(w&1)||pitch<w/2||pitch>4096)
        port_fatal("invalid XFB shape");
    present(NULL,src,w,h,pitch);
}
