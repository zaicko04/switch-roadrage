#include "draw.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    GfxState s={0};
    NxParams p;
    assert(sizeof p==512 && nx_params(&s,&p));
    s.tev.numStages=3;
    s.tev.numTexGens=2;
    s.tev.texGenSrc[1]=1;
    s.tev.alphaTest=1;
    s.alphaFunc=5; s.alphaRef=128;
    s.tevColour[1][3]=255;
    for(int i=0;i<3;i++){
        s.tev.stages[i]=(GfxTevStage){.texMap=255,.channel=4,.colorOp=i==2?15:i,.alphaScale=i};
    }
    assert(!nx_params(&s,&p));
    assert(p.q[11][2]==3 && p.q[11][1]==1 && p.q[13][3]==1);
    assert(p.q[27][0]==15 && p.q[27][3]==2 && p.q[28][0]==5 && p.q[28][1]==128);
    s.tev.stages[2].texMap=1;
    assert(nx_params(&s,&p));
    s.textures[1]=(GfxTexture*)(void*)&p;
    assert(!nx_params(&s,&p));
    s.tev.stages[2].alphaIn[0]=8;
    assert(nx_params(&s,&p));
    s.tev.stages[2].alphaIn[0]=7;
    s.tev.fog=1;
    assert(nx_params(&s,&p));
    s.tev.fog=0;
    s.chans[0].enable=1;
    assert(nx_params(&s,&p));
    puts("OK host: TEV parameters, alpha, UV, rejection of unsupported states");
}
