// Adapted from switchbrew/switch-examples deko_basic (public domain)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <switch.h>
#include <deko3d.h>

// Define the desired number of framebuffers
#define FB_NUM 2

static unsigned FB_WIDTH, FB_HEIGHT;
#include "shaders.h"
#include "tev_variants.h" // R19
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"NX failed at %d: %s\n",__LINE__,#x); abort(); } } while(0)
_Static_assert(sizeof(void*) == 4 && sizeof(DkGpuAddr)==8, "wrong ABI");
_Static_assert(sizeof(DkImageLayoutMaker)==36, "check enum ABI");
// Define the size of the memory block that will hold code
#define CODEMEMSIZE (256*1024) // R19: room for the specialised TEV programs

// Define the size of the memory block that will hold command lists
#define CMDMEMSIZE (16*1024)

static DkDevice g_device;
static DkMemBlock g_framebufferMemBlock;
static DkImage g_framebuffers[FB_NUM];
#ifdef NX_CHECKER
static DkImage depthImages[FB_NUM];
static DkMemBlock depthMemory;
#endif
static DkSwapchain g_swapchain;

static DkMemBlock g_codeMemBlock;
static uint32_t g_codeMemOffset;
static DkShader g_vertexShader;
static DkShader g_fragmentShader;
#ifdef NX_CHECKER
static DkShader g_testShaders[2]; // R18: PORT_GPUTEST=flat / tex
static DkShader g_tevShaders[16]; // R19: specialised TEV programs (tev_variants.py)
static const DkShader *g_tevShaderList[16];
#endif

static DkMemBlock g_cmdbufMemBlock;
static DkCmdBuf g_cmdbuf;
static DkCmdList g_cmdsBindFramebuffer[FB_NUM];
#ifndef NX_CHECKER
static DkCmdList g_cmdsRender;
#endif

static DkQueue g_renderQueue;
#ifdef NX_CHECKER
#include "draw.h"
#include "frame.h"
#ifndef NX_BACKEND
#include "probe_draw.h"
#endif
#endif

static void loadShader(DkShader* pShader, const unsigned char *data, size_t size)
{
    uint32_t codeOffset = g_codeMemOffset;
    CHECK(size >= 24 && !memcmp(data,"DKSH",4) && size <= CODEMEMSIZE-codeOffset);
    g_codeMemOffset += (size + DK_SHADER_CODE_ALIGNMENT - 1) & ~(DK_SHADER_CODE_ALIGNMENT - 1);
    memcpy((uint8_t*)dkMemBlockGetCpuAddr(g_codeMemBlock)+codeOffset, data, size);
    // Initialize the user provided shader object with the code we've just loaded
    DkShaderMaker shaderMaker;
    dkShaderMakerDefaults(&shaderMaker, g_codeMemBlock, codeOffset);
    dkShaderInitialize(pShader, &shaderMaker);
    CHECK(dkShaderIsValid(pShader));
}

// This function creates all the necessary graphical resources.
static void graphicsInitialize(void)
{
    // Create the device, which is the root object
    DkDeviceMaker deviceMaker;
    dkDeviceMakerDefaults(&deviceMaker);
    g_device = dkDeviceCreate(&deviceMaker);
    CHECK(g_device);

    // Calculate layout for the framebuffers
    DkImageLayoutMaker imageLayoutMaker;
    dkImageLayoutMakerDefaults(&imageLayoutMaker, g_device);
    imageLayoutMaker.flags = DkImageFlags_UsageRender | DkImageFlags_UsagePresent | DkImageFlags_HwCompression;
    imageLayoutMaker.format = DkImageFormat_RGBA8_Unorm;
    imageLayoutMaker.dimensions[0] = FB_WIDTH;
    imageLayoutMaker.dimensions[1] = FB_HEIGHT;

    // Calculate layout for the framebuffers
    DkImageLayout framebufferLayout;
    dkImageLayoutInitialize(&framebufferLayout, &imageLayoutMaker);

    // Retrieve necessary size and alignment for the framebuffers
    uint32_t framebufferSize  = dkImageLayoutGetSize(&framebufferLayout);
    uint32_t framebufferAlign = dkImageLayoutGetAlignment(&framebufferLayout);
    framebufferSize = (framebufferSize + framebufferAlign - 1) &~ (framebufferAlign - 1);

    // Create a memory block that will host the framebuffers
    DkMemBlockMaker memBlockMaker;
    dkMemBlockMakerDefaults(&memBlockMaker, g_device, FB_NUM*framebufferSize);
    memBlockMaker.flags = DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image;
    g_framebufferMemBlock = dkMemBlockCreate(&memBlockMaker);
    CHECK(g_framebufferMemBlock);

    // Initialize the framebuffers with the layout and backing memory we've just created
    DkImage const* swapchainImages[FB_NUM];
    for (unsigned i = 0; i < FB_NUM; i ++)
    {
        swapchainImages[i] = &g_framebuffers[i];
        dkImageInitialize(&g_framebuffers[i], &framebufferLayout, g_framebufferMemBlock, i*framebufferSize);
    }

#ifdef NX_CHECKER
    imageLayoutMaker.flags=DkImageFlags_UsageRender;
    imageLayoutMaker.format=DkImageFormat_Z24S8;
    DkImageLayout depthLayout;
    dkImageLayoutInitialize(&depthLayout,&imageLayoutMaker);
    unsigned align=dkImageLayoutGetAlignment(&depthLayout);
    if(align<DK_MEMBLOCK_ALIGNMENT) align=DK_MEMBLOCK_ALIGNMENT;
    unsigned stride=(dkImageLayoutGetSize(&depthLayout)+align-1)&~(align-1);
    dkMemBlockMakerDefaults(&memBlockMaker,g_device,FB_NUM*stride);
    memBlockMaker.flags=DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image;
    depthMemory=dkMemBlockCreate(&memBlockMaker);
    CHECK(depthMemory);
    for(unsigned i=0;i<FB_NUM;i++)
        dkImageInitialize(&depthImages[i],&depthLayout,depthMemory,i*stride);
#endif
    // Create a swapchain out of the framebuffers we've just initialized
    DkSwapchainMaker swapchainMaker;
    dkSwapchainMakerDefaults(&swapchainMaker, g_device, nwindowGetDefault(), swapchainImages, FB_NUM);
    g_swapchain = dkSwapchainCreate(&swapchainMaker);
    CHECK(g_swapchain);

    // Create a memory block onto which we will load shader code
    dkMemBlockMakerDefaults(&memBlockMaker, g_device, CODEMEMSIZE);
    memBlockMaker.flags = DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached | DkMemBlockFlags_Code;
    g_codeMemBlock = dkMemBlockCreate(&memBlockMaker);
    CHECK(g_codeMemBlock);
    g_codeMemOffset = 0;

    // Load our shaders (both vertex and fragment)
#ifdef NX_CHECKER
    loadShader(&g_vertexShader,pddi_vs,sizeof pddi_vs);
    loadShader(&g_fragmentShader,pddi_fs,sizeof pddi_fs);
    loadShader(&g_testShaders[0],pddi_flat_fs,sizeof pddi_flat_fs);
    loadShader(&g_testShaders[1],pddi_tex_fs,sizeof pddi_tex_fs);
    {
        static const struct { const unsigned char *data; size_t size; } programs[]=NX_TEV_PROGRAMS;
        _Static_assert(sizeof programs/sizeof programs[0]<=16,"too many TEV variants");
        for(unsigned i=0;i<sizeof programs/sizeof programs[0];i++){
            loadShader(&g_tevShaders[i],programs[i].data,programs[i].size);
            g_tevShaderList[i]=&g_tevShaders[i];
        }
    }
#else
    loadShader(&g_vertexShader, vs,sizeof vs);
    loadShader(&g_fragmentShader, fs,sizeof fs);
#endif

    // Create a memory block which will be used for recording command lists using a command buffer
    dkMemBlockMakerDefaults(&memBlockMaker, g_device, CMDMEMSIZE);
    memBlockMaker.flags = DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached;
    g_cmdbufMemBlock = dkMemBlockCreate(&memBlockMaker);
    CHECK(g_cmdbufMemBlock);

    // Create a command buffer object
    DkCmdBufMaker cmdbufMaker;
    dkCmdBufMakerDefaults(&cmdbufMaker, g_device);
    g_cmdbuf = dkCmdBufCreate(&cmdbufMaker);
    CHECK(g_cmdbuf);

    // Feed our memory to the command buffer so that we can start recording commands
    dkCmdBufAddMemory(g_cmdbuf, g_cmdbufMemBlock, 0, CMDMEMSIZE);

    // Generate a command list for each framebuffer, which will bind each of them as a render target
    for (unsigned i = 0; i < FB_NUM; i ++)
    {
        DkImageView imageView;
        dkImageViewDefaults(&imageView, &g_framebuffers[i]);
#ifdef NX_CHECKER
        DkImageView depthView;
        dkImageViewDefaults(&depthView,&depthImages[i]);
        dkCmdBufBindRenderTarget(g_cmdbuf,&imageView,&depthView);
#else
        dkCmdBufBindRenderTarget(g_cmdbuf, &imageView, NULL);
#endif
        g_cmdsBindFramebuffer[i] = dkCmdBufFinishList(g_cmdbuf);
    }

#ifndef NX_CHECKER
    // Declare structs that will be used for binding state
    DkViewport viewport = { 0.0f, 0.0f, (float)FB_WIDTH, (float)FB_HEIGHT, 0.0f, 1.0f };
    DkScissor scissor = { 0, 0, FB_WIDTH, FB_HEIGHT };
    DkShader const* shaders[] = { &g_vertexShader, &g_fragmentShader };
    DkRasterizerState rasterizerState;
    DkColorState colorState;
    DkColorWriteState colorWriteState;

    // Initialize state structs with the deko3d defaults
    dkRasterizerStateDefaults(&rasterizerState);
    dkColorStateDefaults(&colorState);
    dkColorWriteStateDefaults(&colorWriteState);

    // Generate the main rendering command list
    dkCmdBufSetViewports(g_cmdbuf, 0, &viewport, 1);
    dkCmdBufSetScissors(g_cmdbuf, 0, &scissor, 1);
    dkCmdBufClearColorFloat(g_cmdbuf, 0, DkColorMask_RGBA, 0.125f, 0.294f, 0.478f, 1.0f);
    dkCmdBufBindShaders(g_cmdbuf, DkStageFlag_GraphicsMask, shaders, sizeof(shaders)/sizeof(shaders[0]));
    dkCmdBufBindRasterizerState(g_cmdbuf, &rasterizerState);
    dkCmdBufBindColorState(g_cmdbuf, &colorState);
    dkCmdBufBindColorWriteState(g_cmdbuf, &colorWriteState);
    dkCmdBufDraw(g_cmdbuf, DkPrimitive_Triangles, 3, 1, 0, 0);
    g_cmdsRender = dkCmdBufFinishList(g_cmdbuf);
#endif

    // Create a queue, to which we will submit our command lists
    DkQueueMaker queueMaker;
    dkQueueMakerDefaults(&queueMaker, g_device);
    queueMaker.flags = DkQueueFlags_Graphics;
    g_renderQueue = dkQueueCreate(&queueMaker);
    CHECK(g_renderQueue);
}

#ifdef NX_CHECKER
#include "present.inc"
#else
// This function is to be called at each frame, and it is in charge of rendering.
static void graphicsUpdate(void)
{
    // Acquire a framebuffer from the swapchain (and wait for it to be available)
    int slot = dkQueueAcquireImage(g_renderQueue, g_swapchain);
    CHECK(slot >= 0 && slot < FB_NUM);

    // Run the command list that binds said framebuffer as a render target
    dkQueueSubmitCommands(g_renderQueue, g_cmdsBindFramebuffer[slot]);

    // Run the main rendering command list
    dkQueueSubmitCommands(g_renderQueue, g_cmdsRender);

    // Now that we are done rendering, present it to the screen
    dkQueuePresentImage(g_renderQueue, g_swapchain, slot);
}

#endif
// This function destroys the graphical resources created by graphicsInitialize.
void nx_graphics_exit(void)
{
    // Make sure the rendering queue is idle before destroying anything
    dkQueueWaitIdle(g_renderQueue);
#ifdef NX_CHECKER
#ifndef NX_BACKEND
    gfx_mesh_destroy(checkMesh);
    gfx_texture_destroy(checker);
#endif
    for(int i=0;i<FB_NUM;i++){
        dkCmdBufDestroy(dynamicCmd[i]);
        dkMemBlockDestroy(dynamicMem[i]);
    }
    // Before the banks go: the ring's textures are still bound there. Weak, because the
    // triangle and checker tests link this file without movie.c.
    {extern void nx_movie_release(void) __attribute__((weak)); if(nx_movie_release)nx_movie_release();}
    nx_record_release();
    dkMemBlockDestroy(depthMemory);
#endif

    // Destroy all the resources we've created
    dkQueueDestroy(g_renderQueue);
    dkCmdBufDestroy(g_cmdbuf);
    dkMemBlockDestroy(g_cmdbufMemBlock);
    dkMemBlockDestroy(g_codeMemBlock);
    dkSwapchainDestroy(g_swapchain);
    dkMemBlockDestroy(g_framebufferMemBlock);
    dkDeviceDestroy(g_device);
}

#ifndef NX_BACKEND
// Main entrypoint
int main(int argc, char* argv[])
{
#ifdef NX_CHECKER
    CHECK(gfx_init());
    init_checker();
#else
    bool dock = appletGetOperationMode() == AppletOperationMode_Console;
    FB_WIDTH = dock ? 1920 : 1280;
    FB_HEIGHT = dock ? 1080 : 720;
    graphicsInitialize();
#endif

    // Configure our supported input layout: a single player with standard controller styles
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);

    // Initialize the default gamepad (which reads handheld mode inputs as well as the first connected controller)
    PadState pad;
    padInitializeDefault(&pad);

    while (appletMainLoop())
    {
        padUpdate(&pad);

        u64 kDown = padGetButtonsDown(&pad);
        if (kDown & HidNpadButton_Plus)
            break; // break in order to return to hbmenu

#ifdef NX_CHECKER
        static unsigned frame;
        record_checker(frame++);
        gfx_present();
#else
        graphicsUpdate();
#endif
    }

    nx_graphics_exit();

    return 0;
}

#endif
