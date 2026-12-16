# Road Rage port

The decompiled game (`../src`, `../include`) built for the PS Vita. The GameCube build is untouched: game sources change only inside `#ifdef PORT`
branches, and `tools/scoring` must still report the round-23 baseline afterwards.

## Building

See the top-level [README](../README.md#building-from-source) for the VitaSDK build.

## Layout

| Path | What |
|---|---|
| `include/port/compat.h` | force-included into every game unit: PowerPC intrinsics, `main` -> `RoadRageMain` |
| `include/port/platform.h` | the C host interface (time, threads, memory, log) the SDK layer runs on |
| `src/sdk/` | the GameCube SDK / MSL C as the game calls them (OS, ...), built with the game's ABI |
| `src/vita/` | the Vita backend: `main`, `platform.h` on libgxm / sceCtrl / sceAudioOut |
| `excluded_units.txt` | game units the port does not compile (GX FIFO internals, include-only units) |
| `tools/linkmap.py` | generates `build/gen/aliases.ld` and `build/gen/stubs.c` at build time |

## How the game links

Decompiled units call each other through stand-in names (`fn_8004C288`, another unit's name for
the same function, `lbl_80269D14`). The GameCube build never links those units together; the port
does. `tools/linkmap.py` resolves them at build time:

1. Address comments (`// 0x8004C288`) above definitions, read through the objects' debug info.
2. The original `main.dol` (`tools/gcrefs.py`): every external reference in the GameCube objects
   has a relocation, and the DOL holds the resolved branch or address there, so each stand-in's
   real target address is known whatever name a unit used.
3. Matching `symbols.txt` names (CodeWarrior demangled by `dtk`) to GCC definitions, the port's
   SDK layer and the C runtime (`strcat`, `__nw__FUl` -> `operator new`).

The results go into `build/gen/aliases.ld` (an implicit linker script of `stand_in = real;`).
Whatever nothing provides gets a placeholder in `build/gen/stubs.c`. A placeholder function
prints its name and original address and stops; `PORT_STUBS=continue` logs and returns 0
instead. Data placeholders are zeroed storage. `build/gen/unresolved.txt` says why each one is
there, `build/gen/review.txt` lists aliases whose declared and defined parameters differ, and
`tools/stubinventory.py` groups the placeholders by GameCube library with the SDK names the
decomp notes beside each declaration.

`tools/dupcheck.py` lists symbols defined in more than one unit in a way the PE linker rejects
(usually an inline wrapper in a stand-in class next to the real out-of-line definition).
