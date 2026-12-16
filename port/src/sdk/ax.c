// Dolphin AI / AX / MIX / AXFX for the port: a software AX that mixes the game's voices to the
// host's audio output.
//
// The GameCube's DSP ran one AX frame every 5 ms (160 samples at 32 kHz) and then raised an
// interrupt in which the AX user callback ran. Here the host audio thread runs the frames: each
// one takes the "interrupts disabled" lock (OSDisableInterrupts), runs the user callback, then
// mixes. The voice setters take the same lock, as the SDK's do.
//
// Covers what radsound uses: PCM8 / PCM16 sample data in ARAM (big-endian, as the DSP read it;
// radsound never plays ADPCM through AX here), linear sample-rate conversion, the voice's VE
// volume and its main L/R mix (surround folded into both), and the loop / stop at the end
// address. Aux sends (reverb) are not mixed yet, and MIX / AXFX are no-ops: the game never
// initialises a MIX channel, and its reverb only receives aux data.
#include "port/platform.h"
#include "sdk/ai.h"
#include "sdk/ax.h"
#include "sdk/os.h"

#include <string.h>

void* port_aram(u32 address);

#define AX_RATE 32000
#define AX_FRAME 160 // samples per 5 ms frame
#define AX_VOICES 64
#define ARAM_MASK ((16u << 20) - 1)

typedef struct PortVoice {
    AXVPB vpb;   // what the game sees
    int used;
    u32 frac;    // position between samples, 16.16
    u32 ratio;   // samples advanced per output sample, 16.16 (the PB's SRC block)
} PortVoice;

static PortVoice s_voices[AX_VOICES];
static AXUserCallback s_userCallback;
static int s_started;

static s16 s_frame[AX_FRAME * 2]; // the last mixed frame, interleaved
static int s_framePos = AX_FRAME;

// PORT_AXTRACE (R8): the first calls of each voice setter, to follow how radsound sets up a voice
// (movie audio included). Game-thread calls only; the mixer itself is never traced.
#define AX_TRACE(budget, ...) do { static int n_; if (n_ < (budget)) { n_++; port_log(__VA_ARGS__); } } while (0)

static u32 Addr(u16 hi, u16 lo) {
    return ((u32)hi << 16) | lo;
}

static int Sample(u16 format, u32 address) {
    const u8* p;
    if (format == AX_PB_FORMAT_PCM8) {
        return (s8)*(const u8*)port_aram(address & ARAM_MASK) << 8;
    }
    p = (const u8*)port_aram((address * 2) & ARAM_MASK);
    return (s16)((p[0] << 8) | p[1]);
}

// Mixes one voice's next frame into acc (interleaved L/R).
static void MixVoice(PortVoice* v, int* acc) {
    AXPB* pb = &v->vpb.pb;
    AXPBADDR* a = &pb->addr;
    u32 cur = Addr(a->currentAddressHi, a->currentAddressLo);
    u32 end = Addr(a->endAddressHi, a->endAddressLo);
    u32 loop = Addr(a->loopAddressHi, a->loopAddressLo);
    u32 ratio = v->ratio;
    int volume = pb->ve.currentVolume;
    int left = pb->mix.vL + (pb->mix.vS >> 1);
    int right = pb->mix.vR + (pb->mix.vS >> 1);
    int i;
    for (i = 0; i < AX_FRAME; i++) {
        int s0 = Sample(a->format, cur);
        int s1 = Sample(a->format, cur + 1 > end ? (a->loopFlag ? loop : cur) : cur + 1);
        int s = s0 + (((s1 - s0) * (int)(v->frac >> 1)) >> 15);
        s = (s * volume) >> 15;
        acc[i * 2] += (s * left) >> 15;
        acc[i * 2 + 1] += (s * right) >> 15;
        v->frac += ratio;
        cur += v->frac >> 16;
        v->frac &= 0xFFFF;
        if (cur > end) {
            if (a->loopFlag) {
                cur = loop + (cur - end - 1);
            } else {
                cur = end;
                pb->state = AX_PB_STATE_STOP;
                break;
            }
        }
    }
    a->currentAddressHi = (u16)(cur >> 16);
    a->currentAddressLo = (u16)cur;
}

static void RunFrame(void) {
    int acc[AX_FRAME * 2];
    int i, level;
    memset(acc, 0, sizeof(acc));
    level = OSDisableInterrupts();
    if (s_userCallback) {
        s_userCallback();
    }
    for (i = 0; i < AX_VOICES; i++) {
        if (s_voices[i].used && s_voices[i].vpb.pb.state == AX_PB_STATE_RUN) {
            MixVoice(&s_voices[i], acc);
        }
    }
    OSRestoreInterrupts(level);
    for (i = 0; i < AX_FRAME * 2; i++) {
        int s = acc[i];
        s_frame[i] = (s16)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
}

static void Fill(int16_t* out, int frames, void* user) {
    (void)user;
    while (frames > 0) {
        int n;
        if (s_framePos == AX_FRAME) {
            RunFrame();
            s_framePos = 0;
        }
        n = AX_FRAME - s_framePos;
        if (n > frames) {
            n = frames;
        }
        memcpy(out, s_frame + s_framePos * 2, n * 4);
        out += n * 2;
        s_framePos += n;
        frames -= n;
    }
}

// --- AI ----------------------------------------------------------------------------------------
void fn_800DCC9C(void* stack) { // AIInit (AXInit opens the output)
    (void)stack;
}

// --- AX ----------------------------------------------------------------------------------------
void fn_800D27B4(void) { // AXInit
    int i;
    if (s_started) {
        return;
    }
    s_started = 1;
    memset(s_voices, 0, sizeof(s_voices));
    for (i = 0; i < AX_VOICES; i++) {
        s_voices[i].vpb.index = i;
    }
    port_audio_open(AX_RATE, Fill, 0);
}

void fn_800D27E8(void) { // AXQuit
    int level = OSDisableInterrupts();
    s_userCallback = 0;
    memset(s_voices, 0, sizeof(s_voices));
    OSRestoreInterrupts(level);
}

AXVPB* fn_800D2B7C(u32 priority, AXVoiceCallback callback, u32 userContext) { // AXAcquireVoice
    int i, level = OSDisableInterrupts();
    AXVPB* vpb = 0;
    for (i = 0; i < AX_VOICES; i++) {
        PortVoice* v = &s_voices[i];
        if (!v->used) {
            memset(v, 0, sizeof(*v));
            v->used = 1;
            vpb = &v->vpb;
            vpb->index = i;
            vpb->priority = priority;
            vpb->callback = (void (*)(void*))callback;
            vpb->userContext = userContext;
            break;
        }
    }
    OSRestoreInterrupts(level);
    if (vpb) {
        AX_TRACE(24, "[R8 ax] acquire voice=%d prio=%u cb=%p", vpb->index, (unsigned)priority, (void*)callback);
    }
    if (!vpb) {
        port_log("[audio] AXAcquireVoice: all %d voices in use", AX_VOICES);
    }
    return vpb;
}

void fn_800D2AFC(AXVPB* voice) { // AXFreeVoice
    int level = OSDisableInterrupts();
    PortVoice* v = (PortVoice*)voice;
    AX_TRACE(24, "[R8 ax] free voice=%d", (int)voice->index);
    v->vpb.pb.state = AX_PB_STATE_STOP;
    v->used = 0;
    OSRestoreInterrupts(level);
}

AXUserCallback fn_800D3B50(AXUserCallback callback) { // AXRegisterCallback
    int level = OSDisableInterrupts();
    AXUserCallback old = s_userCallback;
    s_userCallback = callback;
    OSRestoreInterrupts(level);
    return old;
}

void fn_800D300C(AXAuxCallback callback, void* context) { // AXRegisterAuxACallback
    (void)callback;
    (void)context;
}

void fn_800D3018(AXAuxCallback callback, void* context) { // AXRegisterAuxBCallback
    (void)callback;
    (void)context;
}

void fn_800D4B98(AXVPB* voice, u32 type) { // AXSetVoiceSrcType (always linear here)
    (void)voice;
    (void)type;
}

void fn_800D4C5C(AXVPB* voice, u16 state) { // AXSetVoiceState
    AX_TRACE(32, "[R8 ax] state voice=%d %u", (int)voice->index, (unsigned)state);
    voice->pb.state = state;
}

void fn_800D4CB8(AXVPB* voice, AXPBMIX* mix) { // AXSetVoiceMix
    int level = OSDisableInterrupts();
    voice->pb.mix = *mix;
    OSRestoreInterrupts(level);
    AX_TRACE(16, "[R8 ax] mix voice=%d L=%u R=%u S=%u", (int)voice->index, (unsigned)mix->vL, (unsigned)mix->vR, (unsigned)mix->vS);
}

void fn_800D4F14(AXVPB* voice, AXPBVE* ve) { // AXSetVoiceVe
    voice->pb.ve = *ve;
    AX_TRACE(16, "[R8 ax] ve voice=%d volume=%u", (int)voice->index, (unsigned)ve->currentVolume);
}

void fn_800D4F6C(AXVPB* voice, AXPBADDR* addr) { // AXSetVoiceAddr
    static int warned;
    if (addr->format != AX_PB_FORMAT_PCM16 && addr->format != AX_PB_FORMAT_PCM8 && !warned) {
        warned = 1;
        port_log("[ax] voice format 0x%02X is not mixed (played as PCM16)", addr->format);
    }
    AX_TRACE(24, "[R8 ax] addr voice=%d fmt=%u loop=%u cur=%08x end=%08x loopAt=%08x", (int)voice->index,
             (unsigned)addr->format, (unsigned)addr->loopFlag, (unsigned)Addr(addr->currentAddressHi, addr->currentAddressLo),
             (unsigned)Addr(addr->endAddressHi, addr->endAddressLo), (unsigned)Addr(addr->loopAddressHi, addr->loopAddressLo));
    int level = OSDisableInterrupts();
    voice->pb.addr = *addr;
    ((PortVoice*)voice)->frac = 0;
    OSRestoreInterrupts(level);
}

void fn_800D507C(AXVPB* voice, AXPBSRC* src) { // AXSetVoiceSrc
    int level = OSDisableInterrupts();
    ((PortVoice*)voice)->ratio = Addr(src->ratioHi, src->ratioLo);
    ((PortVoice*)voice)->frac = src->currentAddressFrac;
    OSRestoreInterrupts(level);
    AX_TRACE(16, "[R8 ax] src voice=%d ratio=%u/65536", (int)voice->index, (unsigned)((PortVoice*)voice)->ratio);
}

void fn_800D5114(AXVPB* voice, f32 ratio) { // AXSetVoiceSrcRatio
    ((PortVoice*)voice)->ratio = (u32)(ratio * 65536.0f);
    AX_TRACE(16, "[R8 ax] ratio voice=%d %u/65536", (int)voice->index, (unsigned)((PortVoice*)voice)->ratio);
}

// --- MIX (never given a channel by the game) -----------------------------------------------------
void fn_800ED5CC(void) { // MIXInit
}

void fn_800ED6CC(void) { // MIXQuit
}

void fn_800ED6D0(void) { // MIXUpdateSettings
}

// --- AXFX reverb (aux sends are not mixed yet) -------------------------------------------------
int fn_800ED424(AXFX_REVERBSTD* reverb) { // AXFXReverbStdInit
    (void)reverb;
    return 1;
}

int fn_800ED490(AXFX_REVERBSTD* reverb) { // AXFXReverbStdShutdown
    (void)reverb;
    return 1;
}

int fn_800ED4DC(AXFX_REVERBSTD* reverb) { // AXFXReverbStdSettings
    (void)reverb;
    return 1;
}

void fn_800ED54C(void* data, void* context) { // AXFXReverbStdCallback
    (void)data;
    (void)context;
}
