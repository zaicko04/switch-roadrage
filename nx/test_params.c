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
    s.tev.fog=1; s.fogStart=10; s.fogEnd=90; s.fogColour[0]=255;
    assert(!nx_params(&s,&p)); // R10: fog is drawn
    assert(p.q[31][3]==1 && p.q[30][2]==10 && p.q[30][3]==90 && p.q[31][0]==1);
    s.tev.fog=0;
    assert(!nx_params(&s,&p) && p.q[31][3]==0);
    s.chans[0].enable=1;
    assert(!nx_params(&s,&p)); // R10: COLOR0 lighting is drawn
    {   // R10: lighting inputs
        NxLights L;
        s.chans[0]=(GfxChannel){.enable=1,.ambSrc=0,.matSrc=1,.attnFn=1,.lightMask=0x21,.amb={51,102,153,255},.mat={255,0,0,128}};
        s.chans[2]=(GfxChannel){.enable=0,.lightMask=0x2};
        s.lights[0]=(GfxLight){.pos={1,2,3},.dir={0,0,-1},.a={1,0,0},.k={1,0,0},.colour={255,128,0,255}};
        s.lights[5]=(GfxLight){.pos={4,5,6},.colour={0,0,255,255}};
        s.lights[1]=(GfxLight){.pos={9,9,9},.colour={9,9,9,9}}; // only ALPHA0 (disabled) selects it
        nx_lights(&s,&L);
        assert(sizeof L==NX_LIGHT_VEC4*16 && sizeof L<=0x10000);
        assert(L.l[0][0]==1 && L.l[0][1]==0 && L.l[0][2]==1 && L.l[0][3]==1);
        assert(L.l[2][0]==1 && L.l[2][1]==0 && L.l[3][1]==1 && L.l[4][1]==1);
        assert(L.l[6][0]==51/255.f && L.l[8][3]==128/255.f);
        assert(L.l[10][2]==3 && L.l[11][2]==-1 && L.l[14][1]==128/255.f);
        assert(L.l[10+25][0]==4 && L.l[14+25][2]==1);
        assert(L.l[15][0]==0 && L.l[19][0]==0); // light 1: only a disabled channel uses it
        s.tev.numChans=2;
        assert(nx_params(&s,&p)); // COLOR1 still refused explicitly
        s.tev.numChans=1;
    }
    puts("OK host: TEV parameters, alpha, UV, COLOR0/ALPHA0 lighting inputs, fog, rejection of unsupported states");
}
