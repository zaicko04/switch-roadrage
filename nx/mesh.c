#include "frame.h"
#include "port/gfx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct GfxMesh {
    GfxVertex *v;
    uint16_t *index;
    float *stream;
    int nv, ni, prim, stride;
};

static GfxState state_slot;
GfxState *gfx_state_slot(void){return &state_slot;}

GfxMesh *gfx_mesh_create(int prim,const GfxVertex *v,int nv,const uint16_t *index,int ni){
    if(!v || prim<0 || prim>2 || nv<1 || nv>65536 || ni<0 || ni>524288 || (ni && !index))
        goto invalid;
    for(int i=0;i<ni;i++) if(index[i]>=nv) goto invalid;
    GfxMesh *m=calloc(1,sizeof *m);
    if(!m) goto oom;
    m->v=malloc(nv*sizeof *v);
    if(ni) m->index=malloc(ni*sizeof *index);
    if(!m->v || (ni && !m->index)){
        gfx_mesh_destroy(m);
        goto oom;
    }
    m->prim=prim; m->nv=nv; m->ni=ni;
    memcpy(m->v,v,nv*sizeof *v);
    if(ni) memcpy(m->index,index,ni*sizeof *index);
    return m;
invalid:
    fprintf(stderr,"NX mesh: invalid geometry (%d,%d,%d)\n",prim,nv,ni);
    return NULL;
oom:
    fprintf(stderr,"NX mesh: allocation failed\n");
    return NULL;
}

void gfx_mesh_destroy(GfxMesh *m){
    nx_finish_jobs();
    if(m){free(m->stream); free(m->index); free(m->v); free(m);}
}
int gfx_mesh_vertex_count(const GfxMesh *m){return m?m->nv:0;}
GfxVertex *gfx_mesh_vertices(GfxMesh *m){
    nx_finish_jobs();
    if(!m) return NULL;
    m->stride=0;
    return m->v;
}
float *gfx_mesh_stream(GfxMesh *m,int normals){
    nx_finish_jobs();
    if(!m) return NULL;
    if(!m->stream) m->stream=malloc(m->nv*6*sizeof(float));
    if(!m->stream){fprintf(stderr,"NX mesh: no stream memory\n");return NULL;}
    m->stride=normals?6:3;
    return m->stream;
}
void gfx_draw_mesh(const GfxState *s,GfxMesh *m){
    nx_finish_jobs();
    if(!m || !s){fprintf(stderr,"NX mesh: missing state or geometry\n");abort();}
    if(m->prim==GFX_PRIM_TRIANGLES && s->cull==3) return;
    if(m->stride){
        for(int i=0;i<m->nv;i++){
            float *src=m->stream+i*m->stride;
            memcpy(m->v[i].pos,src,3*sizeof(float));
            if(m->stride==6) memcpy(m->v[i].nrm,src+3,3*sizeof(float));
        }
        m->stride=0;
    }
    gfx_draw(s,m->prim,m->v,m->nv,m->index,m->ni);
}
void gfx_draw_mesh_shared(const GfxState *shared,const float *lights,unsigned serial,
                          const float *matrix,int cull,GfxMesh *m){
    (void)serial; // Refresh each draw until a per-frame light cache is available.
    if(!shared || !lights || !matrix || cull<0 || cull>3){
        fprintf(stderr,"NX mesh: invalid shared parameters\n");abort();
    }
    GfxState state=*shared;
    memcpy(state.modelview,matrix,sizeof state.modelview);
    state.cull=m && m->prim==GFX_PRIM_TRIANGLES?cull:0;
    for(int i=0;i<8;i++){
        memcpy(state.lights[i].pos,lights+i*6,3*sizeof(float));
        memcpy(state.lights[i].dir,lights+i*6+3,3*sizeof(float));
    }
    gfx_draw_mesh(&state,m);
}
