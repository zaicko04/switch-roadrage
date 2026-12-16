#include <switch.h>
#include <string.h>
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
const char *port_prompt_text(const char *text){
    if(!text)return NULL;
    if(!strcmp(text,"START / PAUSE"))return "+";
    if(!strcmp(text,"+Control Pad or Control Stick"))return "D-pad or left stick";
    if(!strcmp(text,"or C Stick Up"))return "or right stick up";
    if(!strcmp(text,"or C Stick Down"))return "or right stick down";
    return text;
}

static PortAudioFill mixer;
static void *userdata;
static AudioOutBuffer buffers[3];
static _Alignas(4096) int16_t pcm[3][2048];
static void *output(void *arg){
    int16_t src[640];
    unsigned batches=0,peak=0,heard=0;
    AudioOutBuffer *b;
    for(unsigned i=0;;){
        if(i<3)b=&buffers[i++];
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
    return NULL;
}
int port_audio_open(int rate,PortAudioFill fill,void *user){
    if(rate!=32000||!fill||mixer)port_fatal("unsupported AX stream: %d",rate);
    Result rc=audoutInitialize();
    if(R_FAILED(rc)){port_log("audout init: %x",rc);return 0;}
    if(audoutGetSampleRate()!=48000||audoutGetChannelCount()!=2||audoutGetPcmFormat()!=PcmFormat_Int16)
        port_fatal("unsupported output format");
    for(unsigned i=0;i<3;i++){
        buffers[i].buffer=pcm[i];buffers[i].buffer_size=sizeof pcm[i];buffers[i].data_size=480*4;
    }
    rc=audoutStartAudioOut();
    if(R_FAILED(rc)){port_log("audio start: %x",rc);audoutExit();return 0;}
    port_log("[R7] audout started stereo 48000");
    mixer=fill;userdata=user;
    if(!port_thread_create(output,NULL,65536,"audio")){port_log("[R7] audio thread failed");return 0;}
    return 1;
}
