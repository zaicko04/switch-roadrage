# Installation

## Required
- Switch with Atmosphère.
- Your own PAL disc of The Simpsons Road Rage (GSPP69).

## Files on the microSD
- `atmosphere/contents/017DF99724620000/exefs.nsp`: the game (from the package of each version).
- `switch/RoadRage-NX/GSPP69/files/`: the files of your disc.
- `switch/RoadRage-NX/save/`: the save (it is created on its own).
- `switch/RoadRage-NX/env.txt`: options (see OPCIONES.md).
- Logs: `switch/RoadRage-NX/boot.log` and `crash.log` (overwritten on every start).

It is launched from HBmenu. To play on another console, copy the same folders.

## Installable NSP (icon on the HOME menu)
Requires sigpatches on each console. The NSP is built on your PC with your own keys
(`prod.keys` from Lockpick_RCM; never share them) and hacBrewPack:

    hacbrewpack -k prod.keys --titleid 017df99724620000 --exefsdir exefs --controldir control --noromfs --nologo --nspdir nsp

- `exefs/`: `main` and `main.npdm` from the build (`nx/out/RoadRage-NX-exefs/`).
- `control/`: `control.nacp` (made with `nacptool`) and `icon_AmericanEnglish.dat` (JPEG 256×256).
- If `exefs.nsp` is also in `atmosphere/contents/017DF99724620000/`, Atmosphère runs that
  version: that is how you update without reinstalling the NSP.

## Why it is not an .nro
The Homebrew Launcher only loads 64-bit programs, and this port is 32-bit (requirement of the
project: the decompilation keeps the GameCube's 32-bit structures and pointers).
