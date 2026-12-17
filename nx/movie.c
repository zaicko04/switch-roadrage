#include "frame.h"
#include "port/platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static uint8_t sat(int n){return n<0?0:n>255?255:n;}
// BT.601 video range. The chroma terms depend only on U and V, which a pair of horizontal pixels
// shares, so they are computed once per pair. Bit-exact with the per-pixel formula
// (c+409*v+128)>>8, (c-100*u-208*v+128)>>8, (c+516*u+128)>>8.
static void pair(uint8_t *out,int y0,int y1,int u,int v){
    u-=128; v-=128;
    int rv=409*v+128, guv=-100*u-208*v+128, bu=516*u+128;
    int c=(y0-16)*298;
    out[0]=sat((c+rv)>>8); out[1]=sat((c+guv)>>8); out[2]=sat((c+bu)>>8); out[3]=255;
    c=(y1-16)*298;
    out[4]=sat((c+rv)>>8); out[5]=sat((c+guv)>>8); out[6]=sat((c+bu)>>8); out[7]=255;
}
// Persistent movie textures. gfx_texture_create allocates GPU memory, so doing it (and destroying it)
// on every frame costs a memory-block allocation per displayed frame. A small ring is reused instead:
// gfx_texture_upload_rows from row 0 already takes fresh storage when the previous use is still
// referenced by a recording, so reuse is safe even if the ring is too short. Rows must be uploaded
// in order (y==0 or y==rows already written), which the banded upload below respects.
enum { MOVIE_RING=3, MOVIE_BAND=16 };
static GfxTexture *ring[MOVIE_RING];
static uint8_t *band;
static int ring_w,ring_h,ring_next;
void nx_movie_release(void){
    for(int i=0;i<MOVIE_RING;i++){
        if(ring[i])gfx_texture_destroy(ring[i]);
        ring[i]=NULL;
    }
    free(band);band=NULL;
    ring_w=ring_h=ring_next=0;
}
void gfx_movie_idle(void){nx_movie_release();}
static GfxTexture *movie_texture(int w,int h){
    if(ring_w!=w||ring_h!=h)nx_movie_release();
    if(!band){
        band=malloc((size_t)w*4*MOVIE_BAND);
        if(!band)port_fatal("movie band allocation");
    }
    GfxTexture **slot=&ring[ring_next];
    ring_next=(ring_next+1)%MOVIE_RING;
    if(!*slot){
        *slot=gfx_texture_create(w,h,1,GFX_FORMAT_RGBA8);
        if(!*slot)port_fatal("movie texture allocation");
    }
    ring_w=w;ring_h=h;
    return *slot;
}
// R14: PORT_MOVIE_ASPECT = 4:3 (the picture as made, black bars on a wide screen),
// crop (R24 default: fills the width, the top and bottom cut so nothing is stretched) or stretch (fills the
// width, stretched). 0 / 1 / 2.
static int movie_aspect(void){
    static int mode=-1;
    if(mode<0){
        const char *e=getenv("PORT_MOVIE_ASPECT");
        // R24: crop by default (the front end fills the wide screen too, the user's choice)
        mode=!e||!*e||!strcmp(e,"crop")?1:!strcmp(e,"4:3")||!strcmp(e,"43")?0:!strcmp(e,"stretch")?2:1;
        port_log("[R14] movie aspect %s",mode==0?"4:3":mode==1?"crop":"stretch");
    }
    return mode;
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
    GfxTexture *tex=movie_texture(w,h);
    for(int y0=0;y0<h;y0+=MOVIE_BAND){
        int rows=h-y0<MOVIE_BAND?h-y0:MOVIE_BAND;
        for(int r=0;r<rows;r++){
            int y=y0+r;
            uint8_t *row=band+(size_t)r*w*4;
            for(int x=0;x<w;x+=2){
                int l,rr,u,v;
                if(planar){
                    int off=w*h+(y/2)*(w/2)+x/2;
                    l=planar[y*w+x];rr=planar[y*w+x+1];
                    u=planar[off];v=planar[off+w*h/4];
                }else{
                    uint32_t word=xfb[y*pitch+x/2];
                    l=word>>24;rr=(word>>8)&255;u=(word>>16)&255;v=word&255;
                }
                pair(row+4*x,l,rr,u,v);
            }
        }
        gfx_texture_upload_rows(tex,0,y0,rows,band);
    }
    int mode=movie_aspect();
    float ext=mode?gfx_wide_extent():0, v0=0, v1=1;
    int ie=(int)ext;
    if(mode) gfx_set_frame_extent((float)ie);
    if(mode==1){ // keep the aspect: show the middle 640/(640+2E) of the rows
        float f=640.f/(640.f+2.f*ie);
        v0=(1.f-f)*.5f; v1=1.f-v0;
    }
    GfxState s={.viewport={(float)-ie,0,640.f+2*ie,528},.scissor={-ie,0,640+2*ie,528},.linear={1},
        .stencilFunc=7,.colourWrite=1,.alphaWrite=1,.textures={tex}};
    s.modelview[0]=s.modelview[5]=s.modelview[10]=1;
    s.projection[0]=s.projection[5]=s.projection[10]=s.projection[15]=1;
    s.texMtx[0][0]=s.texMtx[0][5]=1;
    s.tev.numStages=s.tev.numTexGens=1;
    s.tev.stages[0]=(GfxTevStage){.channel=255,.colorIn={15,15,15,8},.alphaIn={7,7,7,4}};
    const GfxVertex v[]={
        {.pos={-1,1,-.5f},.uv={{0,v0}}},{.pos={1,1,-.5f},.uv={{1,v0}}},
        {.pos={1,-1,-.5f},.uv={{1,v1}}},{.pos={-1,-1,-.5f},.uv={{0,v1}}}};
    const uint16_t idx[]={0,1,2,2,3,0};
    gfx_draw(&s,GFX_PRIM_TRIANGLES,v,4,idx,6);
    gfx_present();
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
