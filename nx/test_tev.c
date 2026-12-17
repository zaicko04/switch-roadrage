// R19: each specialised TEV program's shape (tev_variants.h) read back through nx_params: the stage
// set-up the interpreter reads from the uniforms must be what tev_variants.py wrote as literals
// (the variant source is checked against the same shape bytes in test_gx.sh).
#include "draw.h"
#include "tev_variants.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
    for(int v=0;v<NX_TEV_VARIANTS;v++){
        const unsigned char *k=nx_tev_shapes[v];
        GfxState s={0};
        static unsigned char texture[64];
        s.textures[0]=s.textures[1]=(GfxTexture*)(void*)texture;
        s.tev.numStages=k[0];
        s.tev.numTexGens=2;
        memcpy(s.tev.stages,k+1,15u*k[0]);
        NxParams p;
        const char *e=nx_params(&s,&p);
        if(e){ fprintf(stderr,"variant %d: %s\n",v,e); return 1; }
        assert(p.q[11][2]==k[0]);
        for(int i=0;i<k[0];i++){
            const GfxTevStage *t=&s.tev.stages[i];
            int n=16+4*i;
            assert(p.q[n][0]==t->texMap && p.q[n][1]==t->texCoord && p.q[n][2]==t->channel);
            for(int j=0;j<4;j++) assert(p.q[n+1][j]==t->colorIn[j] && p.q[n+2][j]==t->alphaIn[j]);
            assert(p.q[n+3][0]==t->colorOp && p.q[n+3][1]==t->colorScale);
            assert(p.q[n+3][2]==t->alphaOp && p.q[n+3][3]==t->alphaScale);
        }
    }
    printf("OK %d specialised TEV shapes match the interpreter's uniforms\n",NX_TEV_VARIANTS);
    return 0;
}
