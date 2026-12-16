#include "port/gfx.h"
#include <assert.h>
#include <stdio.h>
static int draws;
void gfx_draw(const GfxState *s,int prim,const GfxVertex *v,int nv,const uint16_t *idx,int ni){
    assert(prim==0 && nv==3 && ni==3 && idx[2]==2);
    assert(v[0].colour[0]==42);
    if(draws==0) assert(v[0].pos[0]==0);
    if(draws==1) assert(v[1].pos[2]==5 && v[1].nrm[0]==0);
    if(draws==2){
        assert(v[1].pos[2]==8 && v[1].nrm[0]==9);
        assert(s->lights[7].dir[2]==47 && s->modelview[11]==77 && s->cull==2);
    }
    draws++;
}
int main(void){
    GfxVertex v[3]={0};
    uint16_t idx[]={0,1,2};
    v[0].colour[0]=42;
    GfxMesh *m=gfx_mesh_create(0,v,3,idx,3);
    assert(m && gfx_mesh_vertex_count(m)==3);
    v[0].colour[0]=0;idx[2]=3;
    assert(!gfx_mesh_create(0,v,3,idx,3));
    GfxState *s=gfx_state_slot();
    gfx_draw_mesh(s,m);
    float *p=gfx_mesh_stream(m,0);
    for(int i=0;i<9;i++)p[i]=i;
    gfx_draw_mesh(s,m);
    p=gfx_mesh_stream(m,1);
    for(int i=0;i<18;i++)p[i]=i;
    float light[48],matrix[12]={0};
    for(int i=0;i<48;i++)light[i]=i;
    matrix[11]=77;
    gfx_draw_mesh_shared(s,light,1,matrix,2,m);
    gfx_draw_mesh_shared(s,light,1,matrix,3,m);
    assert(draws==3 && s->modelview[11]==0 && gfx_mesh_vertices(m)[1].nrm[0]==9);
    gfx_mesh_destroy(m);
    puts("OK mesh CPU: copies, index rejection, streams, shared state, culling");
}
