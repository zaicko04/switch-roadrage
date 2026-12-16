#include "frame.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <math.h>

typedef struct Job {
    struct Job *next;
    void (*run)(void *);
    _Alignas(max_align_t) unsigned char data[];
} Job;
static Job *head,*tail;
static GfxVertex *arena;
static unsigned allocated;
static unsigned width,height;
static float sx,sy,origin,extent;
enum { VERTICES=16384 };

static void check(int valid,const char *msg){
    if(!valid){fprintf(stderr,"NX frame: %s\n",msg);abort();}
}
void *gfx_defer(void (*fn)(void *),int bytes){
    if(!fn || bytes<(int)sizeof(void*) || bytes>1048576) return NULL;
    Job *j=malloc(sizeof *j+bytes);
    if(!j) return NULL;
    j->next=NULL;
    j->run=fn;
    if(tail) tail->next=j;
    else head=j;
    tail=j;
    return j->data;
}
static void drain(Job *last){
    while(head && last){
        Job *j=head;
        int done=j==last;
        head=j->next;
        if(!head) tail=NULL;
        j->run(j->data);
        free(j);
        if(done) break;
    }
}
void nx_finish_jobs(void){
    while(head) drain(tail);
}
void gfx_deferred_flush(const void *key){
    Job *last=NULL;
    for(Job *j=head;j;j=j->next){
        const void *candidate;
        memcpy(&candidate,j->data,sizeof candidate);
        if(candidate==key) last=j;
    }
    // Earlier jobs may feed the matching one, preserve submission order.
    drain(last);
}
void nx_frame_size(unsigned w,unsigned h){
    check(w>0 && h>0 && w<=8192 && h<=8192,"invalid framebuffer");
    width=w; height=h;
    float picture=h*(4.f/3.f);
    if(picture>w) picture=w;
    sx=picture/GFX_FRAME_WIDTH;
    sy=(float)h/GFX_FRAME_HEIGHT;
    origin=(w-picture)*.5f;
    extent=0;
}
float gfx_wide_extent(void){
    check(width!=0,"size not configured");
    return origin/sx;
}
void gfx_set_frame_extent(float e){
    check(e>=0 && e<=gfx_wide_extent()+.001f,"invalid extent");
    extent=e;
}
static unsigned edge(float value,unsigned bound){
    if(value<=0) return 0;
    if(value>=bound) return bound;
    return (unsigned)(value+.5f);
}
int nx_map_rect(const float v[4],const int r[4],float dst[4],unsigned out[4]){
    if(!width || !(v[2]>0 && v[3]>0) || r[2]<=0 || r[3]<=0) return 0;
    dst[0]=origin+v[0]*sx; dst[1]=v[1]*sy;
    dst[2]=v[2]*sx; dst[3]=v[3]*sy;
    for(int i=0;i<4;i++) if(!isfinite(dst[i])) return 0;
    float left=r[0], right=left+r[2];
    if(left < -extent) left=-extent;
    if(right>GFX_FRAME_WIDTH+extent) right=GFX_FRAME_WIDTH+extent;
    unsigned x=edge(origin+left*sx,width), y=edge(r[1]*sy,height);
    unsigned endx=edge(origin+right*sx,width),endy=edge(((float)r[1]+r[3])*sy,height);
    if(endx<=x || endy<=y) return 0;
    out[0]=x; out[1]=y; out[2]=endx-x; out[3]=endy-y;
    return 1;
}
void gfx_begin_frame(void){
    check(width!=0,"missing framebuffer");
    nx_finish_jobs();
    nx_begin_target();
    allocated=0; extent=0;
    const unsigned full[]={0,0,width,height};
    const uint8_t black[]={0,0,0,255};
    nx_clear_target(1,1,black,1.f,full);
}
void gfx_clear(int color,int depth,const uint8_t rgba[4],float z){
    check(width && (!color || rgba) && (!depth || (z>=0 && z<=1)),"invalid clear");
    unsigned x=edge(origin-extent*sx,width);
    const unsigned rect[]={x,0,width-2*x,height};
    nx_clear_target(color,depth,rgba,z,rect);
}
GfxVertex *gfx_frame_vertices(int n){
    if(n<=0 || (unsigned)n>VERTICES-allocated) return NULL;
    if(!arena) arena=malloc(VERTICES*sizeof *arena);
    if(!arena) return NULL;
    GfxVertex *v=arena+allocated;
    allocated+=n;
    return v;
}
void gfx_draw_frame_vertices(const GfxState *s,const GfxVertex *v,int n){
    nx_finish_jobs();
    check(arena && (uintptr_t)v>=(uintptr_t)arena && n>0 && (unsigned)n<=allocated &&
          (uintptr_t)v<=(uintptr_t)(arena+allocated-n),"invalid vertex span");
    if(s->cull!=3) gfx_draw(s,GFX_PRIM_TRIANGLES,v,n,NULL,0);
}
void nx_frame_release(void){
    nx_finish_jobs();
    free(arena); arena=NULL; allocated=width=height=0;
}
float nx_frame_extent(void){return extent;}
