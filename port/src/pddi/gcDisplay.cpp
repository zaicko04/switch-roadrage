// The port's gcDisplay (replaces src/game/gcDisplay.cpp, see port/excluded_units.txt): the window
// and swap chain of port/gfx.h instead of the GX FIFO, VI and the external frame buffer.
// The class keeps its name and layout because FMVPlayer dynamic_casts the display to it.
#include "pddi/gc/gcDisplay.h"
#include "pddi/gc/gcSurface.h"

#include "PortGX.h"
#include "port/platform.h"

#include <stdlib.h>
#include <string.h>

static long long s_lastSwap;
static long long s_bootUs; // the display opened (the [perf] lines' time stamps)
static int s_frames;
static long long s_statsStart;
static long long s_statsBusy; // time between swaps not spent waiting

gcDisplay::gcDisplay() {
    m_unk10 = 0;
    m_fifo = 0;
    m_fifoBuffer = 0;
    m_fifoSize = 0;
    m_frameBuffer = 0;
    m_frameBufferSize = 0;
    m_reconfigure = false;
}

gcDisplay::~gcDisplay() {
    delete[] (unsigned char*)m_frameBuffer;
    m_frameBuffer = 0;
}

int gcDisplay::InitDisplay(int xres, int yres, int bpp) {
    return InitDisplay(xres, yres, bpp, 0, 2, 1, 0);
}

int gcDisplay::InitDisplay(int xres, int yres, int bpp, int displayMode, int bufferMask, int unk6,
                           int unk7) {
    m_displayMode = displayMode;
    if (m_displayMode != 0) {
        return 0;
    }
    if (!gfx_init()) {
        port_fatal("[pddi] could not open the game window");
    }
    // FMVPlayer writes movie frames here (YUV2, 640x528), as into the GameCube's XFB.
    m_frameBufferSize = 640 * 528 * 2;
    m_frameBuffer = new unsigned char[m_frameBufferSize];
    s_lastSwap = port_time_us();
    s_statsStart = s_lastSwap;
    s_bootUs = s_lastSwap;
    PortGXBeginFrame();
    return 0;
}

int gcDisplay::GetWidth() { return 640; }
int gcDisplay::GetHeight() { return 528; }
int gcDisplay::GetDepth() { return 32; }
int gcDisplay::vf38() { return -1; }
int gcDisplay::vf34() { return -1; }
int gcDisplay::GetDisplayMode() { return 0; }
int gcDisplay::GetNumColourBuffer() { return 2; }

static long long s_frameStart;   // when the last SwapBuffers returned
static long long s_statsGame;    // game update + draw submission (frame start to swap)
static long long s_statsSleep;   // pacing sleep
static long long s_statsPresent; // gfx_present (end of scene, display queue, GPU waits)
static long long s_statsGameMax, s_statsGameLong; // the longest frame, frames over 16 ms
// Lazy resource builds on the main thread this frame (gcTexture::Select, gcPrimBuffer::Display),
// logged for frames over 25 ms.
long long g_portTexDecodeUs, g_portTexDecodes, g_portBuildMeshUs, g_portBuildMeshes;

// --- Prewarm (PortGX.h) ------------------------------------------------------------------------
// Two lists of objects: fresh (made or changed since the outermost load began) and ready
// (complete). Only the main thread draws and only one game thread runs at a time (sdk/os.c), so
// the lists need no lock. A removed entry is nulled; the lists are compacted as they are run.
struct PrewarmItem {
    void* obj;
    int kind;
};
struct PrewarmList {
    PrewarmItem* items;
    int n, cap;
};
static PrewarmList s_fresh, s_ready;
static int s_loadDepth;
static int s_prewarmOff = -1;
long long g_portPrewarmTextures, g_portPrewarmMeshes;
static long long s_prewarmUs, s_prewarmMaxUs, s_prewarmTex, s_prewarmMesh;

static void ListPush(PrewarmList* l, void* obj, int kind) {
    if (l->n == l->cap) {
        int cap = l->cap ? l->cap * 2 : 512;
        PrewarmItem* p = new PrewarmItem[cap];
        if (l->n) {
            memcpy(p, l->items, l->n * sizeof(PrewarmItem));
        }
        delete[] l->items;
        l->items = p;
        l->cap = cap;
    }
    l->items[l->n].obj = obj;
    l->items[l->n].kind = kind;
    l->n++;
}

static int PrewarmOff() {
    if (s_prewarmOff < 0) {
        const char* e = getenv("PORT_PREWARM");
        s_prewarmOff = e && e[0] == '0';
        // The combined world holds more textures than fit on the GPU at once: build at first
        // draw only, so just what is in view gets a GPU copy (gcTexture.cpp evicts the rest).
        if (port_world() && !(e && e[0] == '1')) {
            s_prewarmOff = 1;
        }
    }
    return s_prewarmOff;
}

void PortPrewarmAdd(int kind, void* obj) {
    if (PrewarmOff()) {
        return; // PORT_PREWARM=0: built at the first draw only
    }
    ListPush(s_loadDepth > 0 ? &s_fresh : &s_ready, obj, kind);
}

void PortPrewarmRemove(int kind, void* obj) {
    PrewarmList* lists[2] = {&s_fresh, &s_ready};
    for (int k = 0; k < 2; k++) {
        PrewarmList* l = lists[k];
        for (int i = l->n - 1; i >= 0; i--) {
            if (l->items[i].obj == obj && l->items[i].kind == kind) {
                l->items[i].obj = 0;
                return;
            }
        }
    }
}

extern "C" void PortPrewarmLoadBegin(void) { s_loadDepth++; }

extern "C" void PortPrewarmLoadEnd(void) {
    if (s_loadDepth > 0 && --s_loadDepth == 0) {
        for (int i = 0; i < s_fresh.n; i++) {
            if (s_fresh.items[i].obj) {
                ListPush(&s_ready, s_fresh.items[i].obj, s_fresh.items[i].kind);
            }
        }
        s_fresh.n = 0;
    }
}

// Works through the ready list until `deadline` (port_time_us). Objects still on the list when time
// runs out wait for the next frame (or are built at their first draw, as before).
static int s_prewarmRunning; // PrewarmRun is not re-entered (a prewarm build's first-draw hooks)
static void PrewarmRun(long long deadline) {
    if (s_ready.n == 0 || s_prewarmRunning) {
        return;
    }
    s_prewarmRunning = 1;
    long long t0 = port_time_us();
    long long decUs = g_portTexDecodeUs, decN = g_portTexDecodes; // the hitch log counts first draws only
    int i = 0;
    for (; i < s_ready.n; i++) {
        if (port_time_us() >= deadline) {
            break;
        }
        PrewarmItem it = s_ready.items[i];
        if (!it.obj) {
            continue;
        }
        if (it.kind == 0) {
            s_prewarmTex += PortTexturePrewarm(it.obj);
        } else {
            s_prewarmMesh += PortPrimBufferPrewarm(it.obj);
        }
    }
    memmove(s_ready.items, s_ready.items + i, (s_ready.n - i) * sizeof(PrewarmItem));
    s_ready.n -= i;
    s_prewarmRunning = 0;
    g_portTexDecodeUs = decUs;
    g_portTexDecodes = decN;
    long long us = port_time_us() - t0;
    s_prewarmUs += us;
    if (us > s_prewarmMaxUs) {
        s_prewarmMaxUs = us;
    }
}

// A first draw found its object unbuilt while a level's worth of objects is still queued (the first
// frame of a race after its loading screen): build the whole queue now, inside that frame, which is
// not yet shown, so the loading screen is held instead of the race's first seconds being split
// between prewarm and lazy builds. Small queues (streaming mid-race) are left to the frame budget.
extern "C" void port_hide_time_us(long long us); // sdk/os.c
static int s_draining;
void PortPrewarmDrainBig() {
    if (s_ready.n < 128 || s_draining || s_prewarmRunning) {
        return;
    }
    s_draining = 1;
    long long t0 = port_time_us();
    long long tex = s_prewarmTex, mesh = s_prewarmMesh;
    int n = s_ready.n;
    PrewarmRun(0x7fffffffffffffffLL);
    long long us = port_time_us() - t0;
    // The game must not see this as a long frame: its physics would take one huge step.
    port_hide_time_us(us);
    port_log("[prewarm] drained %d queued (%lld textures, %lld meshes) at a first draw in %.1f ms", n, s_prewarmTex - tex,
             s_prewarmMesh - mesh, us / 1000.0);
    s_draining = 0;
}

extern "C" void port_dd_governor(float gameMs); // gx_state.cpp
static long long s_swapMinUs = -1; // the shortest time between swaps (PORT_SWAPMIN)

extern "C" {
int g_portSectOn = -1;
long long g_portSect[8];
long long g_portSectMark;
}

// TEMP perf probe (PORT_MARKS=1, port/mark.h): samples of the game thread's section id.
#include "port/mark.h"
extern "C" int snprintf(char*, size_t, const char*, ...);
static volatile unsigned s_markHits[64];
static int s_marksOn = -1;
static void* MarksThread(void*) {
    for (;;) {
        s_markHits[g_portMark & 63]++;
        port_sleep_us(400);
    }
    return 0;
}
static void MarksLog() {
    if (s_marksOn < 0) {
        const char* e = getenv("PORT_MARKS");
        s_marksOn = e && *e == '1';
        if (s_marksOn) {
            port_thread_create(MarksThread, 0, 0x4000, "marks");
        }
    }
    if (s_marksOn) {
        char line[768];
        int n = 0;
        unsigned total = 0;
        line[0] = 0;
        for (int i = 0; i < 64; i++) {
            unsigned h = s_markHits[i];
            s_markHits[i] = 0;
            total += h;
            if (h) {
                n += snprintf(line + n, sizeof(line) - n, " %d:%u", i, h);
            }
        }
        port_log("[marks] %u samples:%s", total, line);
    }
}

void gcDisplay::SwapBuffers(bool wait) {
    PortTextureEvict();
    long long now = port_time_us();
    long long entered = now;
    if (g_portSectOn > 0) {
        g_portSect[2] += now - g_portSectMark;
    }
    if (s_frameStart) {
        s_statsGame += now - s_frameStart;
        if (now - s_frameStart > s_statsGameMax) {
            s_statsGameMax = now - s_frameStart;
        }
        if (now - s_frameStart > 16000) {
            s_statsGameLong++;
        }
        port_dd_governor((now - s_frameStart) / 1000.0f); // draw distance (gx_state.cpp)
        if (now - s_frameStart > 25000) {
            port_log("[hitch] at %.1f s, %.1f ms frame: %lld textures decoded in %.1f ms, %lld meshes built in %.1f ms",
                     (now - s_bootUs) / 1e6, (now - s_frameStart) / 1000.0, g_portTexDecodes, g_portTexDecodeUs / 1000.0, g_portBuildMeshes,
                     g_portBuildMeshUs / 1000.0);
        }
    }
    // Prewarm in the time the frame would sleep (2 ms kept back); a frame already long (a loading
    // screen) gets 12 ms more.
    if (s_ready.n) {
        long long deadline = s_lastSwap + 16500 - 2000;
        if (now - s_lastSwap > 33000) {
            deadline = now + 12000;
        }
        if (deadline > now) {
            PrewarmRun(deadline);
            now = port_time_us();
        }
    }
    s_statsBusy += now - s_lastSwap;
    // As on the GameCube: at least 16.5 ms between swaps (60 fps at most). PORT_SWAPMIN=<us> sets the
    // floor. On the Vita it is 14.5 ms: the display queue (gfx_gxm.c: two frames pending) paces the
    // frames, and the main thread runs ahead by its depth, so a frame over 16.7 ms now and then is
    // absorbed instead of costing a vblank (Entertainment District's race start: frames of 15-17 ms;
    // 2026-12-04 on device the 1-2 missed frames a second went to 0 outside the GO moment). Costs up
    // to two frames more latency; PORT_SWAPMIN=16500 is the old pacing. (At x1.6 / x1.5 draw
    // distance it did not help: those long frames are sustained, not single.)
    if (s_swapMinUs < 0) {
        const char* e = getenv("PORT_SWAPMIN");
#ifdef __vita__
        s_swapMinUs = e && *e ? atoi(e) : 14500;
#else
        s_swapMinUs = e && *e ? atoi(e) : 16500;
#endif
    }
    while (now - s_lastSwap < s_swapMinUs) {
        long long left = s_swapMinUs - (now - s_lastSwap);
        if (left > 2000) {
            port_sleep_us((unsigned int)(left - 1000));
        } else {
            port_yield();
        }
        now = port_time_us();
    }
    s_lastSwap = now;
    s_statsSleep += now - entered;
    m_reconfigure = false;

    gfx_present();
    long long presented = port_time_us();
    s_statsPresent += presented - now;

    // Frame-time counter (the 60 fps target): average over each second, to the log.
    s_frames++;
    if (now - s_statsStart >= 1000000) {
        int draws, verts;
        gfx_take_stats(&draws, &verts);
        port_log("[perf] %.1f fps, %.2f ms busy per frame, %d draws / %d verts per frame (at %.1f s)",
                 s_frames * 1000000.0 / (now - s_statsStart), s_statsBusy / 1000.0 / s_frames,
                 draws / s_frames, verts / s_frames, (now - s_bootUs) / 1e6);
        extern long long g_portSkinUs, g_portSkinVerts, g_portSkinCalls; // gcContext.cpp
        extern long long g_portImmUs, g_portImmVerts, g_portImmDraws, g_portImmDrawUs;                   // gx_state.cpp
        port_log("[time] per frame (ms): game %.2f (max %.2f, %lld over 16) (CPU skinning %.2f, %lld vertices in %lld models; immediate %.2f, %lld vertices, %lld draws taking %.2f), sleep %.2f, present %.2f%s",
                 s_statsGame / 1000.0 / s_frames, s_statsGameMax / 1000.0, s_statsGameLong, g_portSkinUs / 1000.0 / s_frames, g_portSkinVerts / s_frames, g_portSkinCalls / s_frames, g_portImmUs / 1000.0 / s_frames, g_portImmVerts / s_frames, g_portImmDraws / s_frames, g_portImmDrawUs / 1000.0 / s_frames,
                 s_statsSleep / 1000.0 / s_frames, s_statsPresent / 1000.0 / s_frames, gfx_take_timing(s_frames));
        if (s_prewarmTex || s_prewarmMesh) {
            port_log("[prewarm] %lld textures, %lld meshes in %.1f ms (max %.1f ms in a frame), %d waiting, %d loading",
                     s_prewarmTex, s_prewarmMesh, s_prewarmUs / 1000.0, s_prewarmMaxUs / 1000.0, s_ready.n, s_fresh.n);
        }
        MarksLog();
        if (g_portSectOn > 0) {
            extern long long g_portOSTimeCalls; // os.c
            port_log("[sect] %lld OSGetTime calls per frame", g_portOSTimeCalls / s_frames);
            g_portOSTimeCalls = 0;
            port_log("[sect] per frame (ms): before render %.2f, render %.2f, after %.2f | shader select %.2f, prim buffer display %.2f (state slot+resolve %.2f, record %.2f)",
                     g_portSect[0] / 1000.0 / s_frames, g_portSect[1] / 1000.0 / s_frames, g_portSect[2] / 1000.0 / s_frames,
                     g_portSect[3] / 1000.0 / s_frames, g_portSect[4] / 1000.0 / s_frames, g_portSect[5] / 1000.0 / s_frames,
                     g_portSect[6] / 1000.0 / s_frames);
            memset(g_portSect, 0, sizeof(g_portSect));
        }
        s_prewarmTex = s_prewarmMesh = s_prewarmUs = s_prewarmMaxUs = 0;
        g_portSkinUs = g_portSkinVerts = g_portSkinCalls = g_portImmUs = g_portImmVerts = g_portImmDraws = g_portImmDrawUs = 0;
        s_frames = 0;
        s_statsBusy = 0;
        s_statsGame = s_statsSleep = s_statsPresent = s_statsGameMax = s_statsGameLong = 0;
        s_statsStart = now;
    }
    PortGXBeginFrame();
    s_frameStart = port_time_us();
    if (g_portSectOn < 0 && s_frames > 0) {
        const char* e = getenv("PORT_SECT");
        g_portSectOn = e && *e == '1';
        if (g_portSectOn > 0) {
            long long a = port_time_us();
            for (int i = 0; i < 1000; i++) {
                port_time_us();
            }
            long long b = port_time_us();
            for (int i = 0; i < 1000; i++) {
                port_unix_time_us();
            }
            long long c = port_time_us();
            port_log("[sect] port_time_us %.3f us, port_unix_time_us %.3f us per call", (b - a) / 1000.0, (c - b) / 1000.0);
        }
    }
    g_portSectMark = s_frameStart;
    g_portTexDecodeUs = g_portTexDecodes = g_portBuildMeshUs = g_portBuildMeshes = 0;
}

int gcDisplay::Screenshot(pddiSurface* surface, pddiRect* rect) { return 0; }
int gcDisplay::vf44() { return 0; }

pddiSurface* gcDisplay::NewSurface(int width, int height) {
    return new gcSurface(width, height, this);
}

// 0x80196D68 (FMVPlayer): blank the output until the next swap.
void gcDisplay::fn_80196D68() {
    m_reconfigure = true;
}

// pddiDisplay's slots are pure on the GameCube (only gcDisplay's vtable is used), but the header
// declares them as ordinary virtuals; these bodies give GCC the base vtable.
int pddiDisplay::InitDisplay(int, int, int, int, int, int, int) { return 0; }
int pddiDisplay::InitDisplay(int, int, int) { return 0; }
int pddiDisplay::GetHeight() { return 0; }
int pddiDisplay::GetWidth() { return 0; }
int pddiDisplay::GetDepth() { return 0; }
int pddiDisplay::GetDisplayMode() { return 0; }
int pddiDisplay::GetNumColourBuffer() { return 0; }
int pddiDisplay::vf34() { return 0; }
int pddiDisplay::vf38() { return 0; }
void pddiDisplay::SwapBuffers(bool) {}
int pddiDisplay::Screenshot(pddiSurface*, pddiRect*) { return 0; }
int pddiDisplay::vf44() { return 0; }
pddiSurface* pddiDisplay::NewSurface(int, int) { return 0; }
