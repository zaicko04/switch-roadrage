# RoadRage-NX R27 (PAL)

Includes R26 (stick of a sideways Joy-Con, moving in menus). Not yet tested on console; compiles and passes audit, verify_game, verify, test_services, test_mesh and test_gx.

## New
1. **Spanish.** `PORT_LANGUAGE=es` in env.txt. The PAL disc carries the menus (art/gui/s*.rcf) and the texts in English, German, French, Spanish and Italian; the game only picked German or French from the GameCube's language setting. Values: es, it, fr, de, en. Voices stay in English (the disc has English dialogue only).
2. **Menu stutter fixed.** It was the R25 diagnostic log: each frame with animation wrote several lines to the microSD (frames of 60-250 ms) until its 400-line limit. Now off; `PORT_MENULOG=1` turns it on.
3. **Main menu background.** It is one full-screen picture (R25 log: one draw 0..528). R21 only zoomed it when its viewport was exactly the frame; it was not, so it was stretched by 33%. Now it fills the width and grows in height by half as much, kept against the bottom: distortion 15% instead of 33%, the road strip and its prompts stay in place, only sky is cut at the top. `PORT_MENU_FILL=zoom-full` (same scale both ways, more cut top and bottom), `stretch` (R25) or `4:3`.
