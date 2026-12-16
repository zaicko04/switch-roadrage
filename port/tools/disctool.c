// The disc installer (src/host/disc_install.c) on its own, for testing on PC:
//   disctool <folder with the disc image> <data folder>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "port/disc_install.h"

void port_log(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

static void Show(void* ctx, const char* title, const char* text, float progress) {
    (void)ctx;
    printf("== %s (%.1f%%)\n%s\n", title, progress * 100.0f, text);
    fflush(stdout);
}
static int Ask(void* ctx) {
    (void)ctx;
    const char* a = getenv("DISCTOOL_DELETE");
    printf("-> %s\n", a && a[0] == '1' ? "yes" : "no");
    return a && a[0] == '1';
}
static void Wait(void* ctx) {
    (void)ctx;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: disctool <image folder> <data folder>\n");
        return 2;
    }
    DiscInstallUi ui = {Show, Ask, Wait, NULL};
    return disc_install(argv[1], argv[2], &ui) ? 0 : 1;
}
