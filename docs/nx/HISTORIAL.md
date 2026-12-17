# History of changes (R7 → R28)

Each version as committed (the full detail is in each commit and in leeme/).

- **R7 reproducido (exefs SHA-256 e4c67f34, idéntico al original)**
- **R8: anillo de texturas de película, liberación al terminar, audio en núcleo 2 (4 bloques)**
- **R8: crash.log (manejador AArch32), trazas de voces AX y del arranque del audio de película**
- **R9: port_split2 con semáforos; el LEvent autoclear de libnx32 no se borra si ya estaba señalado (crash.log R8: IntraPixPart en núcleo 1)**
- **R10: iluminación GX por vértice de COLOR0/ALPHA0 en deko3d (normal + bloque de luces), como el backend de Vita**
- **R10: niebla lineal GX en deko3d (como Vita)**
- **R11: texturas con mipmaps (nivel base, registrado); estados GX no soportados se omiten y se registran en vez de cerrar**
- **R12: 16 MB por banco y bloque de luces compartido para dibujos sin iluminación; boot.log en anillo con hilo escritor; crash.log incluye el registro pendiente; menos trazas AX**
- **R12: draw.c registra con referencias débiles (los programas triangle/checker no enlazan platform.c)**
- **R13: cScaledVolume::Test con el orden de tCamera::WorldSphereVisible en ARM (crash.log R12: IA de Burns, radio 10.0 usado como puntero)**
- **R14: tiempos de GPU por fotograma, texturas en mosaico con mipmaps (PORT_TILED), env.txt, modos de cinemática, botones y textos de Switch**
- **R14: deps_git.sh (respaldo de deps.sh por etiquetas git) y env.txt de ejemplo**
- **R15: callbacks del secuenciador de la GUI con el orden real (elapsed, duration, progress) en ARM: la foto del destino se desliza y se oculta**
- **R16: gfx_texture_upload sube la altura del nivel (cierre de R15 al cargar la pista); bloques intermedios liberados en cada subida, máximo 256 pendientes**
- **R17: texturas en mosaico desactivadas por defecto (PORT_TILED=1 para probarlas)**
- **R18: lista de programas TEV usados en el log; PORT_GPUTEST=flat/tex para medir el coste del shader**
- **R19: programas TEV especializados (4 formas medidas en consola), distancia de dibujado 1.4/1.25 por defecto en Switch**
- **R20: audio 4 x 5 ms (20 ms) por defecto, PORT_AUDIO_MS/BLOCKS; Joy-Con individuales en horizontal**
- **R21: menús en 16:9 (ampliar): vistas 3D ensanchadas, 2D centrado, fondos a pantalla completa (PORT_MENU_FILL zoom/stretch/4:3)**
- **R22: mandos configurados al arrancar (Joy-Con horizontales), sin mensaje de mando en el arranque (cierre de R20)**
- **R23: PORT_UNLOCK_ALL=1 (todo desbloqueado para pruebas, sin tocar la partida guardada)**
- **R24: Joy-Con horizontales tras activar Npad (se desconectaban), fondos 3D 4:3 de menús ampliados, cinemáticas recortadas a 16:9 por defecto**
- **R25: Joy-Con sueltos admitidos (NpadStandard), vibración de un Joy-Con, imágenes de menú en piezas ensanchadas (PORT_MENU_TILES), registro [R25 menu]**
- **R26: stick de un Joy-Con en horizontal girado (PORT_JOYCON_STICK), stick como cruceta en los menús**
- **R27: PORT_LANGUAGE (español y demás idiomas PAL), registro de menú apagado (causaba tirones), fondo de menú a pantalla completa con menos deformación**
- **R28: stick de Joy-Con como cruceta en menús con pulsación única y repetición (0,45 s / 0,18 s)**

## Key findings
- **R15→R16:** the crash on entering the race came from uploading every mip level with the height of the base level.
- **R16→R17:** tiled textures hung on "Loading"; they were turned off by default (cause still not found).
- **R18 (A/B/C test on console):** the generic TEV shader (interpreter) took 85%+ of the GPU
  (30–45 ms per frame). With flat test shaders, 2–4 ms. Logs in `logs/consola-R18-*.log`.
- **R19:** TEV shaders specialised at build time from the 4 shapes measured on console →
  races at 57–60 FPS, GPU 3.5–7 ms, identical image (`logs/consola-R19-boot.log`).
- **R20→R22:** the crash with sideways Joy-Cons came from the "connect a controller" message before the fonts loaded.
- **R24→R25:** single Joy-Cons rejoined because the supported style set was
  `NpadFullCtrl` (with no JoyLeft/JoyRight); fixed with `NpadStandard`.
- **R25→R27:** the menu stutter was caused by our own diagnostic log writing to the microSD every frame.
- **R27:** the PAL disc already has Spanish; the original game only chose DE/FR from the GameCube setting.
