# RoadRage-NX R26 (PAL)

Not yet tested on console. Compiles and passes audit, verify_game, verify, test_services, test_mesh and test_gx.

## Fixes (single Joy-Con held sideways)
1. **Stick turned.** With R25, pushing left drove backwards and pushing right drove forwards. The stick reached the game as if the Joy-Con were held upright. R26 turns it a quarter turn: the left Joy-Con anticlockwise, the right Joy-Con clockwise. If it is still wrong, set `PORT_JOYCON_STICK=flip` (turns it the other way) or `PORT_JOYCON_STICK=0` (no turn) in env.txt.
2. **Moving in menus.** The menus use the + pad, which a sideways Joy-Con uses as A/B/X/Y. Outside races, the stick now also works as the + pad.

## Known issue
The main menu backdrop widened by R25 shows black lines and some distortion on the right side (photo in docs/). The [R25 menu] lines in boot.log show its pieces; R27 will fix it.
