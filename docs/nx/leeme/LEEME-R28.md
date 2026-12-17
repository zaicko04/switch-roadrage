# RoadRage-NX R28 (PAL)

Not yet tested on console. Compiles and passes audit, verify_game, verify, test_services, test_mesh and test_gx.

## R27 verified on console (user, boot.log in logs/)
Spanish (sfe*.rcf), single sideways Joy-Cons (style 0x10 right, 0x8 left), several locations including the last, 2-player split screen, 7.5 min with no crash, empty crash.log.

## Fix
Stick of a sideways Joy-Con in menus: R26 held the + pad down every frame the stick was pushed, so the menus ran past the choice. Now each push gives one press; held, it repeats after 0.45 s every 0.18 s, like holding the + pad. Hysteresis: pressed past half travel, released below a quarter. Races are unchanged.
