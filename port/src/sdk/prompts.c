// PlayStation wording for the game's GameCube controller text (the Controls page in the front-end
// archives, art/gui/?fe3.rcf; Italian uses the English strings). Scrooby passes each hard-coded
// page string through port_prompt_text (scrooby/Scrooby_FeProjectChunkHandler.cpp); the button
// pictures are swapped in png_shim.c. PORT_GC_PROMPTS=1 keeps the GameCube originals.
#include <stdlib.h>
#include <string.h>

int port_gc_prompts(void) {
    static int keep = -1;
    if (keep < 0) {
        const char* env = getenv("PORT_GC_PROMPTS");
        keep = env && env[0] == '1';
    }
    return keep;
}

static const struct {
    const char* gc;
    const char* ps;
} s_text[] = {
    // English, Italian
    {"+Control Pad or Control Stick", "D-pad or left stick"},
    {"or C Stick Up", "or right stick up"},
    {"or C Stick Down", "or right stick down"},
    {"START / PAUSE", "START"},
    // French
    {"Manette + ou stick directionnel", "Croix directionnelle ou stick gauche"},
    {"ou Stick C vers le haut", "ou stick droit vers le haut"},
    {"ou Stick C vers le bas", "ou stick droit vers le bas"},
    // German
    {"Digitales Steuerkreuz oder Control Stick", "Richtungstasten oder linker Stick"},
    {"oder C-Stick oben", "oder rechter Stick oben"},
    {"oder C-Stick unten", "oder rechter Stick unten"},
    {"START/PAUSE", "START"},
    // Spanish
    {"+Panel de Control o Stick de Control", "Cruceta o stick izquierdo"},
    {"o Stick de Control Arriba", "o stick derecho arriba"},
    {"o Stick de Control Abajo", "o stick derecho abajo"},
};

const char* port_prompt_text(const char* text) {
    if (!text || port_gc_prompts()) {
        return text;
    }
    for (size_t i = 0; i < sizeof(s_text) / sizeof(s_text[0]); i++) {
        if (strcmp(text, s_text[i].gc) == 0) {
            return s_text[i].ps;
        }
    }
    return text;
}
