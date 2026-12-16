// Vita controls as a GameCube pad on channel 0.
//
// Buttons by position, as on PC: Cross = A, Circle = B, Square = X, Triangle = Y; L / R = the
// analog L / R triggers (fully pressed); Select = Z; Start = START; the d-pad as is; the left
// stick is the control stick and the right stick the C-stick.
#include "port/platform.h"
#include "../host/host.h"
#include "vita.h"

#include <psp2/ctrl.h>

static int8_t Axis(unsigned char v, int invert) {
    int a = (int)v - 128; // 0..255, centre 128
    if (invert) {
        a = -a - 1;
    }
    if (a > 127) {
        a = 127;
    }
    // A small dead zone; the game's PADClamp applies the console one on top.
    if (a > -12 && a < 12) {
        a = 0;
    }
    return (int8_t)a;
}

int port_pad_read(int chan, PortPad* out) {
    static int init;
    if (!init) {
        init = 1;
        sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    }
    out->buttons = 0;
    out->stick_x = out->stick_y = out->substick_x = out->substick_y = 0;
    out->trigger_l = out->trigger_r = 0;
    if (chan != 0) {
        return 0;
    }
    vita_crash_frame++; // the game reads the pads once per frame
    SceCtrlData c;
    if (sceCtrlPeekBufferPositive(0, &c, 1) < 0) {
        c.buttons = 0;
        c.lx = c.ly = c.rx = c.ry = 128;
    }
    static const struct { unsigned vita; uint16_t gc; } map[] = {
        {SCE_CTRL_CROSS, PAD_BUTTON_A},     {SCE_CTRL_CIRCLE, PAD_BUTTON_B},
        {SCE_CTRL_SQUARE, PAD_BUTTON_X},    {SCE_CTRL_TRIANGLE, PAD_BUTTON_Y},
        {SCE_CTRL_SELECT, PAD_TRIGGER_Z},   {SCE_CTRL_START, PAD_BUTTON_START},
        {SCE_CTRL_UP, PAD_BUTTON_UP},       {SCE_CTRL_DOWN, PAD_BUTTON_DOWN},
        {SCE_CTRL_LEFT, PAD_BUTTON_LEFT},   {SCE_CTRL_RIGHT, PAD_BUTTON_RIGHT},
    };
    for (unsigned i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        if (c.buttons & map[i].vita) {
            out->buttons |= map[i].gc;
        }
    }
    if (c.buttons & SCE_CTRL_LTRIGGER) {
        out->buttons |= PAD_TRIGGER_L;
        out->trigger_l = 255;
    }
    if (c.buttons & SCE_CTRL_RTRIGGER) {
        out->buttons |= PAD_TRIGGER_R;
        out->trigger_r = 255;
    }
    out->stick_x = Axis(c.lx, 0);
    out->stick_y = Axis(c.ly, 1); // up is positive on the GameCube
    out->substick_x = Axis(c.rx, 0);
    out->substick_y = Axis(c.ry, 1);
    port_input_script(out);
    return 1;
}

void port_pad_rumble(int chan, int on) {
    (void)chan;
    (void)on;
}
