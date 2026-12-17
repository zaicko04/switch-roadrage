#include <switch.h>
#include <string.h>
#include <stdlib.h>
#include "../port/src/host/host.h"
#include "media.h"

static PadState pads[4];
static bool configured;
// R20: a single Joy-Con held sideways (rail up) has its face buttons where a full controller's
// A / B / X / Y are: right, bottom, top, left. Left Joy-Con: Down, Left, Right, Up; Minus is START.
// Right Joy-Con: X, A, Y, B; Plus is START. SL / SR are the L / R triggers (ZL / ZR on a full controller).
static u64 single_joycon(PadState *pad,u64 b,int chan){
    u32 style=padGetStyleSet(pad);
    static u32 seen[4];
    if(style!=seen[chan]){ seen[chan]=style; port_log("[R20] pad %d style 0x%x",chan+1,style); }
    if(style&(HidNpadStyleTag_NpadFullKey|HidNpadStyleTag_NpadHandheld|HidNpadStyleTag_NpadJoyDual)) return b;
    u64 o=0;
    if(style&HidNpadStyleTag_NpadJoyLeft){
        if(b&HidNpadButton_Down)o|=HidNpadButton_A;
        if(b&HidNpadButton_Left)o|=HidNpadButton_B;
        if(b&HidNpadButton_Right)o|=HidNpadButton_X;
        if(b&HidNpadButton_Up)o|=HidNpadButton_Y;
        if(b&HidNpadButton_Minus)o|=HidNpadButton_Plus;
        if(b&HidNpadButton_LeftSL)o|=HidNpadButton_ZL;
        if(b&HidNpadButton_LeftSR)o|=HidNpadButton_ZR;
    }else if(style&HidNpadStyleTag_NpadJoyRight){
        if(b&HidNpadButton_X)o|=HidNpadButton_A;
        if(b&HidNpadButton_A)o|=HidNpadButton_B;
        if(b&HidNpadButton_Y)o|=HidNpadButton_X;
        if(b&HidNpadButton_B)o|=HidNpadButton_Y;
        if(b&HidNpadButton_Plus)o|=HidNpadButton_Plus;
        if(b&HidNpadButton_RightSL)o|=HidNpadButton_ZL;
        if(b&HidNpadButton_RightSR)o|=HidNpadButton_ZR;
    }else return b;
    return o;
}
// R22: the controller set-up runs first thing in main (entry.c). An application starts with the
// Joy-Con hold type vertical: a Joy-Con registered alone and sideways (HOME > Controllers) was cut
// off and re-paired when R20 switched to horizontal at the game's first pad read, the game found
// no controller at boot and its "connect a controller" message crashed (R20 crash.log).
void nx_pad_init(void){
    if(!configured){
        // R20: a Joy-Con alone is held sideways (HOME > Controllers > Change Grip/Order, SL+SR):
        // the system turns its stick; its buttons are turned here (single_joycon below).
        // R24: the hold type after padConfigureInput (which activates the Npad, the step that resets
        // it): set before (R20-R23), the activation put it back to vertical and the system cut off
        // the sideways Joy-Cons right after the game started.
        // R25: NpadStandard (FullKey, Handheld, JoyDual, JoyLeft, JoyRight). R20-R24 declared
        // NpadFullCtrl, which has no single Joy-Con: the system joined the sideways Joy-Cons back
        // into one controller (the user's report) when the game started.
        padConfigureInput(4,HidNpadStyleSet_NpadStandard);
        hidSetNpadJoyHoldType(HidNpadJoyHoldType_Horizontal);
        port_log("[R25] controllers: standard styles (single Joy-Cons allowed), hold horizontal");
        padInitializeDefault(&pads[0]);
        for(int i=1;i<4;i++)padInitializeWithMask(&pads[i],1ULL<<i);
        configured=true;
    }
}
int port_pad_read(int chan,PortPad *p){
    if(!p || (unsigned)chan>=4) return 0;
    nx_pad_init();
    PadState *pad=&pads[chan];
    padUpdate(pad);
    memset(p,0,sizeof *p);
    if(!padIsConnected(pad))return 0;
    u64 b=single_joycon(pad,padGetButtons(pad),chan);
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
    u32 set=padGetStyleSet(pad);
    if(!(set&(HidNpadStyleTag_NpadFullKey|HidNpadStyleTag_NpadHandheld|HidNpadStyleTag_NpadJoyDual))&&
       (set&(HidNpadStyleTag_NpadJoyLeft|HidNpadStyleTag_NpadJoyRight))){
        // R26: a single Joy-Con held sideways. Its stick comes as if held upright (the user: left drove
        // backwards, right forwards), so it is turned a quarter: the left Joy-Con turned anticlockwise,
        // the right one clockwise (PORT_JOYCON_STICK=flip: the other way, =0: not turned). Its stick may
        // come in either slot. Menus move with the + pad, which a sideways Joy-Con uses as A/B/X/Y: outside
        // races the stick also presses the + pad.
        static int turn=-1;
        if(turn<0){ const char *e=getenv("PORT_JOYCON_STICK"); turn=e&&!strcmp(e,"0")?0:e&&!strcmp(e,"flip")?2:1;
            port_log("[R26] single Joy-Con stick: %s",turn==0?"not turned":turn==2?"turned (flipped)":"turned"); }
        HidAnalogStickState st=(long)r.x*r.x+(long)r.y*r.y>(long)l.x*l.x+(long)l.y*l.y?r:l;
        int x=st.x,y=st.y,left=(set&HidNpadStyleTag_NpadJoyLeft)!=0;
        if(turn==2)left=!left;
        if(turn){ if(left){ x=-st.y; y=st.x; } else { x=st.y; y=-st.x; } }
        l.x=x;l.y=y;r.x=r.y=0;
        extern int port_ws_in_race(void);
        const int k=JOYSTICK_MAX/2;
        if(!port_ws_in_race()){
            // R28: the stick as a + pad gives one press per push, then after 0.45 s one press every
            // 0.18 s while held (R26 held the button down every frame: the menus ran past the choice,
            // the user's report). Hysteresis: pushed past half, released below a quarter.
            static unsigned dirOf[4]; static u64 since[4], last[4];
            unsigned d=0;
            int lim=dirOf[chan]?JOYSTICK_MAX/4:k;
            if(x<-lim&&x<-abs(y))d=PAD_BUTTON_LEFT;
            else if(x>lim&&x>abs(y))d=PAD_BUTTON_RIGHT;
            else if(y>lim&&y>abs(x))d=PAD_BUTTON_UP;
            else if(y<-lim&&y<-abs(x))d=PAD_BUTTON_DOWN;
            u64 now=armTicksToNs(armGetSystemTick())/1000000ULL;
            if(d!=dirOf[chan]){ dirOf[chan]=d; since[chan]=last[chan]=now; if(d)p->buttons|=d; }
            else if(d&&now-since[chan]>=450&&now-last[chan]>=180){ last[chan]=now; p->buttons|=d; }
        }
    }
    p->stick_x=nx_axis(l.x);p->stick_y=nx_axis(l.y);
    p->substick_x=nx_axis(r.x);p->substick_y=nx_axis(r.y);
    return 1;
}
void port_pad_rumble(int chan,int on){
    if(!configured || (unsigned)chan>=4 || !padIsConnected(&pads[chan]))return;
    PadState *p=&pads[chan];
    u32 set=padGetStyleSet(p);
    // R25: a single Joy-Con has one vibration device, of its own style
    int single=!padIsHandheld(p)&&!(set&(HidNpadStyleTag_NpadFullKey|HidNpadStyleTag_NpadJoyDual))&&
        (set&(HidNpadStyleTag_NpadJoyLeft|HidNpadStyleTag_NpadJoyRight));
    HidNpadStyleTag style=padIsHandheld(p)?HidNpadStyleTag_NpadHandheld:
        (set&HidNpadStyleTag_NpadFullKey)?HidNpadStyleTag_NpadFullKey:
        single?((set&HidNpadStyleTag_NpadJoyLeft)?HidNpadStyleTag_NpadJoyLeft:HidNpadStyleTag_NpadJoyRight):
        HidNpadStyleTag_NpadJoyDual;
    int n=single?1:2;
    HidVibrationDeviceHandle h[2];
    Result rc=hidInitializeVibrationDevices(h,n,padIsHandheld(p)?HidNpadIdType_Handheld:chan,style);
    float a=on?.25f:0.f;
    HidVibrationValue v[2]={{a,160,a,320},{a,160,a,320}};
    if(R_SUCCEEDED(rc))rc=hidSendVibrationValues(h,v,n);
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
// R20: audio latency. Blocks of PORT_AUDIO_MS (5 or 10, default 5: the GameCube's AX frame) at
// 32 kHz, PORT_AUDIO_BLOCKS of them queued (2-8, default 4): 20 ms queued by default (R7-R19:
// 4 x 10 ms = 40 ms, a slight lag the user noticed on console).
enum { AUDIO_MAX_BLOCKS=8, AUDIO_PRIO=0x2B, AUDIO_CORE=2 };
static unsigned audioBlocks=4,audioFrames=160; // frames per block at 32 kHz
static AudioOutBuffer buffers[AUDIO_MAX_BLOCKS];
static _Alignas(4096) int16_t pcm[AUDIO_MAX_BLOCKS][2048];
static Thread audioThread;
static void output(void *arg){
    (void)arg;
    int16_t src[640];
    unsigned batches=0,peak=0,heard=0;
    AudioOutBuffer *b;
    for(unsigned i=0;;){
        if(i<audioBlocks)b=&buffers[i++];
        else {
            u32 count=0;
            Result rc=audoutWaitPlayFinish(&b,&count,UINT64_MAX);
            if(R_FAILED(rc)||!count||!b)port_fatal("audio wait: %x",rc);
        }
        mixer(src,(int)audioFrames,userdata);
        for(unsigned j=0;j<2*audioFrames;j++){unsigned v=src[j]<0?-src[j]:src[j];if(v>peak)peak=v;}
        nx_resample_n(src,b->buffer,(int)audioFrames);
        Result rc=audoutAppendAudioOutBuffer(b);
        if(R_FAILED(rc))port_fatal("audio queue: %x",rc);
        batches++;
        if(batches==1 || batches==4 || (!heard && peak) || batches%(2000/(audioFrames/16))==0)
            port_log("[R7] AX queued=%u peak=%u",batches,peak);
        if(peak)heard=1;
        if(batches%(2000/(audioFrames/16))==0)peak=0;
    }
}
int port_audio_open(int rate,PortAudioFill fill,void *user){
    if(rate!=32000||!fill||mixer)port_fatal("unsupported AX stream: %d",rate);
    Result rc=audoutInitialize();
    if(R_FAILED(rc)){port_log("audout init: %x",rc);return 0;}
    if(audoutGetSampleRate()!=48000||audoutGetChannelCount()!=2||audoutGetPcmFormat()!=PcmFormat_Int16)
        port_fatal("unsupported output format");
    {
        const char *e=getenv("PORT_AUDIO_MS");
        audioFrames=(e&&atoi(e)==10)?320:160;
        e=getenv("PORT_AUDIO_BLOCKS");
        int n=e?atoi(e):4;
        audioBlocks=n<2?2:n>AUDIO_MAX_BLOCKS?AUDIO_MAX_BLOCKS:(unsigned)n;
    }
    for(unsigned i=0;i<audioBlocks;i++){
        buffers[i].buffer=pcm[i];buffers[i].buffer_size=sizeof pcm[i];buffers[i].data_size=audioFrames*3/2*4;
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
    port_log("[R20] audio thread core=%d prio=0x%x blocks=%u x %u ms (%u ms queued)",AUDIO_CORE,AUDIO_PRIO,
             audioBlocks,audioFrames/32,audioBlocks*audioFrames/32);
    return 1;
}
