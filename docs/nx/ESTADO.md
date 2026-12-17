# Status (R28, December 2026)

Test console: Switch OLED, firmware 23.5.0, Atmosphère 1.12.3.

## Verified on console
- Full game: races, saving, unlocks, every location including the last one.
- 60 FPS in handheld mode (720p) with the specialised TEV shaders (R19); 0 draws in the slow shader.
- Audio with 20 ms of queue (R20), no complaints about lag.
- Pro Controller, handheld mode, Joy-Con pair, and single sideways Joy-Cons (R25–R27: styles 0x8/0x10).
- 2 players in split screen with single Joy-Cons (R27).
- Spanish via `PORT_LANGUAGE=es` (R27): menus `sfe*.rcf` / `sig.rcf` from the PAL disc.
- Cinematics full screen (crop, R24), races in 16:9 Hor+, full-screen main menu (R25/R27).
- Unlock all via `PORT_UNLOCK_ALL=1` without touching the save (R23).
- Sessions of about 7.5 minutes with no crashes.

## Not yet verified on console
- R28 (stick as a single press in menus).
- Dock mode (1080p) and its performance.
- Sessions of an hour or more (memory leaks).
- Sunday Drive, Missions and Head to Head modes.
- Other menus in 16:9 (options, pause, results, loading).
- Switch models other than the OLED.

## Known limitations
- In heavy sections the CPU takes 17–20 ms per frame: short dips to 50–55 FPS.
- Tiled textures with mipmaps are off by default (they hung on "Loading" in R16; `PORT_TILED=1`).
- Voices only in English (the disc has English dialogue only); some error messages only exist in DE/FR/EN in the original code.
- The main menu background is enlarged with mild distortion (15%) to fill 16:9.
