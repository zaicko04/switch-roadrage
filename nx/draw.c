#include "frame.h"
#include "draw.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <stdarg.h>
// R12: the game's log (nx/platform.c) when linked in; the triangle and checker tests link this
// file without it and keep writing to stderr directly.
void port_log(const char *fmt,...) __attribute__((weak));
void nx_log_flush(void) __attribute__((weak));
static void dlog(const char *fmt,...){
    char line[256];
    va_list a; va_start(a,fmt); vsnprintf(line,sizeof line,fmt,a); va_end(a);
    if(port_log) port_log("%s",line); else fprintf(stderr,"%s\n",line);
}
#define REQUIRE(x) do {if(!(x)){dlog("NX draw failed at %d: %s",__LINE__,#x);if(nx_log_flush)nx_log_flush();abort();}}while(0)
// R12: 16 MB of per-frame data per bank (4 MB ran out in the first race frame, R11 boot.log).
enum { CAP=16*1024*1024, SLOTS=2048 };
typedef struct Storage {
    DkMemBlock mem;
    DkImage image;
    unsigned refs;
    unsigned tiled; // R14: block-linear with the full mip chain (filled by GPU copies)
} Storage;
struct GfxTexture {
    Storage *storage;
    unsigned pitch;
    int w,h,rows;
    int levels; // R11: the levels the game asked for
    // R14: a tiled texture's level being uploaded: its rows go to a staging block, copied into
    // the image by the GPU once the level is complete.
    int tiled, stLevel, stRows;
    DkMemBlock staging;
};
// R14: mipmapped textures are block-linear images with every level (PORT_TILED=0: R11 behaviour,
// pitch-linear base level only). Pitch-linear images take one level on this GPU and are slow to
// sample; GameCube textures with mips are what the race locations use.
static DkQueue upQueue;
static DkCmdBuf upCmd;
typedef struct Pending { DkMemBlock mem; DkFence fence; struct Pending *next; } Pending;
static Pending *pending;
static unsigned pendingCount; // R16: staging blocks whose copies may still be running
static unsigned tiledTextures,tiledCopies;
static int tiled_on(void){
    static int on=-1;
    // R17: off by default until it is proven on console (R15 and R16 closed loading a race with
    // it). PORT_TILED=1 in env.txt turns it on for testing; off is R13's base-level path.
    if(on<0){ const char *e=getenv("PORT_TILED"); on=e&&e[0]=='1'; dlog("[R17] tiled mip textures %s",on?"ON (PORT_TILED=1)":"off"); }
    return on;
}
void nx_record_set_queue(DkQueue q){ upQueue=q; }
// R19: specialised TEV programs. bound: the variant this frame's command buffer has bound
// (-1: the interpreter, bound by the frame start).
#include "tev_variants.h"
static const DkShader *progVs,*progInterp,*const *progSpecial;
static int progCount,progBound=-1;
static unsigned tevSpecial,tevInterpreted;
void nx_record_programs(const DkShader *vs,const DkShader *interpreter,const DkShader *const *special,int count){
    progVs=vs; progInterp=interpreter; progSpecial=special; progCount=special?count:0;
}
static int tev_variant(const GfxTevKey *k){
    unsigned char shape[46];
    memset(shape,0,sizeof shape);
    shape[0]=k->numStages;
    _Static_assert(sizeof(GfxTevStage)==15,"GfxTevStage layout");
    memcpy(shape+1,k->stages,15u*k->numStages);
    static int last=-2; static unsigned char lastShape[46];
    if(last!=-2 && !memcmp(shape,lastShape,sizeof shape)) return last;
    int found=-1;
    for(int i=0;i<NX_TEV_VARIANTS;i++) if(!memcmp(shape,nx_tev_shapes[i],sizeof shape)){ found=i; break; }
    memcpy(lastShape,shape,sizeof shape); last=found;
    return found;
}
// Staging blocks whose copies the GPU has finished.
static void reap(bool all){
    Pending **pp=&pending;
    while(*pp){
        Pending *p=*pp;
        if(dkFenceWait(&p->fence,all?-1:0)==DkResult_Success){
            dkMemBlockDestroy(p->mem); *pp=p->next; free(p); pendingCount--;
        }else pp=&p->next;
    }
}
// R11: mipmapped textures (the race locations) are drawn from their base level, as the Vita
// backend does for textures that are not a power of two. deko3d's pitch-linear images take one
// level; full mip chains need block-linear images filled by GPU copies (next step). Counted and
// logged, never dropped silently.
static unsigned mipTextures,mipUploadsSkipped;
static DkDevice device;
static DkCmdBuf cb;
static DkMemBlock pool,banks[2];
static unsigned draws,vertices;
static unsigned used,slot,active;
typedef struct { Storage *storage; unsigned mode; } Binding;
static Binding held[2][SLOTS];
static unsigned count[2];
// A bank retains each descriptor's backing store until its GPU fence completes.
static void drop(Storage *p){
    if(!--p->refs){dkMemBlockDestroy(p->mem); free(p);}
}
static void retire(unsigned bank){
    for(unsigned i=0;i<count[bank];i++) drop(held[bank][i].storage);
    count[bank]=0;
}
static unsigned lookup[4096];
static GfxTexture *white;
static uint8_t *cpu;
static DkGpuAddr gpu;

static unsigned peakReported; // R12: highest per-frame use reported so far (quarters of CAP)
static unsigned reserve(unsigned n){
    unsigned offset=(used+255)&~255u;
    if(!(offset<=CAP && n<=CAP-offset)) dlog("[R12] frame data full: %u bytes used, %u asked, %u draws",used,n,draws);
    REQUIRE(offset<=CAP && n<=CAP-offset);
    used=offset+n;
    unsigned q=used/(CAP/4);
    if(q>=2 && q>peakReported){ peakReported=q; dlog("[R12] frame data above %u%% of %u MB (%u draws so far)",q*25,CAP>>20,draws); }
    return offset;
}
static unsigned unlitLights; // R12: one zero NxLights per frame for the draws without lighting
static DkMemBlock memory(unsigned size){
    DkMemBlockMaker m;
    dkMemBlockMakerDefaults(&m,device,(size+4095)&~4095u);
    DkMemBlock b=dkMemBlockCreate(&m);
    REQUIRE(b && dkMemBlockGetCpuAddr(b));
    return b;
}
static Storage *allocate_storage(GfxTexture *t){
    Storage *p=malloc(sizeof *p);
    REQUIRE(p);
    p->refs=1;
    p->tiled=t->tiled;
    DkImageLayoutMaker m;
    dkImageLayoutMakerDefaults(&m,device);
    m.format=DkImageFormat_RGBA8_Unorm;
    m.dimensions[0]=t->w; m.dimensions[1]=t->h;
    if(t->tiled) m.mipLevels=t->levels;
    else{ m.flags=DkImageFlags_PitchLinear; m.pitchStride=t->pitch; }
    DkImageLayout layout;
    dkImageLayoutInitialize(&layout,&m);
    p->mem=memory(dkImageLayoutGetSize(&layout));
    dkImageInitialize(&p->image,&layout,p->mem,0);
    return p;
}
GfxTexture *gfx_texture_create(int w,int h,int levels,int format){
    REQUIRE(device && levels>=1 && levels<=13 && format==GFX_FORMAT_RGBA8 && w>0 && h>0 && w<=4096 && h<=4096);
    GfxTexture *t=calloc(1,sizeof *t);
    REQUIRE(t);
    t->w=w; t->h=h; t->pitch=(w*4+63)&~63u; t->levels=levels;
    t->tiled=levels>1 && upQueue && tiled_on();
    if(t->tiled){
        if(tiledTextures++<2 || !(tiledTextures&(tiledTextures-1)))
            dlog("[R14] tiled texture %dx%d, %d levels (%u tiled textures, %u level copies)",w,h,levels,tiledTextures,tiledCopies);
    }else if(levels>1 && (mipTextures++<4 || !(mipTextures&(mipTextures-1))))
        dlog("[R11] texture %dx%d with %d levels: base level only (%u such textures, %u level uploads not stored)",
                w,h,levels,mipTextures,mipUploadsSkipped);
    t->storage=allocate_storage(t);
    return t;
}
// R14: rows of a tiled texture's level: into the level's staging block; the complete level is
// copied into the image on the render queue (before any later frame's draws).
static void upload_tiled(GfxTexture *t,int level,int y,int rows,const void *pixels){
    int lw=t->w>>level, lh=t->h>>level;
    if(lw<1) lw=1;
    if(lh<1) lh=1;
    REQUIRE(y>=0 && rows>0 && rows<=lh-y && (y==0 || (level==t->stLevel && y==t->stRows && t->staging)));
    if(!y){
        // R16: free the staging blocks of finished copies now, not only at the next frame: a
        // location load uploads hundreds of mipmapped textures within a few frames. Past 256
        // outstanding blocks, wait for the GPU (each block is a kernel memory mapping).
        reap(pendingCount>=256);
        if(t->staging){ dkMemBlockDestroy(t->staging); t->staging=NULL; } // an unfinished level
        if(t->storage->refs>1){
            // still read by a frame in flight: new storage (the game re-uploads every dirty level)
            Storage *old=t->storage;
            t->storage=allocate_storage(t);
            drop(old);
            t->rows=0;
        }
        t->staging=memory((unsigned)lw*lh*4+4096);
        t->stLevel=level; t->stRows=0;
    }
    uint8_t *dst=dkMemBlockGetCpuAddr(t->staging);
    memcpy(dst+(size_t)y*lw*4,pixels,(size_t)rows*lw*4);
    t->stRows=y+rows;
    if(t->stRows<lh) return;
    // the level is complete: copy it on the GPU
    unsigned cmdAt=((unsigned)lw*lh*4+255)&~255u;
    dkCmdBufAddMemory(upCmd,t->staging,cmdAt,4096-(cmdAt-(unsigned)lw*lh*4));
    DkImageView view;
    dkImageViewDefaults(&view,&t->storage->image);
    view.mipLevelOffset=level; view.mipLevelCount=1;
    DkCopyBuf src={dkMemBlockGetGpuAddr(t->staging),0,0};
    DkImageRect rect={0,0,0,(uint32_t)lw,(uint32_t)lh,1};
    dkCmdBufCopyBufferToImage(upCmd,&src,&view,&rect,0);
    dkCmdBufBarrier(upCmd,DkBarrier_Full,DkInvalidateFlags_Image);
    dkQueueSubmitCommands(upQueue,dkCmdBufFinishList(upCmd));
    Pending *p=calloc(1,sizeof *p);
    REQUIRE(p);
    p->mem=t->staging; t->staging=NULL;
    dkQueueSignalFence(upQueue,&p->fence,true);
    dkCmdBufClear(upCmd);
    p->next=pending; pending=p; pendingCount++;
    tiledCopies++;
    if(!level) t->rows=t->h;
}
void gfx_texture_upload_rows(GfxTexture *t,int level,int y,int rows,const void *pixels){
    REQUIRE(t && pixels && level>=0 && level<t->levels);
    if(t->tiled){ upload_tiled(t,level,y,rows,pixels); return; }
    if(level){mipUploadsSkipped++; return;} // R11: see mipTextures
    REQUIRE(y>=0 && rows>0 && rows<=t->h-y && (y==0 || y==t->rows));
    if(!y && t->storage->refs>1){
        Storage *old=t->storage;
        t->storage=allocate_storage(t);
        drop(old);
    }
    uint8_t *dst=dkMemBlockGetCpuAddr(t->storage->mem);
    for(int i=0;i<rows;i++) memcpy(dst+(y+i)*t->pitch,(const uint8_t*)pixels+i*4*t->w,4*t->w);
    t->rows=y+rows;
}
void gfx_texture_upload(GfxTexture *t,int level,const void *pixels){
    REQUIRE(t && level>=0);
    // R16: a whole level is that level's rows (R14 passed the base height for every level, which
    // the tiled upload rejected: R15 boot.log, "NX draw failed at 142" on the first race texture).
    int lh=t->h>>level;
    gfx_texture_upload_rows(t,level,0,lh<1?1:lh,pixels);
}
void gfx_texture_destroy(GfxTexture *t){
    if(t){ if(t->staging) dkMemBlockDestroy(t->staging); drop(t->storage); free(t); }
}
void nx_record_init(DkDevice dev,unsigned w,unsigned h){
    REQUIRE(!device && dev && w && h);
    device=dev;
    nx_frame_size(w,h);
    for(int i=0;i<2;i++) banks[i]=memory(CAP);
    DkCmdBufMaker c;
    dkCmdBufMakerDefaults(&c,device);
    upCmd=dkCmdBufCreate(&c);
    REQUIRE(upCmd);
    white=gfx_texture_create(1,1,1,GFX_FORMAT_RGBA8);
    uint32_t pixel=~0u;
    gfx_texture_upload(white,0,&pixel);
}
void nx_record_start(DkCmdBuf cmd,unsigned bank){
    REQUIRE(device && cmd && bank<2);
    retire(bank);
    reap(false);
    active=bank;
    progBound=-1; // the frame start binds the interpreter
    static unsigned frames;
    if(progCount && ++frames%600==0){
        dlog("[R19] TEV draws over 600 frames: %u specialised, %u interpreted",tevSpecial,tevInterpreted);
        tevSpecial=tevInterpreted=0;
    }
    memset(lookup,0,sizeof lookup);
    cb=cmd;
    pool=banks[bank];
    cpu=dkMemBlockGetCpuAddr(pool);
    gpu=dkMemBlockGetGpuAddr(pool);
    used=slot=0;
    unlitLights=0;
    unsigned images=reserve(SLOTS*sizeof(DkImageDescriptor));
    unsigned samplers=reserve(SLOTS*sizeof(DkSamplerDescriptor));
    dkCmdBufBindImageDescriptorSet(cb,gpu+images,SLOTS);
    dkCmdBufBindSamplerDescriptorSet(cb,gpu+samplers,SLOTS);
    const DkVtxBufferState buffer={sizeof(GfxVertex),0};
    const DkVtxAttribState a[]={
        {.offset=offsetof(GfxVertex,pos),.size=DkVtxAttribSize_3x32,.type=DkVtxAttribType_Float},
        {.offset=offsetof(GfxVertex,colour),.size=DkVtxAttribSize_4x8,.type=DkVtxAttribType_Unorm},
        {.offset=offsetof(GfxVertex,uv),.size=DkVtxAttribSize_2x32,.type=DkVtxAttribType_Float},
        {.offset=offsetof(GfxVertex,uv)+8,.size=DkVtxAttribSize_2x32,.type=DkVtxAttribType_Float},
        {.offset=offsetof(GfxVertex,nrm),.size=DkVtxAttribSize_3x32,.type=DkVtxAttribType_Float}}; // R10
    dkCmdBufBindVtxBufferState(cb,&buffer,1);
    dkCmdBufBindVtxAttribState(cb,a,5);
}
// The caller must have waited for queue completion before releasing a recording.
void nx_record_release(void){
    nx_frame_release();
    retire(0); retire(1);
    reap(true);
    if(upCmd){ dkCmdBufDestroy(upCmd); upCmd=NULL; }
    gfx_texture_destroy(white);
    for(int i=0;i<2;i++) dkMemBlockDestroy(banks[i]);
    pool=NULL; device=NULL; cb=NULL;
}
static DkResHandle texture(GfxTexture *t,unsigned s,unsigned v,bool linear){
    REQUIRE(t && s<3 && v<3 && t->rows==t->h);
    unsigned mode=s+3*v+9*linear;
    unsigned at=(((uintptr_t)t->storage>>3)*2654435761u+mode)&4095;
    while(lookup[at]){
        unsigned i=lookup[at]-1;
        Binding entry=held[active][i];
        if(entry.storage==t->storage && entry.mode==mode) return dkMakeTextureHandle(i,i);
        at=(at+1)&4095;
    }
    REQUIRE(slot<SLOTS);
    lookup[at]=slot+1;
    held[active][slot]=(Binding){t->storage,mode};
    count[active]=slot+1;
    t->storage->refs++;
    DkImageView view;
    dkImageViewDefaults(&view,&t->storage->image);
    dkImageDescriptorInitialize((DkImageDescriptor*)cpu+slot,&view,false,false);
    static const DkWrapMode wrapModes[]={DkWrapMode_ClampToEdge,DkWrapMode_Repeat,DkWrapMode_MirroredRepeat};
    DkSampler sampler;
    dkSamplerDefaults(&sampler);
    sampler.wrapMode[0]=wrapModes[s]; sampler.wrapMode[1]=wrapModes[v];
    if(linear) sampler.minFilter=sampler.magFilter=DkFilter_Linear;
    if(t->storage->tiled) sampler.mipFilter=linear?DkMipFilter_Linear:DkMipFilter_Nearest; // R14
    dkSamplerDescriptorInitialize((DkSamplerDescriptor*)(cpu+SLOTS*sizeof(DkImageDescriptor))+slot,&sampler);
    unsigned id=slot++;
    return dkMakeTextureHandle(id,id);
}
// R18: every distinct TEV program shape the game uses is logged once ("[R18 tev] n hex"): the
// list from real races is the input for the specialised fragment programs (as LM-NX's precompiled
// state list). The key is GfxTevKey with unused stages cleared, plus the alpha compare.
static void tev_seen(const GfxState *s){
    enum { MAX=1024 };
    static uint8_t keys[MAX][sizeof(GfxTevKey)+1];
    static unsigned n,full;
    uint8_t k[sizeof(GfxTevKey)+1];
    memset(k,0,sizeof k);
    GfxTevKey t=s->tev;
    for(int i=t.numStages;i<3;i++) memset(&t.stages[i],0,sizeof t.stages[i]);
    for(int i=t.numTexGens;i<2;i++) t.texGenSrc[i]=0;
    t.pad=0;
    memcpy(k,&t,sizeof t);
    k[sizeof t]=t.alphaTest?(uint8_t)s->alphaFunc:7;
    static uint16_t table[4096]; // index+1 into keys, open addressing on an FNV-1a hash
    uint32_t h=2166136261u;
    for(unsigned i=0;i<sizeof k;i++) h=(h^k[i])*16777619u;
    for(unsigned j=h&4095;;j=(j+1)&4095){
        if(!table[j]){
            if(n==MAX){ if(!full++) dlog("[R18 tev] more than %d program shapes",MAX); return; }
            memcpy(keys[n++],k,sizeof k);
            table[j]=(uint16_t)n;
            break;
        }
        if(!memcmp(keys[table[j]-1],k,sizeof k)) return;
    }
    char hex[2*sizeof k+1];
    for(unsigned i=0;i<sizeof k;i++) snprintf(hex+2*i,3,"%02x",k[i]);
    dlog("[R18 tev] %u %s",n,hex);
}
void gfx_draw(const GfxState *s,int prim,const GfxVertex *verts,int nv,const uint16_t *idx,int ni){
    nx_finish_jobs();
    REQUIRE(pool && s && verts && nv>0 && nv<=65536 && ni>=0 && ni<=CAP/2 && (!ni || idx));
    REQUIRE(prim>=0 && prim<=2 && s->cull<=2);
    for(int i=0;i<ni;i++) REQUIRE(idx[i]<nv);
    NxParams params;
    const char *error=nx_params(s,&params);
    if(error){
        // R11: a GX state this backend does not draw yet: the draw is left out and reported (the
        // first time per reason, then every 600th), so one run lists every missing feature.
        static const char *reasons[16]; static unsigned counts[16];
        int k=0;
        while(k<16 && reasons[k] && reasons[k]!=error) k++;
        if(k<16){
            if(!reasons[k]) reasons[k]=error;
            if(counts[k]++%600==0) dlog("[R11] draw not supported yet (%s): %u skipped",error,counts[k]);
        }
        return;
    }
    tev_seen(s);
    if(progCount){
        int want=tev_variant(&s->tev);
        if(want>=progCount) want=-1;
        if(want<0) tevInterpreted++; else tevSpecial++;
        if(want!=progBound){
            DkShader const *shaders[]={progVs,want<0?progInterp:progSpecial[want]};
            dkCmdBufBindShaders(cb,DkStageFlag_GraphicsMask,shaders,2);
            progBound=want;
        }
    }
    NxOutput output;
    REQUIRE(nx_output(s,&output)==NX_OK);
    nx_bind_output(cb,&output);
    DkRasterizerState rs;
    dkRasterizerStateDefaults(&rs);
    rs.frontFace=DkFrontFace_CW;
    rs.cullMode=s->cull;
    dkCmdBufBindRasterizerState(cb,&rs);
    float v[4];
    unsigned r[4];
    if(!nx_map_rect(s->viewport,s->scissor,v,r)) return;
    DkViewport vp={v[0],v[1],v[2],v[3],0,1};
    DkScissor sc={r[0],r[1],r[2],r[3]};
    dkCmdBufSetViewports(cb,0,&vp,1);
    dkCmdBufSetScissors(cb,0,&sc,1);
    DkResHandle handles[2];
    for(int i=0;i<2;i++){
        bool active=false;
        for(int j=0;j<s->tev.numStages;j++) active|=s->tev.stages[j].texMap==i;
        handles[i]=active?texture(s->textures[i],s->wrapS[i],s->wrapT[i],s->linear[i]):texture(white,0,0,false);
    }
    dkCmdBufBindTextures(cb,DkStage_Fragment,0,handles,2);
    NxLights lights;
    unsigned u=reserve(sizeof params),lu,b;
    memcpy(cpu+u,&params,sizeof params);
    if(s->chans[0].enable || s->chans[2].enable){
        nx_lights(s,&lights);
        lu=reserve(sizeof lights);
        memcpy(cpu+lu,&lights,sizeof lights);
    }else{
        if(!unlitLights){ unlitLights=reserve(sizeof lights)+1; memset(cpu+unlitLights-1,0,sizeof lights); }
        lu=unlitLights-1;
    }
    b=reserve(nv*sizeof *verts);
    memcpy(cpu+b,verts,nv*sizeof *verts);
    dkCmdBufBindUniformBuffer(cb,DkStage_Vertex,0,gpu+u,sizeof params);
    dkCmdBufBindUniformBuffer(cb,DkStage_Vertex,1,gpu+lu,sizeof lights);
    dkCmdBufBindUniformBuffer(cb,DkStage_Fragment,0,gpu+u,sizeof params);
    dkCmdBufBindVtxBuffer(cb,0,gpu+b,nv*sizeof *verts);
    static const DkPrimitive primitives[]={DkPrimitive_Triangles,DkPrimitive_Lines,DkPrimitive_Points};
    draws++; vertices+=ni?ni:nv;
    if(ni){
        unsigned off=reserve(ni*2);
        memcpy(cpu+off,idx,ni*2);
        dkCmdBufBindIdxBuffer(cb,DkIdxFormat_Uint16,gpu+off);
        dkCmdBufDrawIndexed(cb,primitives[prim],ni,1,0,0,0);
    }else dkCmdBufDraw(cb,primitives[prim],nv,1,0,0);
}

void nx_clear_target(int color,int depth,const uint8_t rgba[4],float z,const unsigned r[4]){
    REQUIRE(cb && pool);
    DkScissor sc={r[0],r[1],r[2],r[3]};
    dkCmdBufSetScissors(cb,0,&sc,1);
    if(color) dkCmdBufClearColorFloat(cb,0,DkColorMask_RGBA,rgba[0]/255.f,rgba[1]/255.f,rgba[2]/255.f,rgba[3]/255.f);
    if(depth) dkCmdBufClearDepthStencil(cb,true,z,255,0);
}

void gfx_take_stats(int *count,int *verts){
    if(count) *count=(int)draws;
    if(verts) *verts=(int)vertices;
    draws=vertices=0;
}
