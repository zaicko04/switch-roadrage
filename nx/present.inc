// Two independent command and upload regions. Only reuse after the corresponding fence.
static DkCmdBuf dynamicCmd[FB_NUM];
static DkMemBlock dynamicMem[FB_NUM];
static DkFence done[FB_NUM];
static bool submitted[FB_NUM];
static int current=-1;
static unsigned long long waitTicks,submitTicks;
static unsigned samples;
enum { FRAME_COMMAND_BYTES=512*1024 };

int gfx_init(void){
    if(g_device) return 1;
    bool dock=appletGetOperationMode()==AppletOperationMode_Console;
    FB_WIDTH=dock?1920:1280;
    FB_HEIGHT=dock?1080:720;
    graphicsInitialize();
    nx_record_init(g_device,FB_WIDTH,FB_HEIGHT);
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
    if(submitted[current]) CHECK(dkFenceWait(&done[current],-1)==DkResult_Success);
    waitTicks+=armGetSystemTick()-start;
    DkCmdBuf cmd=dynamicCmd[current];
    dkCmdBufClear(cmd);
    dkCmdBufBarrier(cmd,DkBarrier_None,DkInvalidateFlags_Descriptors|DkInvalidateFlags_Image|DkInvalidateFlags_Shader);
    DkShader const *shaders[]={&g_vertexShader,&g_fragmentShader};
    dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,shaders,2);
    nx_record_start(cmd,current);
}

void gfx_present(void){
    CHECK(current>=0);
    nx_finish_jobs();
    u64 start=armGetSystemTick();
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
    static char result[128];
    unsigned n=samples?samples:1;
    snprintf(result,sizeof result,"NX CPU samples=%u/%d acquire=%u us submit=%u us",samples,frames,
        (unsigned)(armTicksToNs(waitTicks)/1000/n),(unsigned)(armTicksToNs(submitTicks)/1000/n));
    waitTicks=submitTicks=samples=0;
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
