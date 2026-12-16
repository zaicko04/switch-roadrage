// The disc installer's screens on the Vita (port/disc_install.h): text drawn by the CPU into a
// framebuffer of its own, before the renderer starts. The framebuffer is freed afterwards (the
// renderer takes all the free video memory).
#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <stdint.h>
#include <string.h>

#include "install_font.h"
#include "port/disc_install.h"
#include "vita.h"

#define W 960
#define H 544
#define SCALE 2
#define CELL (8 * SCALE)
#define MARGIN 48
#define COLS ((W - 2 * MARGIN) / CELL)

#define COL_BG 0xFF201810u     // ABGR
#define COL_TEXT 0xFFE8E8E8u
#define COL_TITLE 0xFF40D8FFu
#define COL_BAR 0xFF40C060u
#define COL_BAR_BG 0xFF404040u

static SceUID s_block = -1;
static uint32_t* s_fb;

static int FbOpen(void) {
    if (s_fb) {
        return 1;
    }
    s_block = sceKernelAllocMemBlock("install_fb", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, 256 * 1024 * 8, NULL);
    if (s_block < 0 || sceKernelGetMemBlockBase(s_block, (void**)&s_fb) < 0) {
        s_block = -1;
        s_fb = NULL;
        return 0;
    }
    SceDisplayFrameBuf fb;
    memset(&fb, 0, sizeof(fb));
    fb.size = sizeof(fb);
    fb.base = s_fb;
    fb.pitch = W;
    fb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    fb.width = W;
    fb.height = H;
    sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    return 1;
}

static void Fill(int x, int y, int w, int h, uint32_t c) {
    for (int j = y; j < y + h && j < H; j++) {
        for (int i = x; i < x + w && i < W; i++) {
            s_fb[j * W + i] = c;
        }
    }
}

static void Glyph(int x, int y, unsigned char ch, uint32_t c) {
    const unsigned char* g = s_font8x8 + ch * 8;
    for (int r = 0; r < 8; r++) {
        for (int b = 0; b < 8; b++) {
            if (g[r] & (0x80 >> b)) {
                Fill(x + b * SCALE, y + r * SCALE, SCALE, SCALE, c);
            }
        }
    }
}

// Draws text from (MARGIN, y), wrapping at spaces (or anywhere for long words); returns the next y.
static int Text(int y, const char* s, uint32_t c) {
    while (*s) {
        int n = 0, cut = -1;
        while (s[n] && s[n] != '\n' && n < COLS) {
            if (s[n] == ' ' || s[n] == '/') {
                cut = n + 1;
            }
            n++;
        }
        if (s[n] && s[n] != '\n' && cut > 0) {
            n = cut;
        }
        for (int i = 0; i < n; i++) {
            Glyph(MARGIN + i * CELL, y, (unsigned char)s[i], c);
        }
        y += CELL + 6;
        s += n;
        if (*s == '\n') {
            s++;
        }
    }
    return y;
}

static void Show(void* ctx, const char* title, const char* text, float progress) {
    (void)ctx;
    sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
    if (!FbOpen()) {
        return;
    }
    Fill(0, 0, W, H, COL_BG);
    Text(MARGIN, "Simpsons Road Rage", COL_TEXT);
    int y = Text(MARGIN + 2 * (CELL + 6), title, COL_TITLE);
    y = Text(y + CELL, text, COL_TEXT);
    if (progress >= 0.0f) {
        int bw = W - 2 * MARGIN, by = H - MARGIN - 24;
        float p = progress > 1.0f ? 1.0f : progress;
        Fill(MARGIN, by, bw, 24, COL_BAR_BG);
        Fill(MARGIN, by, (int)(bw * p), 24, COL_BAR);
    }
}

static unsigned WaitButtons(unsigned mask) {
    SceCtrlData pad;
    unsigned held = 0xFFFFFFFFu; // ignore buttons already down
    for (;;) {
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
        memset(&pad, 0, sizeof(pad));
        sceCtrlPeekBufferPositive(0, &pad, 1);
        unsigned down = pad.buttons & ~held & mask;
        held &= pad.buttons;
        if (down) {
            return down;
        }
        sceKernelDelayThread(16000);
    }
}

static int Ask(void* ctx) {
    (void)ctx;
    Text(H - MARGIN - 24 - 2 * (CELL + 6), "Cross: delete it      Circle: keep it", COL_TITLE);
    return (WaitButtons(SCE_CTRL_CROSS | SCE_CTRL_CIRCLE) & SCE_CTRL_CROSS) != 0;
}

static void Wait(void* ctx) {
    (void)ctx;
    Text(H - MARGIN - CELL, "Press Cross to quit.", COL_TITLE);
    WaitButtons(SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START);
}

// A one-off notice drawn into the renderer's display buffer fb (960x544, stride 960, ABGR) and
// shown; for the first start's long shader compile, before the renderer presents anything.
void vita_notice(void* fb, const char* title, const char* text) {
    if (s_fb || !fb) {
        return;
    }
    s_fb = (uint32_t*)fb;
    Show(NULL, title, text, -1.0f);
    SceDisplayFrameBuf d;
    memset(&d, 0, sizeof(d));
    d.size = sizeof(d);
    d.base = fb;
    d.pitch = W;
    d.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    d.width = W;
    d.height = H;
    sceDisplaySetFrameBuf(&d, SCE_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart();
    s_fb = NULL;
}

int vita_disc_install(void) {
    DiscInstallUi ui = {Show, Ask, Wait, NULL};
    int ok = disc_install(VITA_DIR, VITA_DIR "/data", &ui);
    if (s_fb) {
        Fill(0, 0, W, H, 0xFF000000u);
        sceDisplayWaitVblankStart();
        sceDisplayWaitVblankStart();
        sceKernelFreeMemBlock(s_block);
        s_block = -1;
        s_fb = NULL;
    }
    return ok;
}
