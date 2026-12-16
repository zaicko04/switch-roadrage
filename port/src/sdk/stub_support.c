// Called by the generated placeholders (build/gen/stubs.c) when the game reaches code the port
// does not provide yet. Stops with the symbol's name and original GameCube address.
// Set PORT_STUBS=continue to log each one once and carry on (returning 0) while exploring.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void port_stub_hit(const char* name, unsigned int address) {
    static int mode = -1;
    if (mode < 0) {
        const char* env = getenv("PORT_STUBS");
        mode = env && strcmp(env, "continue") == 0;
    }
    if (mode) {
        // One line per distinct name; the list is short enough for a linear search.
        static const char* seen[4096];
        static int count;
        for (int i = 0; i < count; i++) {
            if (seen[i] == name) {
                return;
            }
        }
        if (count < 4096) {
            seen[count++] = name;
        }
        fprintf(stderr, "[port] unimplemented: %s (0x%08X), continuing\n", name, address);
        return;
    }
    fprintf(stderr, "[port] unimplemented: %s (0x%08X)\n", name, address);
    fflush(stderr);
    abort();
}
