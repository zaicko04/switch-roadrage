#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "media.h"
#include "movie.c"

// Stubs that model the real draw.c contract: texture storage is only written in row order
// (y==0 or y==rows already written), and a draw needs every row present.
struct GfxTexture { int w,h,rows; uint8_t *px; };
static int creates,destroys,uploads,live,draws,presents,uploaded_rows;
static int acquired,starts,ends;
static int drawn_tex_complete;
void port_fatal(const char *fmt,...){fprintf(stderr,"unexpected error %s\n",fmt);abort();}
void port_log(const char *fmt,...){(void)fmt;}
int nx_target_open(void){return acquired;}
void nx_begin_target(void){assert(!acquired);acquired=1;starts++;}
void nx_clear_target(int c,int d,const uint8_t *rgba,float z,const unsigned *r){
    assert(acquired && c && d && rgba[3]==255 && z==1 && r[2]>0);
}
GfxTexture *gfx_texture_create(int w,int h,int levels,int format){
    assert(levels==1 && format==0);
    GfxTexture *t=calloc(1,sizeof *t);
    t->w=w;t->h=h;t->px=calloc((size_t)w*h,4);
    creates++;live++;return t;
}
void gfx_texture_upload_rows(GfxTexture *t,int level,int y,int rows,const void *p){
    assert(t && !level && y>=0 && rows>0 && rows<=t->h-y && (y==0||y==t->rows));
    memcpy(t->px+(size_t)y*t->w*4,p,(size_t)rows*t->w*4);
    t->rows=y+rows;uploads++;uploaded_rows+=rows;
    if(y==0&&0)t->rows=rows;
}
void gfx_draw(const GfxState *s,int prim,const GfxVertex *v,int n,const uint16_t *i,int ni){
    GfxTexture *t=s->textures[0];
    assert(t && t->rows==t->h && n==4 && ni==6 && i[5]==0 && v[0].uv[0][0]==0 && prim==0);
    drawn_tex_complete++;draws++;
}
void gfx_present(void){assert(acquired);acquired=0;ends++;presents++;}
void gfx_texture_destroy(GfxTexture *t){assert(t);free(t->px);free(t);destroys++;live--;}
// The last texture handed to gfx_draw, for pixel checks.
static GfxTexture *last_drawn;

// Reference conversion: the per-pixel BT.601 video-range formula of the original movie.c.
static void ref_pixel(uint8_t *o,int y,int u,int v){
    int c=(y-16)*298;u-=128;v-=128;
    int r=(c+409*v+128)>>8,g=(c-100*u-208*v+128)>>8,b=(c+516*u+128)>>8;
    o[0]=r<0?0:r>255?255:r;o[1]=g<0?0:g>255?255:g;o[2]=b<0?0:b>255?255:b;o[3]=255;
}
// A frame size that is not a multiple of MOVIE_BAND exercises the last short band.
static void check_planar(int w,int h,unsigned seed){
    uint8_t *yuv=malloc((size_t)w*h*3/2);
    srand(seed);
    for(size_t i=0;i<(size_t)w*h*3/2;i++)yuv[i]=rand();
    assert(gfx_present_yuv420(yuv,w,h));
    GfxTexture *t=ring[(ring_next+MOVIE_RING-1)%MOVIE_RING];
    assert(t&&t->w==w&&t->h==h&&t->rows==h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        uint8_t e[4];
        ref_pixel(e,yuv[y*w+x],yuv[w*h+(y/2)*(w/2)+x/2],yuv[w*h+w*h/4+(y/2)*(w/2)+x/2]);
        assert(!memcmp(e,t->px+((size_t)y*w+x)*4,4));
    }
    free(yuv);
}
int main(void){
    nx_frame_size(1280,720);
    // 1. Exact output, odd band remainder (40 rows = 2 bands of 16 + 8) and a single short band.
    check_planar(64,40,1);
    check_planar(640,528,2);
    check_planar(2,2,3);
    // 2. XFB path: same formula, row pitch honoured.
    {
        int w=8,h=18,pitch=7;
        uint32_t *x=malloc((size_t)pitch*h*4);
        srand(4);
        for(int i=0;i<pitch*h;i++)x[i]=((uint32_t)rand()<<16)^rand();
        gfx_present_xfb(x,w,h,pitch);
        GfxTexture *t=ring[(ring_next+MOVIE_RING-1)%MOVIE_RING];
        for(int y=0;y<h;y++)for(int i=0;i<w;i+=2){
            uint32_t word=x[y*pitch+i/2];uint8_t e[4];
            ref_pixel(e,word>>24,(word>>16)&255,word&255);assert(!memcmp(e,t->px+((size_t)y*w+i)*4,4));
            ref_pixel(e,(word>>8)&255,(word>>16)&255,word&255);assert(!memcmp(e,t->px+((size_t)y*w+i+1)*4,4));
        }
        free(x);
    }
    // 3. Steady state: after the ring is filled, no texture is created or destroyed per frame.
    nx_movie_release();
    creates=destroys=uploads=uploaded_rows=draws=presents=0;
    uint8_t *yuv=calloc(640*528*3/2,1);
    memset(yuv,128,640*528*3/2);
    for(int i=0;i<600;i++)assert(gfx_present_yuv420(yuv,640,528));
    assert(creates==MOVIE_RING && destroys==0 && live==MOVIE_RING);
    assert(draws==600 && presents==600);
    assert(uploaded_rows==600*528);
    assert(uploads==600*((528+MOVIE_BAND-1)/MOVIE_BAND));   // 33 calls per frame instead of 528
    // 4. A size change (e.g. next movie) replaces the ring without leaking.
    assert(gfx_present_yuv420(yuv,320,240));
    assert(live==1 && creates==MOVIE_RING+1 && destroys==MOVIE_RING);
    // 5. Invalid shapes are still refused before any GPU work.
    int p=presents;
    assert(!gfx_present_yuv420(yuv,1,2) && !gfx_present_yuv420(NULL,2,2) && !gfx_present_yuv420(yuv,2,3));
    assert(p==presents);
    // 6. Release frees everything.
    nx_movie_release();
    assert(live==0 && band==NULL);
    free(yuv);
    // 7. Interleaved with PDDI frames: no double acquire, extent restored.
    gfx_begin_frame();
    gfx_set_frame_extent(42.f);
    const uint8_t y2[]={16,235,235,16,128,128};
    const uint32_t words[]={0x1080eb80,0,0xeb801080,0};
    for(int i=0;i<240;i++){
        if(i&1)gfx_present_xfb(words,2,2,2);else assert(gfx_present_yuv420(y2,2,2));
        assert(acquired && starts==ends+1 && nx_frame_extent()==42.f);
    }
    nx_movie_release();nx_frame_release();
    assert(live==0);
    // 8. End of a movie (VISetBlack(1) -> gfx_movie_idle): ring freed, next movie starts clean.
    nx_frame_size(1280,720);   // PDDI's frame from section 7 is still open: movie frames reuse it
    for(int i=0;i<5;i++)assert(gfx_present_yuv420(y2,2,2));
    assert(live==MOVIE_RING);
    gfx_movie_idle();
    assert(live==0 && band==NULL && ring_w==0);
    gfx_movie_idle();                      // twice is harmless
    assert(gfx_present_yuv420(y2,2,2) && live==1);
    nx_movie_release();nx_frame_release();
    assert(live==0);
    (void)last_drawn;
    puts("OK host: movie ring (3 textures, 33 banded uploads/frame), exact BT.601 vs reference, XFB pitch, size change, release, end-of-movie idle");
    return 0;
}
