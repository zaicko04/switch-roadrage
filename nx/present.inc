// Two independent command and upload regions. Only reuse after the corresponding fence.
static DkCmdBuf dynamicCmd[FB_NUM];
static DkMemBlock dynamicMem[FB_NUM];
static DkFence done[FB_NUM];
static bool submitted[FB_NUM];
static int current=-1;
static unsigned long long waitTicks,submitTicks;
static unsigned samples;
enum { FRAME_COMMAND_BYTES=512*1024 };
// R14: GPU time per frame. Two timestamp reports per frame (start and end of its commands, 16
// bytes each: the timestamp is the second u64), read once the frame's fence has signalled.
static DkMemBlock timingMem;
static unsigned long long gpuNs,gpuMaxNs;
static unsigned gpuSamples;
static DkGpuAddr timing_addr(int slot,int end){return dkMemBlockGetGpuAddr(timingMem)+slot*32+end*16;}
static void timing_read(int slot){
    const volatile uint64_t *t=(const volatile uint64_t*)((uint8_t*)dkMemBlockGetCpuAddr(timingMem)+slot*32);
    uint64_t a=t[1],b=t[3];
    if(b>a){ uint64_t ns=dkTimestampToNs(b-a); gpuNs+=ns; if(ns>gpuMaxNs)gpuMaxNs=ns; gpuSamples++; }
}

int gfx_init(void){
    if(g_device) return 1;
    bool dock=appletGetOperationMode()==AppletOperationMode_Console;
    FB_WIDTH=dock?1920:1280;
    FB_HEIGHT=dock?1080:720;
    graphicsInitialize();
    nx_record_init(g_device,FB_WIDTH,FB_HEIGHT);
    nx_record_set_queue(g_renderQueue);
    {
        DkMemBlockMaker m;
        dkMemBlockMakerDefaults(&m,g_device,4096);
        timingMem=dkMemBlockCreate(&m);
        CHECK(timingMem);
        memset(dkMemBlockGetCpuAddr(timingMem),0,4096);
        fprintf(stderr,"[R14] output %ux%u (%s)\n",FB_WIDTH,FB_HEIGHT,dock?"dock":"handheld");
    }
    for(unsigned i=0;i<FB_NUM;i++){
        DkMemBlockMaker m;
        dkMemBlockMakerDefaults(&m,g_device,FRAME_COMMAND_BYTES);
        dynamicMem[i]=dkMemBlockCreate(&m);
        CHECK(dynamicMem[i]);
        DkCmdBufMaker c;
        dkCmdBufMakerDefaults(&c,g_device);
        dynamicCmd[i]=dkCmdBufCreate(&c);
        CHECK(dynamicCmd[i]);
        dkCmdBufAddMemory(dynamicCmd[i],dynamicMem[i],0,FRAME_COMMAND_BYTES);
    }
    return 1;
}

int nx_target_open(void){return current>=0;}
void nx_begin_target(void){
    if(current>=0 || !g_renderQueue)
        fprintf(stderr,"[R7] invalid acquisition slot=%d queue=%p\n",current,(void*)g_renderQueue);
    CHECK(current<0 && g_renderQueue);
    u64 start=armGetSystemTick();
    current=dkQueueAcquireImage(g_renderQueue,g_swapchain);
    CHECK(current>=0 && current<FB_NUM);
    if(submitted[current]){
        CHECK(dkFenceWait(&done[current],-1)==DkResult_Success);
        timing_read(current);
    }
    waitTicks+=armGetSystemTick()-start;
    DkCmdBuf cmd=dynamicCmd[current];
    dkCmdBufClear(cmd);
    dkCmdBufBarrier(cmd,DkBarrier_None,DkInvalidateFlags_Descriptors|DkInvalidateFlags_Image|DkInvalidateFlags_Shader);
    dkCmdBufReportCounter(cmd,DkCounter_Timestamp,timing_addr(current,0));
    // R18: PORT_GPUTEST=flat or tex swaps the TEV program for a test one (measurement only).
    static int gpuTest=-1;
    if(gpuTest<0){
        const char *e=getenv("PORT_GPUTEST");
        gpuTest=!e?0:!strcmp(e,"flat")?1:!strcmp(e,"tex")?2:0;
        fprintf(stderr,"[R18] fragment program: %s\n",gpuTest==1?"flat test":gpuTest==2?"texture test":"TEV");
    }
    DkShader const *shaders[]={&g_vertexShader,gpuTest?&g_testShaders[gpuTest-1]:&g_fragmentShader};
    dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,shaders,2);
    // R19: specialised TEV programs per draw (PORT_TEVSPEC=0: the interpreter for every draw).
    static int tevSpec=-1;
    if(tevSpec<0){
        const char *e=getenv("PORT_TEVSPEC");
        tevSpec=!(e&&e[0]=='0') && !gpuTest;
        fprintf(stderr,"[R19] specialised TEV programs %s (%d)\n",tevSpec?"on":"off",NX_TEV_VARIANTS);
    }
    nx_record_programs(&g_vertexShader,&g_fragmentShader,tevSpec?g_tevShaderList:NULL,tevSpec?NX_TEV_VARIANTS:0);
    nx_record_start(cmd,current);
}

void gfx_present(void){
    CHECK(current>=0);
    nx_finish_jobs();
    u64 start=armGetSystemTick();
    dkCmdBufReportCounter(dynamicCmd[current],DkCounter_Timestamp,timing_addr(current,1));
    DkCmdList list=dkCmdBufFinishList(dynamicCmd[current]);
    dkQueueSubmitCommands(g_renderQueue,g_cmdsBindFramebuffer[current]);
    dkQueueSubmitCommands(g_renderQueue,list);
    dkQueueSignalFence(g_renderQueue,&done[current],true);
    submitted[current]=true;
    dkQueuePresentImage(g_renderQueue,g_swapchain,current);
    current=-1;
    submitTicks+=armGetSystemTick()-start;
    samples++;
}
const char *gfx_take_timing(int frames){
    static char result[192];
    unsigned n=samples?samples:1, g=gpuSamples?gpuSamples:1;
    snprintf(result,sizeof result,"NX CPU samples=%u/%d acquire=%u us submit=%u us | GPU %u frames avg=%u us max=%u us",
        samples,frames,(unsigned)(armTicksToNs(waitTicks)/1000/n),(unsigned)(armTicksToNs(submitTicks)/1000/n),
        gpuSamples,(unsigned)(gpuNs/1000/g),(unsigned)(gpuMaxNs/1000));
    waitTicks=submitTicks=samples=0;
    gpuNs=gpuMaxNs=0; gpuSamples=0;
    return result;
}
unsigned gfx_free_bytes(void){
    u64 available,used;
    Result a=svcGetInfo(&available,InfoType_TotalMemorySize,CUR_PROCESS_HANDLE,0);
    Result b=svcGetInfo(&used,InfoType_UsedMemorySize,CUR_PROCESS_HANDLE,0);
    if(R_FAILED(a)||R_FAILED(b)){
        fprintf(stderr,"NX memory query failed %x %x\n",a,b);
        return 0;
    }
    return available>used?(unsigned)(available-used):0;
}
