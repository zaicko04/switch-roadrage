# Simpsons Road Rage: Decompilation and Vita Port Plan

**Goal:** a full, byte-matching decompilation of the GameCube release (`GSPP69`, PAL, En/Fr/De). That decomp is then the base for a native PlayStation Vita port.

**Ground rule:** this repository contains only reconstructed source code and tools. No game binaries, assets or disc images are ever committed. Users supply data from their own disc.

## 0. Hard requirements

### R1: One game copy is all anyone needs
- **Players need only one GameCube disc image of Road Rage.** The port reads the GameCube data files and nothing else. It never needs the Xbox or PS2 versions, and never mixes in their assets.
- **Contributors also need only the GameCube disc.** The matching build uses `main.dol` from that disc. The Xbox and PS2 executables are optional research aids for maintainers. Anything learned from them is committed as plain names and types in `symbols.txt` and the headers, so no one else needs those discs.
- **The port doesn't use `main.dol` at all.** The decompiled code replaces it, so the port only reads the data files (`*.rcf`, `typ/`, `movies/`, `sound/`).
- **One-step install.** The user points the installer at their own disc image (`.iso`, `.gcm`, `.rvz`, `.ciso`) or an extracted folder. The installer:
  - checks it against a hash list of known-good dumps
  - extracts only the files the port needs into `ux0:data/roadrage/`, or the PC data folder
  - prints a clear error for an unsupported or damaged dump

  It runs on PC (a converter tool), and ideally on the Vita too, reading an image copied to `ux0:`.
- **Supported dumps:** `GSPP69` (PAL En/Fr/De; the GUI archives also hold Italian and Spanish) is the baseline. NTSC-U (`GSPE69`) is a stretch goal, enabled once its data files are checked against the same loaders. Any version that needs different code paths is out of scope.
- **Consequence:** the port must handle GameCube asset formats natively: GameCube textures, possibly big-endian Pure3D chunks, DSP-ADPCM audio and HVQM4 (`.h4m`) movies. Converting Xbox or PS2 assets is not an option.

### R2: On-screen prompts show PlayStation buttons
Findings (GameCube data, 2026-11-30):
- **Image prompts.** The GUI archives (`art/gui/{e,f,g,i,s}{fe1,fe2,fe3,ig}.rcf`) hold separate textures for each button:
  - `Images\CtrlIcon\{abut,bbut,xbut,ybut,zbut,ltrig,rtrig}.png`
  - small variants `sm*.png`
  - `Images\Pause\A_Z.png`
  - the in-game copies under `ingame\Resource\Images\CtrlIcon\`
- **Text prompts.** Some prompts are words, in every language: "Control Pad or Control Stick", "START / PAUSE", "press START to continue", "VibrationButton".
- **Code.** The game names its inputs `AnalogTriggerL/R`, `TriggerL/R`, `*STICK*`, `AnalogButton`, `CUserInputButton` and `IButtonMapper`. The game has its own button-mapping layer, which the port can plug into.

Implementation:
- **Texture override by name.**
  - In the port's Pure3D texture loader, a table replaces each GameCube button texture with our own PlayStation-style glyph of the same size (both the normal and `sm` versions).
  - `A_Z.png` and any other composite images get redrawn replacements.
  - Nothing on the user's disc is modified; the swap happens in memory.
- **Text override.** A per-language string table rewrites controller wording to PlayStation terms ("directional buttons or left stick", "START", "L/R"). It applies wherever Scrooby text is loaded.
- **One mapping table.** It drives both the physical controls (Vita → GameCube `PADStatus`) and the prompt glyphs. If a player remaps a button, the prompts follow.
- **Our own artwork.** The glyphs are original artwork made for this project (simple shapes for △ ○ ✕ □, L, R, START, SELECT, sticks), stored in `port/assets/prompts/` under the project licence. They're not copied from any Sony or Nintendo asset.
- **Missing controls.** The Vita has no Z button, analog triggers, C-stick or rumble:

  | GameCube | Vita (provisional; confirm once button functions are decompiled) |
  |---|---|
  | A | ✕ |
  | B | ○ |
  | X | □ |
  | Y | △ |
  | Z | SELECT, or a rear-touch zone |
  | L / R (analog) | L / R (digital, ramped to analog values), with an option for right-stick or rear-touch analog |
  | Control Stick / Control Pad | left stick / directional buttons |
  | C-stick | right stick |
  | START | START |

  On PS TV with a DualShock 3/4, L2/R2 give true analog triggers and vibration. The vibration option is hidden on handheld Vita.

---

## 1. Starting facts (measured, 2026-11-28)

| | GameCube (primary) | Xbox (reference) | PS2 (reference) |
|---|---|---|---|
| Executable | `main.dol`, 2.56 MB | `default.xbe` (`simpsons.exe`, nightly build `011026.0`) | `SLES_506.28`, stripped ELF |
| Code | `text1` 0x800058E0–0x801FC300, about 517k instructions | 1.3 MB x86 `.text`; D3D, DSOUND and Bink in separate sections | 2.2 MB MIPS `.text` |
| Compiler | Metrowerks CodeWarrior (version to be confirmed) | MSVC, XDK 4034 | EE-GCC |
| Symbols | None (no `.map` on disc) | None (`.pdb` not shipped) | None |
| Class names from RTTI | 716 | 766, with MSVC class hierarchy descriptors | 831 |

- **Estimated function count:** 6,933 stack-frame prologues plus leaf functions gives roughly **8,000–10,000 functions**.
- **SDK landmarks:** Dolphin OS `$Revision: 49 $` and `MetroTRK for Dolphin v0.8` date the SDK to early 2001. Also linked are DVD, GX, VI, SI, PAD, CARD, AI, AR, ARQ and DSP, plus the MSL C/C++ runtime. Only about 530 paired-single instructions appear, so there's little hand-written Gekko math.
- **Radical libraries:** radcore ("RADCORE CEMENT LIBRARY"), radmath, radsound, Pure3D (`tP3DFileHandler`, `tImageConverter`) and Scrooby (the `Fe*` front-end UI).
- **Shared codebase:** 631 class names appear in all three versions, so understanding gained from one version transfers to the others.
- **Asset compatibility (preliminary):**
  - The `.rcf` and `.typ` headers are identical across platforms, and the `.typ` header fields are little-endian even on GameCube.
  - `art/dest/*.rcf` files have the same size on all three platforms but different contents.
  - Still to check: whether the Pure3D chunk data inside the archives is little-endian on GameCube too. If it is, the port mostly doesn't need to byte-swap assets. The port reads GameCube data only, so the answer decides how much byte-swapping the loaders do (see R1).

## 2. Repository layout (decomp-toolkit template)

```
orig/GSPP69/            user-supplied disc files (gitignored)
config/GSPP69/
  config.yml            dtk project config
  symbols.txt           every named symbol: address, size, type
  splits.txt            translation-unit (TU) boundaries
src/
  dolphin/              Nintendo SDK (os, dvd, gx, pad, card, ai, ar, dsp, ...)
  runtime/ MSL/ TRK/    CodeWarrior runtime, MSL C/C++, MetroTRK
  radcore/ radmath/ radsound/ pure3d/ scrooby/   Radical engine libraries
  game/                 Road Rage game code (vehicles, AI, missions, flow, frontend, ...)
include/
tools/                  rvz.py, xiso.py, and future asset tools (rcf/p3d)
port/                   platform layer for the PC and Vita builds (non-matching)
docs/                   reverse-engineering notes, file formats, class maps
```

**Build stack:**
- `configure.py` generates the `ninja` build, which uses decomp-toolkit (dtk), the CodeWarrior GC compilers (`mwcceppc`, run through wibo on Windows/Linux) and objdiff.
- Progress is published from the objdiff report.
- Individual functions are worked on in decomp.me scratches.

## 3. Phases

### Phase 0: Infrastructure (days)
- [ ] `git init` and a `.gitignore` covering `orig/`, `build/` and all disc formats.
- [ ] Extraction: `tools/rvz.py <rvz> sys orig/GSPP69/sys` and `extract orig/GSPP69/files`.
- [ ] Import the dtk template: `configure.py`, a `config.yml` pointing at `main.dol`, and a SHA-1 check of the DOL.
- [ ] A Ghidra project with all three executables, the GameCube/Xbox loaders and a shared data-type archive.
- [ ] Contributor docs: how to extract a disc, build, use objdiff, and name things.

### Phase 1: Analysis and splitting (1–3 weeks)
- [ ] Run `dtk dol` analysis to find functions, jump tables, `.ctors`/`.dtors`, `extab`/`extabindex` and the small-data sections (`_SDA_BASE_`, `_SDA2_BASE_`).
- [ ] **Identify the compiler version.** Compare the prologue/epilogue style, `extab` format, string pooling and float-constant layout against the CodeWarrior GC 1.x builds. An early-2001 SDK suggests GC 1.2.5 or nearby. The SDK and MSL are often built with a different compiler version than the game, so each library group gets its own flags.
- [ ] Find the library boundaries. The link order is usually: runtime/MSL → game → Radical libraries → Dolphin SDK → TRK. Mark the boundaries in `splits.txt`.
- [ ] Split into translation units using padding and alignment gaps, `.ctors` entries, `extab` grouping and rodata/string-pool order.
- **Done when:** the split build re-links to a SHA-1-identical `main.dol`, with every TU still in assembly.

### Phase 2: Symbol recovery (ongoing, front-loaded)
- [ ] **RTTI and vtables.** Name every class and its vtable, and type virtual methods by slot.
  - MSVC RTTI on Xbox includes base-class arrays, which give us the **full class hierarchy**. Apply it to GameCube.
  - PS2 GCC RTTI (`__si_class_type_info`/`__vmi_class_type_info`) also encodes base classes and cross-checks the result.
- [ ] **Cross-binary function matching.** Use string and constant references, call-graph shape and vtable slots to carry names Xbox → GameCube. Ghidra BSim or Version Tracking can automate the bulk.
- [ ] **Strings.** Use debug, assert and error strings (for example `radSoundBufferAsyncLoaderAdpcmPs2 ...`, `../../Src/radfile/file.cpp`) to name functions and recover source file names.
- [ ] **SDK signatures.** Apply known Dolphin SDK, MSL and TRK symbols from existing decomp projects, if they're for a matching SDK revision. This should name a large block of functions automatically.
- [ ] Track coverage: the percentage of functions with real names.

### Phase 3: Matching decompilation (the bulk; months to years)
Order of attack, chosen for the most leverage first:

1. **radcore and radmath.** Memory, file I/O, objects, math, containers and strings. Everything else depends on these.
2. **Pure3D and its loaders.** The `.p3d` chunk handlers, textures, geometry, animation and the scene graph. Simpsons: Hit & Run uses the same engine, and community format notes for it help with naming (notes only, no code copied).
3. **radsound, Scrooby and the front end.**
4. **Game code.** Task/flow, the vehicle database and physics, character AI, missions, HUD, the memory card and settings.

**Working practices:**
- Work one TU at a time.
- Accept non-matching functions temporarily (`NONMATCHING`, linked from asm) so the game stays buildable.
- Inline asm is allowed only where the original used it (some SDK and paired-single code).
- Name and document headers as you go. Struct layouts go in `include/` and are shared with the Ghidra data-type archive.

**Out of scope: the Nintendo SDK, MSL C, MetroTRK and the CodeWarrior runtime** (`0x800C9730`–`0x80104900`; decided 2026-12-02). They stay linked from asm and are not decompiled. The Vita port replaces the whole platform layer (see Phase 4), so none of that code is compiled for the port; the port only needs the game's calls into it (names, arguments, struct layouts), which headers and public documentation cover. The MSL **C++ headers** (`include/msl`: deque, list, string...) are still written, because game code is built on them. If a matching open-source SDK revision turns up later, dropping it in is an optional extra, never a blocker.

**Also out of scope: third-party C libraries** (`0x801A3F00`–`0x801D03E4`, 464 functions; decided 2026-12-03): FreeType 2.x (from `FT_Sqrt32` at `0x801A3F00`), libpng 1.0.3 (~`0x801BDCB0`) and zlib/inflate 1.1.3 (~`0x801CCDFC`). They stay linked from asm like the SDK; the Vita port links the upstream libraries instead. Matching them by compiling the upstream sources is an optional extra, never a blocker.

**GameCube-only backend code** (decided 2026-12-02): the GameCube rendering backend under PDDI (`game/gc*.cpp`), radcore's GameCube drivers (`*Gcn*`: controllers, memory card) and radSound's GameCube hardware layer. The port replaces all of these, so they are decompiled to readable, logically equivalent C++ (the reference for writing the Vita versions) but get **no byte-match polishing**. A function is done when its `match.py -v` diff shows only register-number or instruction-order differences (no differing constants, field offsets, calls, branches or comparisons; usually 95%+ per function); it is then left `// NONMATCHING` and stays linked from asm, so the build is still SHA-1-identical. Class and struct layouts in these units must still be exact (sizes, field offsets, vtable order), because the portable PDDI code the port keeps shares them. The end-of-project NONMATCHING polish pass skips these units. The portable PDDI layer (`pddi*.cpp`) is normal in-scope work.

**Done when:** 100% of the non-SDK code and data (game, Radical libraries, Pure3D, Scrooby) is matched, and the build is SHA-1-identical with only the SDK/MSL C/TRK/runtime range, the third-party FreeType/libpng/zlib range (and NONMATCHING functions in GameCube-only backend units) left as asm.

### Phase 4: Port track (starts after the decomp is finished)
The matching decomp (Phases 1–3, everything except the out-of-scope SDK range) is finished before port work begins. Until then, only research that doesn't change the decomp happens (for example, cataloguing button-prompt textures for R2).

The decompiled C/C++ is compiled for a new target. Only the platform layer is replaced.

| GameCube subsystem | PC (dev target) | Vita |
|---|---|---|
| GX / VI | OpenGL 3 / SDL2 window | native libgxm (no vitaGL); the PDDI backend sits on a thin render API with GL and GXM implementations |
| GX textures (CMPR/I4/I8/RGB5A3…) | decode, or upload DXT1 directly | DXT1 native on GXM; other formats decoded at load |
| DVD (`dvdfs.c`) | filesystem over extracted files | `ux0:data/roadrage/` |
| PAD / SI | SDL gamecontroller | `sceCtrl` (+ `sceTouch` rear zones), through the shared R2 mapping table |
| Button-prompt textures and text | override table (R2) | same table, PlayStation glyphs |
| Disc / data install | converter: ISO/GCM/RVZ/CISO → data folder (R1) | same converter on PC, or on-device import from `ux0:` |
| AI / DSP / AX (DSP ADPCM) | software ADPCM decode → SDL audio | `sceAudioOut` |
| CARD | save files | `ux0:data` saves |
| ARAM (AR/ARQ) | plain heap | plain heap |
| HVQM4 `.h4m` movies | open-source HVQM4 decoder | same, or skip/transcode |
| OS threads/alarms | std::thread / SDL | `sceKernel*` |

Port-specific work:
- **Byte order.** Code that reads big-endian structures needs `swap` helpers. They're centralised in the file and Pure3D loaders.
- **Pointer size.** The PC build runs as 32-bit, or audits pointer-sized fields. The Vita is 32-bit ARM, which matches the GameCube.
- **Performance.** The Vita's Cortex-A9 (4 cores, 444 MHz) against a 486 MHz Gekko should be fine natively. The GXM renderer (shader permutations for the GameCube TEV states, .gxp shader binaries) is the main risk, so profile early.
- **Milestones:**
  1. The front end boots on PC.
  2. The first level is drivable on PC.
  3. It boots on Vita.
  4. It's playable at a stable frame rate on Vita.
  5. Vita features: rear-touch/camera options, packaged as a VPK.

## 4. Milestones and rough effort

| # | Milestone | Rough effort |
|---|---|---|
| M0 | Repo builds a SHA-1-matching DOL from asm | 2–4 weeks |
| M1 | All classes and vtables named; SDK/runtime symbols applied | +1–2 months |
| M2 | radcore matched (SDK/MSL/TRK out of scope) | +2–4 months |
| M3 | Pure3D and loaders matched; asset viewer works on PC | +3–6 months |
| M4 | PC port boots to the front end | after M5 |
| M5 | Game code ~100% matched | 1–2+ years for a small team |
| M6 | Vita port playable | after M4 |

Order: the full decomp (M0–M5) first, then the port (M4, M6). These are guesses based on similar GameCube projects of 8–10k functions (dtk found 10,584). AI-assisted matching can speed up the routine functions, but tricky register-allocation and scheduling matches stay slow.

## 5. Risks

- **Compiler and flags mismatch.** The wrong CodeWarrior build makes matching impossible. Confirm it in Phase 1 before any bulk work.
- **Mixed compiler versions per library.** Handle these with per-TU flags in `configure.py`.
- **Template and inline ordering in C++.** CodeWarrior's weak-function and inline placement makes TU splits tricky. Expect to revisit `splits.txt`.
- **Legal hygiene.** Never commit DOL, XBE, ELF or asset bytes, extracted strings tables or SDK headers that aren't redistributable. Note where every piece of reused open-source code came from.
- **Port asset formats.** If GameCube Pure3D data is platform-specific (swizzled textures, big-endian chunks), the loaders need conversion paths. Check this early with an `.rcf`/`.p3d` extractor.

## 6. Immediate next actions

1. `git init`, add `.gitignore`, and move `PLAN.md` and `tools/` into the first commit.
2. Extract the GameCube disc into `orig/GSPP69/` using `tools/rvz.py`.
3. Download decomp-toolkit, objdiff and the CodeWarrior GC compiler pack. Set up the dtk template.
4. Run dtk analysis and report: function count, library boundaries and a first guess at the compiler.
5. Write `tools/rcf.py` to list and extract `.rcf` archives, and check Pure3D chunk byte order on GameCube.
6. Using `rcf.py`, catalogue every button-prompt texture (names, sizes, formats) and every controller-related text string in all five languages. That becomes the R2 override list.
7. Record the SHA-1 of the user's `GSPP69` dump in the installer's known-good hash list (R1).
