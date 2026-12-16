#include <assert.h>
#include <stdio.h>
#include "gx_state.h"
extern int lbl_8025A16C[28], lbl_8025A14C[8];
int main(void) {
    GfxState s = {.stencilFunc=7, .colourWrite=1, .zEnable=1, .zWrite=1};
    NxOutput o;
    const unsigned cmp[]={DkCompareOp_Never,DkCompareOp_Always,DkCompareOp_Less,DkCompareOp_Lequal,
        DkCompareOp_Greater,DkCompareOp_Gequal,DkCompareOp_Equal,DkCompareOp_NotEqual};
    const unsigned src[]={0,5,2,2,1,9,2}, dst[]={0,6,2,2,3,3,5};
    for (int i=0;i<7;i++) {
        s.blendType=lbl_8025A16C[i*4];
        s.blendSrc=lbl_8025A16C[i*4+1];
        s.blendDst=lbl_8025A16C[i*4+2];
        for(int j=0;j<8;j++) {
            s.zFunc=lbl_8025A14C[j];
            assert(nx_output(&s,&o)==NX_OK);
            assert(o.depth.depthCompareOp==cmp[j] && o.depth.depthWriteEnable);
            assert(o.color.blendEnableMask==(i!=0) && (o.write.masks&15)==7);
            assert(o.blend.colorBlendOp==(i==3?DkBlendOp_RevSub:DkBlendOp_Add));
            if(i) assert(o.blend.srcColorBlendFactor==src[i] && o.blend.dstColorBlendFactor==dst[i]);
        }
    }
    s.zEnable=0; s.stencilPass=GFX_STENCIL_INCR; s.stencilRef=12;
    assert(nx_output(&s,&o)==NX_OK && !o.depth.depthWriteEnable && o.depth.stencilTestEnable);
    assert(o.depth.stencilFrontPassOp==DkStencilOp_Incr && o.ref==12);
    s.blendType=2;
    assert(nx_output(&s,&o)==NX_LOGIC_UNSUPPORTED);
    s.blendType=1; s.blendSrc=8;
    assert(nx_output(&s,&o)==NX_INVALID);
    puts("OK host: 56 PAL blend/depth combinations, stencil, invalid states");
}
