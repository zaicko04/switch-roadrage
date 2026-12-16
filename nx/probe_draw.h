#include "draw.h"
static GfxTexture *checker;
static GfxMesh *checkMesh;
static void init_checker(void){
    checker=gfx_texture_create(8,8,1,GFX_FORMAT_RGBA8);
    uint8_t row[8][4];
    for(int y=0;y<8;y++){
        for(int x=0;x<8;x++){
            bool odd=(x+y)&1;
            row[x][0]=odd?255:20; row[x][1]=odd?190:215;
            row[x][2]=odd?30:235; row[x][3]=255;
        }
        gfx_texture_upload_rows(checker,0,y,1,row);
    }
    const GfxVertex vertices[]={
        {.pos={-.56f,.75f,-.5f},.uv={{0,0}}},
        {.pos={.56f,.75f,-.5f},.uv={{1,0}}},
        {.pos={.56f,-.75f,-.5f},.uv={{1,1}}},
        {.pos={-.56f,-.75f,-.5f},.uv={{0,1}}}};
    const uint16_t indices[]={0,1,2,2,3,0};
    checkMesh=gfx_mesh_create(GFX_PRIM_TRIANGLES,vertices,4,indices,6);
    CHECK(checkMesh);
}
static void record_checker(unsigned frame){
    gfx_begin_frame();
    float e=(frame/180)%2?gfx_wide_extent():0.f;
    gfx_set_frame_extent(e);
    const uint8_t blue[]={32,75,122,255};
    gfx_clear(1,1,blue,1.f);
    GfxState s={.viewport={0,0,640,528},.scissor={0,0,640,528},
        .zEnable=1,.zWrite=1,.zFunc=1,.stencilFunc=7,.colourWrite=1,.alphaWrite=1,.textures={checker}};
    s.modelview[0]=s.modelview[5]=s.modelview[10]=1;
    s.projection[0]=s.projection[5]=s.projection[10]=s.projection[15]=1;
    s.texMtx[0][0]=s.texMtx[0][5]=1;
    s.tev.numStages=s.tev.numTexGens=1;
    s.tev.stages[0]=(GfxTevStage){.channel=255,.colorIn={15,15,15,8},.alphaIn={7,7,7,4}};
    s.modelview[3]=((int)(frame%180)-90)/360.f;
    gfx_draw_mesh(&s,checkMesh);
}
