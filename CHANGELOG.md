# Changelog

Versions of RoadRage-NX (PAL GSPP69). "Console" = verified on the tester's Switch OLED.
Detailed history in [docs/DEVELOPMENT_HISTORY.md](docs/DEVELOPMENT_HISTORY.md).

## Part I · ChatGPT/Codex

- **R1** – Docker, devkitARM, libnx32, ELF32 validation and NPDM permissions to load ExeFS through Atmosphère.
- **R2** – deko3d initialised: queue, commands, framebuffers, presentation and shaders. Colour triangle (console).
- **R3** – Images, samplers and UVs. Animated checkerboard (console).
- **R4** – Game units compiled and linked with Pure3D, PDDI, services and PAL data. Stopped in RadScript (`no factory for type 'create'`).
- **R5** – The 8 RadScript keywords fixed; GUI, loading and texture preload (console). Stopped at the first video (`current<0 && g_renderQueue`).
- **R6** – PDDI/VI coordination: VI reuses the active target. First video frame (console); no sound, game closes.
- **R7** – HVQM4 and audio instrumentation, AudioOut at 48 kHz. Movies initialised (console); silence and a crash still pending.

## Part II · Claude

- **R8** – Movie texture ring, audio on core 2, `crash.log` with an AArch32 handler. Sound and the menu (console).
- **R9** – `port_split2` with semaphores (libnx32 LEvent autoclear).
- **R10** – Per-vertex GX lighting and linear fog in deko3d.
- **R11** – Unsupported GX states are logged instead of closing; mipmaps use the base level.
- **R12** – 16 MB per bank, shared light block, `boot.log` in a ring with a writer thread.
- **R13** – softfp ABI order in `cScaledVolume::Test` (Burns AI). Full game (console).
- **R14** – GPU times in the log, `env.txt`, cinematic modes, Switch buttons and texts.
- **R15** – GUI sequencer argument order in ARM (destination photo).
- **R16** – Fix: texture levels were uploaded with the base height (crash when loading the track).
- **R17** – Tiled textures off by default (`PORT_TILED=1`). Stable (console).
- **R18** – A/B/C measurement: the TEV interpreter took 85%+ of the GPU (console).
- **R19** – Specialised TEV programs (4 shapes) and Vita draw distance. 57–60 FPS (console).
- **R20** – Audio 4 × 5 ms (20 ms); single sideways Joy-Cons.
- **R21** – 16:9 menus ("zoom"): Hor+ 3D, centred 2D, full-screen backgrounds.
- **R22** – Controllers configured at startup; startup crash with Joy-Cons fixed.
- **R23** – `PORT_UNLOCK_ALL=1` without touching the save (console).
- **R24** – Horizontal hold type after activating Npad; 4:3 3D backgrounds enlarged; cinematics cropped to 16:9 (console).
- **R25** – `NpadStandard`: single Joy-Cons stay separate (console); vibration of a single Joy-Con.
- **R26** – Single Joy-Con stick turned; stick as a + pad in menus.
- **R27** – `PORT_LANGUAGE` (Spanish); menu stutter fixed; full-screen menu background with less distortion. 2 players and several locations (console).
- **R28** – Stick in menus with a single press and repeat (0.45 s / 0.18 s). Pending on console.
