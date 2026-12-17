# RoadRage-NX · The Simpsons Road Rage for Nintendo Switch

Native port of **The Simpsons Road Rage** (GameCube, PAL GSPP69) to **Nintendo Switch** with
Atmosphère. It is not emulation: the game code comes from the community decompilation (the
same base as the [PS Vita port](docs/README-vita-roadrage.md)) and is compiled for the
Switch's ARM CPU in 32-bit mode (AArch32), with **deko3d** graphics and **libnx32**.

> **No game data or compiled packages are included.** You need your own GameCube PAL disc.
> This project is not affiliated with Nintendo, Electronic Arts, Radical Entertainment,
> Fox Interactive, Disney or the owners of The Simpsons.

## Status (R28)
Tested on a Switch OLED (firmware 23.5.0, Atmosphère 1.12.3):
- Full game, every location, saving and unlocks.
- 60 FPS in races in handheld mode (720p).
- Pro Controller, handheld, Joy-Con pair, single sideways Joy-Cons and 2 players.
- 16:9 in races, the main menu and cinematics. Spanish via `PORT_LANGUAGE=es`.

Pending: dock mode (1080p), long sessions and some modes. Details in
[docs/nx/ESTADO.md](docs/nx/ESTADO.md).

## Documentation
| Document | Contents |
|---|---|
| [docs/DEVELOPMENT_HISTORY.md](docs/DEVELOPMENT_HISTORY.md) | Full history: [development up to R7](docs/DEVELOPMENT_HISTORY.md#parte-i--r1r7-chatgptcodex) (ChatGPT/Codex) and the continuation R8–R28 (Claude) |
| [CHANGELOG.md](CHANGELOG.md) | Changes version by version, R1–R28 |
| [docs/nx/ESTADO.md](docs/nx/ESTADO.md) | Verified, pending and known limitations |
| [docs/nx/INSTALACION.md](docs/nx/INSTALACION.md) | Installation, installable NSP and why it is not an .nro |
| [docs/nx/OPCIONES.md](docs/nx/OPCIONES.md) | Options in `env.txt` |
| [docs/nx/INFORME-RENDIMIENTO.md](docs/nx/INFORME-RENDIMIENTO.md) | Performance measurements |
| [docs/history/Comparacion-R5.md](docs/history/Comparacion-R5.md) | Technical review of R5 (Codex) |
| `nx/*.md` | Technical notes of the Switch layer (ARM32, ExeFS, linking, frames, tests) |
| [docs/README-vita-roadrage.md](docs/README-vita-roadrage.md) | README of the base project (PS Vita port) |

## Quick installation
1. Atmosphère on the console.
2. `atmosphere/contents/017DF99724620000/exefs.nsp` from the version package.
3. The files of your disc in `sd:/switch/RoadRage-NX/GSPP69/files/`.
4. Launch it from HBmenu. Options in `sd:/switch/RoadRage-NX/env.txt`.

## Building
Requires Docker and the `main.dol` from your own disc (not included). Steps in
[docs/nx/README.md](docs/nx/README.md).

## Distribution
Compiled packages (`exefs.nsp`, NSP) **are not published** in this repository or as releases:
they contain data derived from the original `main.dol`. Historical test packages are kept
private. Only source code and documentation are published.

## Credits
- **zaicko04**: led the project, coordinated the work and did all the hardware testing.
- **elmnt22 and contributors**: the decompilation of The Simpsons Road Rage and the PS Vita port this is based on.
- **OpenAI ChatGPT / Codex**: research, initial development, integration and debugging up to R7.
- **Anthropic Claude**: continuation from R8 to R28 and this documentation.
- **devkitPro, aks796 (libnx32), the vita2hos (deko3d) contributors and the Switch homebrew community**: tools, libraries and references.
- Technical references: SwitchWaker, LM-NX, MKDD-NX, MP2-NX, Aurora, Xenosphere.

## License
[PolyForm Noncommercial License 1.0.0](LICENSE), inherited from the base project.

Required Notice: Copyright The Simpsons Road Rage decomp and Vita port contributors (https://github.com/elmnt22/vita-roadrage)
