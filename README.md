# The Simpsons Road Rage — PS Vita Native Port

A native PlayStation Vita port of **The Simpsons Road Rage**, built on a C++
decompilation of the GameCube release and running the GameCube disc's own data
on the console. That covers the front end, all six starting locations,
passengers, traffic, pedestrians, the HUD, movies, sound and music, and saving.

The goal is to play like the GameCube original. Game logic, physics, AI and
handling are the original code, recompiled; the Vita work replaces only the
GameCube's hardware layer (graphics, audio, input, disc and memory card).
There is no emulation and no recompiler: the game runs as native ARM code.

> **No game data is included.** This repository has no game assets. You need
> your own legally owned copy of the GameCube game. This project is not
> affiliated with, authorized or endorsed by Fox Interactive, Electronic Arts,
> Radical Entertainment or the owners of The Simpsons.

Disclosure: Whilst I know a bit of programming and coding, I used AI to help accelerate areas of this port that otherwise would have taken me forever. AI used was Claude Opus.

---

## Contents

- [What's in the port](#whats-in-the-port)
- [What you need](#what-you-need)
- [Installation](#installation)
- [Controls](#controls)
- [Options](#options)
- [Reporting problems](#reporting-problems)
- [Building from source](#building-from-source)
- [Repository layout](#repository-layout)
- [The decompilation](#the-decompilation)
- [Credits](#credits)
- [License and legal](#license-and-legal)

---

## What's in the port

- **The GameCube game.** Road Rage, Sunday Drive, Mission Mode, the rating
  and progress screens, high scores and saving, all from the decompiled
  GameCube PAL code.
- **60 FPS.** A locked 60 FPS in all six locations at 960×544.
- **Widescreen.** Races fill the 16:9 screen with a wider view (same vertical
  field of view, more at the sides). HUD elements are moved to the screen
  edges, keeping their size. Menus and cutscenes stay 4:3, pillarboxed.
- **Graphics.** A Vita renderer that draws straight to the GPU (GXM). The
  GameCube's texture combiner setups become shader variants compiled on the
  console and cached. Car shadows, fog and the original effects are kept.
- **Draw distance.** Scenery reaches 1.4× and cars, traffic and pedestrians
  1.25× as far as on the GameCube, in all six locations.
- **PlayStation button prompts.** On-screen GameCube buttons and controller
  wording are replaced with PlayStation glyphs and terms, in every language.
- **Movies.** The game's HVQM4 movies are decoded on the Vita at full rate.
- **Multicore.** Game logic, GPU submission, skinning, audio and disc
  streaming are spread across the Vita's cores.
- **Clock speeds.** The game sets the Vita's highest standard clocks: CPU
  444 MHz, memory bus 222 MHz, GPU 222 MHz (crossbar 166 MHz). No overclocking
  plugin is used or needed.

**Known issues:**
- The game's reverb is not mixed yet (sound is otherwise complete).
- The GameCube triggers are analog; the Vita's L and R act as fully pressed.
- Very busy race starts can still dip briefly.

---

## What you need

- **The Simpsons Road Rage for GameCube, PAL version (`GSPP69`).**
  Other regions and versions are not supported.
- A **PS Vita or PS TV** with **HENkaku / Ensō** custom firmware.
- **VitaShell**, to install the VPK and copy files.
- **`libshacccg.suprx`** extracted to `ur0:data/external/libshacccg.suprx`.
  The renderer compiles its shaders on the console and needs it. If you don't
  have it yet, extract it with **ShaRKBR33D**.
- About **800 MB** free on the memory card for the game data (plus room for
  your disc image if you let the game install from it).

No plugins are needed.

---

## Installation

### 1. Install the VPK

Copy `roadrage.vpk` from the [Releases](https://github.com/elmnt22/vita-roadrage/releases)
page to your Vita and install it with VitaShell. It shows up as
**Simpsons Road Rage** (title ID `SMRR00001`).

### 2. Add your game

**Option A: drop in your disc image (easiest).** Copy your dump of the disc
(`.rvz`, `.iso` or `.gcm`) to **`ux0:data/roadrage/`**, for example
`ux0:data/roadrage/GSPP69.rvz`. On the first start the game installs itself
from it. This takes a few minutes and shows progress on screen. Every file is
checked against the known-good PAL disc. When it finishes, you can delete the
image (✕) to free its space, or keep it (○).

RVZ files made by Dolphin with its default Zstandard compression (or no
compression) are supported. If you used bzip2 or LZMA, convert the image again
in Dolphin. You need about 800 MB free for the installed files, plus the image
itself until you delete it.

**Option B: copy the files yourself.** Extract the files from your disc image
(for example with Dolphin: right-click the game → Properties → Filesystem →
right-click the disc → Extract Files) and copy the contents of the disc's
`files` folder to **`ux0:data/roadrage/data/`** on the Vita:

```
ux0:data/roadrage/data/
├── always.rcf
├── loading.rcf
├── nis.rcf
├── stechng.rcf
├── art/
├── movies/
├── sound/
└── typ/
```

`main.dol` and the other `sys` files are not needed: the decompiled code
replaces them. If `data/` already holds the game, the installer does nothing.

Saves go to `ux0:data/roadrage/save/` and the log to
`ux0:data/roadrage/log.txt`. On the first start the game shows **Preparing
graphics** for about 20 seconds while it compiles its main shader; shaders are
cached in `ux0:data/roadrage/shaders/`, so later starts skip this. A few more
are compiled the first time each new effect appears (a fraction of a second
each).

### 3. Play

Start **Simpsons Road Rage** from the LiveArea.

---

## Controls

The Vita buttons map to the GameCube pad:

| Vita | GameCube |
| --- | --- |
| ✕ | A |
| ○ | B |
| □ | X |
| △ | Y |
| SELECT | Z |
| L / R | L / R triggers (fully pressed) |
| Left stick / D-pad | Control Stick / Control Pad |
| Right stick | C-Stick |
| START | START |

Steering behaves as on the GameCube: past a small tilt the stick turns at full
lock.

---

## Options

An optional text file, `ux0:data/roadrage/env.txt`, changes settings at boot,
one `NAME=value` per line. Normal play needs none of them.

| Setting | Effect |
| --- | --- |
| `PORT_WIDESCREEN=0` | 4:3 races, pillarboxed, as on the GameCube |
| `PORT_DRAWDIST=1.4` | Scenery draw distance as a multiple of the GameCube's (Vita default: 1.4). Higher costs frame rate |
| `PORT_DRAWDIST_ACTORS=1.25` | The same for cars, traffic and pedestrians (Vita default: 1.25) |
| `PORT_GC_PROMPTS=1` | Keep the GameCube button prompts |
| `PORT_UNLOCK_LOCATIONS=1` | All six starting locations selectable from the start |
| `PORT_SHADOW_LATE=1` | Draw the car shadows in the GameCube's order (they can then darken the HUD) |

Other `PORT_*` switches turn individual optimisations off or enable
diagnostics for testing. Search the source for `getenv("PORT_`.

---

## Reporting problems

Open an [issue](https://github.com/elmnt22/vita-roadrage/issues). Attach
`ux0:data/roadrage/log.txt` from the run with the problem, plus a screenshot
for a visual problem.

If [kubridge](https://github.com/bythos14/kubridge) is installed, a crash also
writes `crash.txt` to the same folder; please attach that too. Without kubridge
the game runs normally.

---

## Building from source

You only need this to build the port yourself. Players can use the
release files.

### Vita

**Requirements:** [VitaSDK](https://vitasdk.org/) (with vitashark, mathneon,
FreeType and libpng), CMake 3.20+, Ninja and Python 3.

```sh
cmake -S port -B port/build-vita -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build port/build-vita     # -> port/build-vita/roadrage.vpk (+ eboot.bin)
```

The VPK step reads the LiveArea art from `img/` (`icon0.png`, `bg.png`,
`starticon.png`, `boot_splash.png`). It is not in the repository; put your
own images there.

See [port/README.md](port/README.md) for how the decompiled units are linked
and the ABI notes.

---

## Repository layout

| Path | Contents |
| --- | --- |
| `src/game/` | Game code: races, cars, physics, AI, passengers, traffic, missions, HUD and menus |
| `src/pure3d/`, `src/radcore/`, `src/scrooby/` | Radical's engine: Pure3D renderer, core library (files, sound, memory), Scrooby front end |
| `include/` | Headers for all of the above |
| `port/src/vita/` | Vita platform layer: boot, GXM renderer, input, crash handler |
| `port/src/pddi/` | The renderer backend the game draws through |
| `port/src/sdk/` | The GameCube SDK as the game calls it: OS, DVD, audio (AX), memory card, HVQM4 movies |
| `port/tools/` | Build-time link resolution, LiveArea and prompt-glyph generators, device tools |
| `config/`, `configure.py`, `tools/` | The GameCube decompilation build (decomp-toolkit) |
| `docs/` | Decompilation notes and research |

---

## The decompilation

The port's source is a decompilation of the GameCube `main.dol` (`GSPP69`).
Every game unit is decompiled: 8,123 of 9,059 functions compile to the
original code, 6,003 of them byte for byte, and the rebuilt `main.dol` matches
the retail SHA-1. The GameCube build stays in the tree and must keep matching;
all port changes sit behind `#ifdef PORT`.

To build the GameCube version, put your disc image in `orig/GSPP69/` and run
`python configure.py && ninja`. See [docs/DECOMP.md](docs/DECOMP.md) and
[PLAN.md](PLAN.md).

---

## Credits

- **[decomp-toolkit](https://github.com/encounter/decomp-toolkit)** and
  **[objdiff](https://github.com/encounter/objdiff)** by encounter, and the
  GC/Wii decompilation community.
- The **[VitaSDK](https://vitasdk.org/)** team, and
  **[vitashark](https://github.com/Rinnegatamante/vitaShaRK)** by
  Rinnegatamante for on-console shader compiling.
- **[VitaShell](https://github.com/TheOfficialFloW/VitaShell)** and
  **HENkaku / Ensō** by TheFloW and contributors. Players need them to run
  homebrew.
- **ShaRKBR33D** / **SharkF00D** for extracting `libshacccg.suprx`.
- **[vitacompanion](https://github.com/devnoname120/vitacompanion)** by
  devnoname120, for FTP and remote launch during development.
- **[kubridge](https://github.com/bythos14/kubridge)** by bythos14, for the
  optional crash reports.
- **[Dolphin](https://dolphin-emu.org/)**: its RVZ format documentation
  (`docs/WiaAndRvz.md`) and reference reader, which the disc installer follows.
- **[FreeType](https://freetype.org/)**, **[libpng](http://www.libpng.org/)**,
  **[zlib](https://zlib.net/)** and **[Zstandard](https://facebook.github.io/zstd/)**.
- The PSPSDK debug font (via the VitaSDK samples) for the installer's screens.
- **Radical Entertainment**, **Fox Interactive** and **Electronic Arts** for
  the original game.

## License and legal

The project's own code is released under the
**[PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0)**
(see [LICENSE](LICENSE)): you may use, change and share it for any
noncommercial purpose; commercial use is not permitted. Third-party code keeps
its own license.

The Simpsons and The Simpsons Road Rage are trademarks of their respective
owners. All game content belongs to its owners. This project ships none of it:
the port loads the data from your own copy at runtime.
