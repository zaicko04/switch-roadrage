// The disc installer (port/src/host/disc_install.c): fills the data folder from the player's own
// GameCube disc image, so no one has to extract the disc's files by hand.
#ifndef PORT_DISC_INSTALL_H
#define PORT_DISC_INSTALL_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DiscInstallUi {
    // A screen of text: a title, a few lines (\n-separated), and progress in [0, 1] (< 0: no bar).
    void (*show)(void* ctx, const char* title, const char* text, float progress);
    // Waits for a yes / no answer to the screen just shown: 1 yes, 0 no.
    int (*ask)(void* ctx);
    // Waits until the player has read an error (then the app quits).
    void (*wait)(void* ctx);
    void* ctx;
} DiscInstallUi;

// Called at boot, before the game starts. imageDir: the folder searched for a disc image
// (*.rvz, *.iso, *.gcm); dataDir: the folder the game reads its files from.
//   - The data folder already holds the game (copied by hand, or a finished install): nothing to do.
//   - Else, a disc image in imageDir: checks it is the supported version, extracts the disc's
//     file tree into dataDir, checks every file against the known-good list, and offers to delete
//     the image.
// Returns 1 when the game can start, 0 when it can't (the reason was shown through ui).
int disc_install(const char* imageDir, const char* dataDir, const DiscInstallUi* ui);

#ifdef __cplusplus
}
#endif

#endif
