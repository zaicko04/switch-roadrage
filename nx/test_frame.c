#include "frame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int begins,clears,calls,draws;
static unsigned last[4];
void nx_begin_target(void){begins++;}
void nx_clear_target(int c,int d,const uint8_t rgba[4],float z,const unsigned rect[4]){
    assert(c && d && rgba[3]==255 && z==1.f);
    memcpy(last,rect,sizeof last);
    clears++;
}
void gfx_draw(const GfxState *s,int prim,const GfxVertex *v,int nv,const uint16_t *idx,int ni){
    assert(s && prim==0 && nv==3 && !idx && !ni && v[0].pos[0]==4);
    draws++;
}
typedef struct {const void *key; int order; GfxVertex *dst;} Work;
static void run(void *arg){
    Work *w=arg;
    assert(++calls==w->order);
    if(w->dst) w->dst->pos[0]=(float)calls;
}
static void add(const void *key,int order,GfxVertex *v){
    Work *w=gfx_defer(run,sizeof *w);
    assert(w);
    *w=(Work){key,order,v};
}
int main(void){
    for(unsigned i=2;i<=3;i++){
        unsigned w=640*i,h=360*i;
        nx_frame_size(w,h);
        gfx_begin_frame();
        assert(last[2]==w && last[3]==h);
        float viewport[]={0,0,640,528},v[4];
        int sc[]={0,0,640,528};
        unsigned r[4];
        const uint8_t color[]={8,9,10,255};
        gfx_clear(1,1,color,1);
        assert(nx_map_rect(viewport,sc,v,r));
        assert(r[0]==80*i && r[2]==480*i && r[3]==h && !memcmp(last,r,sizeof r));
        float e=gfx_wide_extent();
        assert(e>106 && e<107);
        gfx_set_frame_extent(e);
        viewport[0]=-e;viewport[2]=640+2*e;
        sc[0]=-107; sc[2]=854;
        assert(nx_map_rect(viewport,sc,v,r));
        assert(r[0]==0 && r[2]==w && v[2]>w-.01f && v[2]<w+.01f);
        sc[0]=-200; sc[2]=10;
        assert(!nx_map_rect(viewport,sc,v,r));
    }
    assert(begins==2 && clears==4);
    GfxVertex *v=gfx_frame_vertices(3);
    assert(v && !gfx_frame_vertices(16384));
    add(&calls,1,NULL); add(&draws,2,NULL); add(&calls,3,NULL); add(&draws,4,v);
    gfx_deferred_flush(&calls);
    assert(calls==3);
    gfx_deferred_flush(&calls);
    assert(calls==3);
    GfxState s={0};
    gfx_draw_frame_vertices(&s,v,3);
    assert(calls==4 && draws==1);
    gfx_begin_frame();
    assert(gfx_frame_vertices(16384) && !gfx_frame_vertices(1));
    nx_frame_release();
    puts("OK CPU 720p/1080p, 4:3/16:9, negative clipping, clear, ordered jobs, arena");
}
