#include <switch.h>
#include <string.h>
#include <stdlib.h>
#include "../port/src/host/host.h"
#include "media.h"

static PadState pads[4];
static bool configured;
int port_pad_read(int chan,PortPad *p){
    if(!p || (unsigned)chan>=4) return 0;
    if(!configured){
        padConfigureInput(4,HidNpadStyleSet_NpadFullCtrl);
        padInitializeDefault(&pads[0]);
        for(int i=1;i<4;i++)padInitializeWithMask(&pads[i],1ULL<<i);
        configured=true;
    }
    PadState *pad=&pads[chan];
    padUpdate(pad);
    memset(p,0,sizeof *p);
    if(!padIsConnected(pad))return 0;
    u64 b=padGetButtons(pad);
    const struct {u64 src;unsigned dst;} map[]={
        {HidNpadButton_A,PAD_BUTTON_A},{HidNpadButton_B,PAD_BUTTON_B},
        {HidNpadButton_X,PAD_BUTTON_X},{HidNpadButton_Y,PAD_BUTTON_Y},
        {HidNpadButton_Left,PAD_BUTTON_LEFT},{HidNpadButton_Right,PAD_BUTTON_RIGHT},
        {HidNpadButton_Up,PAD_BUTTON_UP},{HidNpadButton_Down,PAD_BUTTON_DOWN},
        {HidNpadButton_Plus,PAD_BUTTON_START},{HidNpadButton_Minus|HidNpadButton_R,PAD_TRIGGER_Z},
        {HidNpadButton_L|HidNpadButton_ZL,PAD_TRIGGER_L},{HidNpadButton_ZR,PAD_TRIGGER_R}};
    for(unsigned i=0;i<sizeof map/sizeof map[0];i++)if(b&map[i].src)p->buttons|=map[i].dst;
    p->trigger_l=(p->buttons&PAD_TRIGGER_L)?255:0;
    p->trigger_r=(p->buttons&PAD_TRIGGER_R)?255:0;
    HidAnalogStickState l=padGetStickPos(pad,0),r=padGetStickPos(pad,1);
    p->stick_x=nx_axis(l.x);p->stick_y=nx_axis(l.y);
    p->substick_x=nx_axis(r.x);p->substick_y=nx_axis(r.y);
    return 1;
}
void port_pad_rumble(int chan,int on){
    if(!configured || (unsigned)chan>=4 || !padIsConnected(&pads[chan]))return;
    PadState *p=&pads[chan];
    HidNpadStyleTag style=padIsHandheld(p)?HidNpadStyleTag_NpadHandheld:
        (padGetStyleSet(p)&HidNpadStyleTag_NpadFullKey)?HidNpadStyleTag_NpadFullKey:HidNpadStyleTag_NpadJoyDual;
    HidVibrationDeviceHandle h[2];
    Result rc=hidInitializeVibrationDevices(h,2,padIsHandheld(p)?HidNpadIdType_Handheld:chan,style);
    float a=on?.25f:0.f;
    HidVibrationValue v[2]={{a,160,a,320},{a,160,a,320}};
    if(R_SUCCEEDED(rc))rc=hidSendVibrationValues(h,v,2);
    if(R_FAILED(rc))port_log("vibration %d: %x",chan,rc);
}
// R14: Switch wording for the game's GameCube controller text, every PAL language (the same
// strings port/src/sdk/prompts.c lists for the Vita; Italian uses the English ones).
// PORT_GC_PROMPTS=1 keeps the originals.
static const struct { const char *gc, *nx; } prompt_text[]={
    {"+Control Pad or Control Stick","+Control Pad or Left Stick"},
    {"or C Stick Up","or Right Stick Up"},
    {"or C Stick Down","or Right Stick Down"},
    {"START / PAUSE","+ / PAUSE"},
    {"Manette + ou stick directionnel","Croix directionnelle ou stick gauche"},
    {"ou Stick C vers le haut","ou stick droit vers le haut"},
    {"ou Stick C vers le bas","ou stick droit vers le bas"},
    {"Digitales Steuerkreuz oder Control Stick","Steuerkreuz oder linker Stick"},
    {"oder C-Stick oben","oder rechter Stick oben"},
    {"oder C-Stick unten","oder rechter Stick unten"},
    {"START/PAUSE","+/PAUSE"},
    {"+Panel de Control o Stick de Control","Botones de dirección o stick izquierdo"},
    {"o Stick de Control Arriba","o stick derecho arriba"},
    {"o Stick de Control Abajo","o stick derecho abajo"},
};
const char *port_prompt_text(const char *text){
    if(!text)return NULL;
    static int keep=-1;
    if(keep<0){ const char *e=getenv("PORT_GC_PROMPTS"); keep=e&&e[0]=='1'; }
    if(keep)return text;
    for(unsigned i=0;i<sizeof prompt_text/sizeof prompt_text[0];i++)
        if(!strcmp(text,prompt_text[i].gc))return prompt_text[i].nx;
    return text;
}

static PortAudioFill mixer;
static void *userdata;
// 4 blocks of 10 ms queued (was 3): 40 ms of margin before audout starves.
enum { AUDIO_BLOCKS=4, AUDIO_PRIO=0x2B, AUDIO_CORE=2 };
static AudioOutBuffer buffers[AUDIO_BLOCKS];
static _Alignas(4096) int16_t pcm[AUDIO_BLOCKS][2048];
static Thread audioThread;
static void output(void *arg){
    (void)arg;
    int16_t src[640];
    unsigned batches=0,peak=0,heard=0;
    AudioOutBuffer *b;
    for(unsigned i=0;;){
        if(i<AUDIO_BLOCKS)b=&buffers[i++];
        else {
            u32 count=0;
            Result rc=audoutWaitPlayFinish(&b,&count,UINT64_MAX);
            if(R_FAILED(rc)||!count||!b)port_fatal("audio wait: %x",rc);
        }
        mixer(src,320,userdata);
        for(int j=0;j<640;j++){unsigned v=src[j]<0?-src[j]:src[j];if(v>peak)peak=v;}
        nx_resample(src,b->buffer);
        Result rc=audoutAppendAudioOutBuffer(b);
        if(R_FAILED(rc))port_fatal("audio queue: %x",rc);
        batches++;
        if(batches==1 || batches==4 || (!heard && peak) || batches%200==0)
            port_log("[R7] AX queued=%u peak=%u",batches,peak);
        if(peak)heard=1;
        if(batches%200==0)peak=0;
    }
}
int port_audio_open(int rate,PortAudioFill fill,void *user){
    if(rate!=32000||!fill||mixer)port_fatal("unsupported AX stream: %d",rate);
    Result rc=audoutInitialize();
    if(R_FAILED(rc)){port_log("audout init: %x",rc);return 0;}
    if(audoutGetSampleRate()!=48000||audoutGetChannelCount()!=2||audoutGetPcmFormat()!=PcmFormat_Int16)
        port_fatal("unsupported output format");
    for(unsigned i=0;i<AUDIO_BLOCKS;i++){
        buffers[i].buffer=pcm[i];buffers[i].buffer_size=sizeof pcm[i];buffers[i].data_size=480*4;
    }
    rc=audoutStartAudioOut();
    if(R_FAILED(rc)){port_log("audio start: %x",rc);audoutExit();return 0;}
    port_log("[R7] audout started stereo 48000");
    mixer=fill;userdata=user;
    // Own thread on core 2, one step above the game (44): HVQM4 decoding keeps core 0 busy and the
    // split worker uses core 1, so the mixer must not share either of them.
    rc=threadCreate(&audioThread,output,NULL,NULL,65536,AUDIO_PRIO,AUDIO_CORE);
    if(R_SUCCEEDED(rc))rc=threadStart(&audioThread);
    if(R_FAILED(rc)){port_log("[R8] audio thread: %x",rc);mixer=NULL;audoutStopAudioOut();audoutExit();return 0;}
    port_log("[R8] audio thread core=%d prio=0x%x blocks=%d",AUDIO_CORE,AUDIO_PRIO,AUDIO_BLOCKS);
    return 1;
}
