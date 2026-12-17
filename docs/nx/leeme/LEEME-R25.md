# RoadRage-NX R25 (PAL)

Not yet tested on console. It compiles and passes audit, verify_game, verify, test_services, test_mesh and test_gx.

## Fixes
1. **Single Joy-Cons held sideways.** R20–R24 declared only the Pro Controller, handheld mode and the Joy-Con pair as supported (NpadFullCtrl). A single Joy-Con was not on that list, so on entering the game the system joined them back into one controller. R25 declares NpadStandard, which also includes the left and right Joy-Con alone, and keeps the horizontal hold type. Vibration of a single Joy-Con now uses its own device.
2. **Main menu backdrop (Burns building).** The picture is drawn in several side-by-side pieces, none of them full-width, so it stayed 4:3. R25 joins the pieces into one element. If that element spans the full 4:3 width, it is widened to 16:9 the same way as the bottom strip (horizontal stretch). With `PORT_MENU_TILES=0` in env.txt it stays 4:3.
3. **Diagnostics.** Lines `[R25 menu]` in boot.log: each new menu layout records its elements (position and size), and which ones were widened or zoomed. These lines allow the treatment to be adjusted screen by screen.

## What to test
- Joy-Cons separated sideways (SL+SR on each one in HOME > Controllers) for 1 and 2 players. In boot.log, the line `[R20] pad N style` should show 0x8 (left) or 0x10 (right).
- Main menu: photo and boot.log.
