# RoadRage-NX

Native port of **The Simpsons Road Rage** (GameCube, PAL GSPP69) to **Nintendo Switch**.
It is not emulation: the game code comes from the community decompilation (the same base as
the PS Vita port, vita-roadrage) and is compiled for the Switch's ARM CPU in 32-bit mode
(AArch32), with deko3d graphics and libnx32.

This branch (`roadrage-nx`) records the work from version R7 to R28. The full history, including
the work up to R7 with ChatGPT/Codex, is in [../DEVELOPMENT_HISTORY.md](../DEVELOPMENT_HISTORY.md).

**No game data is included.** Each person uses the files of their own PAL disc. The
compiled packages (`exefs.nsp`) are not published in this repository because they contain
data from the original executable.

## Documents
- [ESTADO.md](ESTADO.md): what works on the console, what has not been tested yet, and known limitations.
- [HISTORIAL.md](HISTORIAL.md): what each version changed (R7 to R28) and why.
- [INSTALACION.md](INSTALACION.md): how to install it and how to build the installable NSP.
- [OPCIONES.md](OPCIONES.md): the options in `env.txt`.
- [INFORME-RENDIMIENTO.md](INFORME-RENDIMIENTO.md): measurements before and after optimising.
- `leeme/`: the notes of each package (R14, R20 to R28).
- `logs/`: real console logs used as evidence.

## Hard requirements of the project
- ARM32 (AArch32), deko3d and libnx32. No AArch64, OpenGL or Vulkan.
- Keep the decompilation and Pure3D / Radcore / Scrooby / PDDI.
- No emulation, no silent stubs, no removing earlier progress.
- Compatible with Atmosphère, with no other custom firmware.
- Nothing counts as verified until it has been tested on real hardware.

## Building
Docker (vita2hos devcontainer image, devkitARM) through `nx/run`. Order of the stages:
`pal.py` → `sdk.sh`, `game.sh`, `gx.sh`, `abi.sh`, `codecs.sh`, `services.sh` → `resolve.py` →
`link.sh` → `check_link.py` → `package_game.sh` (PROGRAM_ID=0x017DF99724620000) →
`audit.py`, `verify_game.py`, `verify.py` → `test_services.sh`, `test_mesh.sh`, `test_gx.sh`.
It needs the `main.dol` from your own disc (it is not in the repository).
