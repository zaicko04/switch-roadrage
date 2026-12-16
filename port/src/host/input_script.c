// PORT_INPUT button scripts (see host.h).
#include "host.h"

#include <stdlib.h>
#include <string.h>

void port_input_script(PortPad* pad) {
    port_world_autopilot(pad);
    static const char* script;
    static int checked;
    static uint64_t start;
    if (!checked) {
        checked = 1;
        script = getenv("PORT_INPUT");
        start = port_time_us();
    }
    if (!script) {
        return;
    }
    static const struct { const char* name; uint16_t gc; } names[] = {
        {"start", PAD_BUTTON_START}, {"a", PAD_BUTTON_A}, {"b", PAD_BUTTON_B},
        {"x", PAD_BUTTON_X}, {"y", PAD_BUTTON_Y}, {"z", PAD_TRIGGER_Z},
        {"up", PAD_BUTTON_UP}, {"down", PAD_BUTTON_DOWN}, {"left", PAD_BUTTON_LEFT},
        {"right", PAD_BUTTON_RIGHT}, {"l", PAD_TRIGGER_L}, {"r", PAD_TRIGGER_R},
    };
    double now = (double)(port_time_us() - start) / 1e6;
    // A press is held for 0.25 s from the first poll at or after its time, so presses due while
    // the game was blocked loading are delivered late instead of lost.
    enum { MAX_EVENTS = 256 };
    static double began[MAX_EVENTS];
    const char* p = script;
    int index = 0;
    double ready = 0.0; // a press may start once the one before it has been released
    while (*p) {
        char* end;
        double at = strtod(p, &end);
        if (end == p || *end != ':') {
            return;
        }
        p = end + 1;
        size_t field = strcspn(p, ",");
        // Optional forms: "<button>:<holdsecs>" and "sx=<v>:<holdsecs>" / "sy=<v>:<holdsecs>"
        // (stick axis -128..127). Holds overlap later events instead of delaying them.
        size_t len = strcspn(p, ",:");
        double hold = 0.25;
        int overlap = 0;
        if (len < field) {
            hold = strtod(p + len + 1, NULL);
            overlap = 1;
        }
        int slot = index < MAX_EVENTS ? index : MAX_EVENTS - 1;
        index++;
        if (now >= at && now >= ready && began[slot] == 0.0) {
            began[slot] = now;
            port_log("[input] script %.*s at %.1f s", (int)field, p, now);
        }
        if (began[slot] != 0.0 && now < began[slot] + hold) {
            if (len > 3 && (p[0] == 's') && (p[1] == 'x' || p[1] == 'y') && p[2] == '=') {
                long v = strtol(p + 3, NULL, 10);
                v = v < -128 ? -128 : v > 127 ? 127 : v;
                if (p[1] == 'x') {
                    pad->stick_x = (int8_t)v;
                } else {
                    pad->stick_y = (int8_t)v;
                }
            }
            for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
                if (strlen(names[i].name) == len && strncmp(p, names[i].name, len) == 0) {
                    pad->buttons |= names[i].gc;
                    if (names[i].gc == PAD_TRIGGER_L) {
                        pad->trigger_l = 255;
                    } else if (names[i].gc == PAD_TRIGGER_R) {
                        pad->trigger_r = 255;
                    }
                }
            }
        }
        ready = began[slot] != 0.0 ? began[slot] + (overlap ? 0.0 : 0.4) : 1e30;
        p += field;
        if (*p == ',') {
            p++;
        }
    }
}
