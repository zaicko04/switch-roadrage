#include "draw.h"
#include <string.h>

const char *nx_params(const GfxState *s,NxParams *p){
    const GfxTevKey *k=&s->tev;
    if(!k->numStages || k->numStages>3 || k->numTexGens>2) return "TEV count";
    if(k->fog) return "fog unsupported";
    if(k->numChans>1) return "second raster channel unsupported";
    if(k->alphaTest && s->alphaFunc>7) return "alpha function";
    memset(p,0,sizeof *p);
    float (*q)[4]=p->q;
    memcpy(q,s->modelview,sizeof s->modelview);
    memcpy(q+3,s->projection,sizeof s->projection);
    memcpy(q+7,s->texMtx,sizeof s->texMtx);
    for(int i=0;i<k->numTexGens;i++){
        if(k->texGenSrc[i]>1) return "UV source";
        q[11][i]=k->texGenSrc[i];
    }
    q[11][2]=k->numStages;
    for(int i=0;i<4;i++) for(int j=0;j<4;j++) q[12+i][j]=s->tevColour[i][j]/255.f;
    for(int i=0;i<k->numStages;i++){
        const GfxTevStage *t=k->stages+i;
        if(t->channel!=255 && t->channel!=4) return "raster selector";
        if(t->channel==4 && (s->chans[0].enable || s->chans[2].enable)) return "lighting unsupported";
        if(t->texMap!=255 && (t->texMap>1 || t->texCoord>=k->numTexGens ||
            !s->textures[t->texMap])) return "texture binding";
        if(t->colorScale>3 || t->alphaScale>3) return "TEV scale";
        if((t->colorOp>1 && t->colorOp!=14 && t->colorOp!=15) ||
           (t->alphaOp>1 && t->alphaOp!=14 && t->alphaOp!=15)) return "TEV comparison unsupported";
        int n=16+4*i;
        q[n][0]=t->texMap; q[n][1]=t->texCoord; q[n][2]=t->channel;
        for(int j=0;j<4;j++){
            if(t->colorIn[j]>15 || t->alphaIn[j]>7) return "TEV argument";
            q[n+1][j]=t->colorIn[j]; q[n+2][j]=t->alphaIn[j];
        }
        q[n+3][0]=t->colorOp; q[n+3][1]=t->colorScale;
        q[n+3][2]=t->alphaOp; q[n+3][3]=t->alphaScale;
    }
    q[28][0]=k->alphaTest?s->alphaFunc:7; q[28][1]=s->alphaRef;
    for(int j=0;j<4;j++) q[29][j]=s->chans[j==3?2:0].mat[j]/255.f;
    q[30][0]=s->chans[0].matSrc; q[30][1]=s->chans[2].matSrc;
    return NULL;
}
