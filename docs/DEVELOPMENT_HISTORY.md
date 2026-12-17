# RoadRage-NX · Historia del port nativo para Nintendo Switch

Este documento reúne la historia completa de RoadRage-NX en [switch-roadrage](https://github.com/zaicko04/switch-roadrage).

- **Parte I (secciones 1–11): R1–R7**, escrita al cerrar la etapa con ChatGPT/Codex. Se conserva tal cual; sus limitaciones describen el estado al terminar R7.
- **Parte II (sección 12): R8–R28**, la continuación con Claude, con la evidencia de cada paso (registros de la consola del probador).

El detalle de cada cambio está en [CHANGELOG.md](../CHANGELOG.md) y en los commits de la rama `roadrage-nx`. La revisión técnica de R5 está en [history/Comparacion-R5.md](history/Comparacion-R5.md).

# Parte I · R1–R7 (ChatGPT/Codex)

## 1. Objetivos originales

Adaptar The Simpsons Road Rage de GameCube PAL GSPP69 a Horizon OS con ejecución ARM32 nativa, sin emulación ni recompilación dinámica. Conservar la decompilación, sustituir GXM por deko3d y mantener Pure3D, Radcore, Scrooby y PDDI. Se buscaban 60 FPS a 720p portátil y 1080p dock sin overclock obligatorio, compilación reproducible en Docker, caché persistente de shaders, precompilación, procesamiento multicore y diagnóstico CPU/GPU. Estos objetivos no se habían validado en su totalidad al terminar R7.

## 2. Base y referencias técnicas

El punto de partida fue [vita-roadrage de elmnt22](https://github.com/elmnt22/vita-roadrage). La lista recoge las referencias solicitadas y su área de interés. No acredita una revisión completa ni la incorporación de código de cada proyecto.

| Proyecto | Área |
|---|---|
| [SwitchWaker](https://github.com/centollOS/SwitchWaker) | Arquitectura de ports nativos |
| [LM-NX](https://github.com/StevensND/lm-nx) | deko3d y HowToDeko3d.md |
| [MKDD-NX](https://github.com/digdat0/mkdd-nx) | Motores de GameCube |
| [MP2-NX](https://github.com/FurryLilManChild/MP2-nx) | Adaptación gráfica y de plataforma |
| [Aurora](https://github.com/encounter/aurora) | Traducción de GX |
| [libnx32](https://github.com/aks796/libnx32) | Servicios de Horizon en ARM32 |
| [deko3d](https://github.com/vita2hos/deko3d) | GPU y ARM32 |
| [vita2hos](https://github.com/xerpi/vita2hos) | Compatibilidad ARM32 |
| [Xenosphere](https://github.com/aks796/xenosphere) | Ejecución ARM32 |

## 3. Arquitectura y ABI

GameCube emplea PowerPC de 32 bits y Vita también usa punteros de 32 bits. AArch32 reduce los cambios en clases C++, tablas virtuales, asignadores y conversiones entre enteros y punteros. Sigue siendo necesario comprobar alineación, convenciones de llamada y orden de bytes de datos PAL.

Se utilizó devkitARM para Cortex-A57, ABI softfp, NEON y libnx32 en Docker. Opciones presentes en la compilación del motor en R7, con variaciones por unidad:

~~~sh
-march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp
-mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec
-fsigned-char -fno-strict-aliasing
~~~

## 4. Organización del motor

~~~text
Lógica de juego
├── Pure3D, Radcore, Scrooby y RadScript
├── PDDI → backend Switch
│   ├── deko3d y shaders DKSH
│   └── memoria GPU, texturas y comandos
└── Plataforma
    ├── libnx32, HID, archivos, hilos y guardado
    └── AX, AudioOut, VI y HVQM4
~~~

Las adaptaciones se concentran en nx/. Los scripts abi.sh y trace_movie.py generan copias de unidades concretas para preservar los originales. Los scripts y pruebas locales documentan el estado histórico de cada componente.

## 5. Evolución por pruebas

### R1 · Preparación ARM32

Se prepararon Docker, devkitARM, libnx32, la validación ELF32 y los permisos NPDM para cargar ExeFS mediante Atmosphère. R1 designa esta etapa retrospectivamente. El primer paquete de triángulo conservado carece de número de revisión.

### R2 · Triángulo de colores

Se inicializaron el dispositivo deko3d, la cola, los comandos, los framebuffers, la cadena de presentación y los shaders de vértices y fragmentos. El probador confirmó el triángulo en una Switch OLED.

### R3 · Textura en movimiento

Se añadieron descriptores de imagen, samplers, coordenadas UV y actualizaciones de posición. El probador confirmó el movimiento del tablero azul y amarillo en la consola.

### R4 · Integración del motor

Se compilaron las unidades del juego, se resolvieron símbolos y se conectaron Pure3D, PDDI, los servicios y los datos PAL. El primer bloqueo documentado del intérprete fue:

~~~text
script object 'named': no factory for type 'create'
~~~

### R5 · RadScript y primeras pantallas

Se corrigió el reconocimiento de ocho palabras clave compartidas. El registro mostró CGuiSystem, LoadManager, CGameControllerSystem, GCNManager y BootCheck. Se abrieron always.rcf, sound/music/music.rcf, sound/dialog/english/dialog.rcf, typ/tibld.typ y art/gui/efe1.rcf a efe3.rcf. Se prepararon cientos de texturas. Durante el paso a vídeo apareció:

~~~text
R5 radScript: 8 keywords verified
NX failed at 33: current<0 && g_renderQueue
~~~

### R6 · Coordinación entre PDDI y VI

PDDI adquiría el siguiente framebuffer tras presentar. VI intentaba adquirir otro mientras el anterior seguía abierto. Se pasó a detectar y reutilizar el destino activo, finalizar trabajos pendientes, presentar y restaurar el estado esperado por PDDI. La prueba local cubrió 240 fotogramas intercalados. En consola se registró:

~~~text
[R6] VI XFB 640x528 frame=0 reuse=1
[R6] VI first present complete, PDDI resumed=1
[dvd] DVDOpen /movies/pal/radlogo.h4m took 11.0 ms
~~~

El primer XFB correspondía a la limpieza de pantalla. El juego aún se cerraba y no se escuchaba sonido.

### R7 · Diagnóstico de HVQM4 y audio

Se instrumentaron la lectura H4M, dimensiones, asignaciones, muestreo y registros de audio y vídeo. La salida utilizaba tres búferes estéreo PCM de 10 ms y remuestreo de AX de 32 a 48 kHz. La pista de la película tenía 44,1 kHz. Extractos del registro de la consola:

~~~text
[R7] audout started stereo 48000
[R7] AX queued=600 peak=0
[R7] movie read offset=0 bytes=409600
[R7] H4M 640x528 video=103 audio=103 channels=2 Hz=44100 max=8508/1772
[R7] audio ring=176400 decode=7088
[R7] HVQM4 initialized sampling 2x2
[R7] record type=0 format=1 size=1772 frame=1764
[R7] audio decode begin 0
[R7] audio decode returned
[R7] record type=1 format=16 size=3208 frame=0
[R7] video decode begin 0
[R7] video decode returned
[R7] record type=0 format=2 size=1768 frame=1764
~~~

Los 600 bloques registrados antes de la película contenían silencio. Las primeras llamadas de decodificación retornaron. Quedaba por comprobar el contenido generado y su reproducción. La última línea identifica el segundo registro de audio, sin determinar la causa del cierre.

## 6. Backend gráfico

La ruta de Switch se basó en deko3d y shaders GLSL compilados con UAM a DKSH. Se trabajó sobre memoria GPU, destinos de renderizado, vértices, índices, texturas, descriptores, profundidad, mezcla alfa, culling, stencil, estados GX y operaciones TEV. También se prepararon conversiones YUV420 y YUY2, presentación XFB, sincronización PDDI/VI y precarga de recursos. La cobertura de pruebas de CPU no garantiza el funcionamiento de todos los materiales en GPU. La auditoría R5 documentó límites de mipmaps, niebla, canales y memoria.

## 7. Datos del usuario

Edición europea de GameCube GSPP69. La primera película H4M examinada usaba 640 × 528. Estructura de la microSD durante las pruebas:

~~~text
sdmc:/switch/RoadRage-NX/
├── boot.log
├── save/
└── GSPP69/files/
    ├── art/
    ├── movies/
    ├── sound/
    ├── typ/
    ├── always.rcf
    ├── icon.tpl
    ├── loading.rcf
    ├── nis.rcf
    ├── opening.bnr
    └── stechno.rcf
~~~

Cada usuario debe extraer los recursos de su copia del juego.

## 8. Carga de las pruebas históricas

El forwarder HBmenu dedicado de la consola de prueba se identificó mediante DBI. Atmosphère cargó el ExeFS ARM32 con su NPDM desde:

~~~text
sdmc:/atmosphere/contents/017DF99724620000/exefs.nsp
~~~

El identificador depende del forwarder. Este archivo de sustitución no se instala con DBI. En las pruebas se respaldó el contenido anterior y se utilizó un solo ExeFS a la vez. Para revertirlo se retira la sustitución y se restaura el respaldo con la consola apagada.

## 9. Hardware de prueba

Nintendo Switch OLED, Tegra X1+, sysMMC, firmware 23.5.0 y Atmosphère 1.12.3 según los datos aportados por el probador. Lanzamiento desde HBmenu, ARM32, deko3d, PAL GSPP69.

## 10. Rendimiento observado en R7

| Tiempo acumulado (s) | FPS de arranque |
|---:|---:|
| 1,0 | 39,7 |
| 2,0 | 59,9 |
| 3,0 | 56,7 |
| 4,0 | 60,6 |
| 5,0 | 60,1 |
| 6,1 | 60,1 |

La muestra cubre el arranque y la precarga. No permite estimar el rendimiento de una carrera ni medir el tiempo de GPU.

## 11. Estado al terminar R7

| Hito | Evidencia |
|---|---|
| ELF32 y empaquetado | Comprobaciones locales |
| Ejecución ARM32, deko3d, triángulo y textura animada | Observación en consola |
| Datos PAL, RadScript, componentes GUI y precarga | Registro de consola |
| Primera presentación VI y apertura de H4M | Registro de consola |
| Inicialización HVQM4 y retorno inicial de audio y vídeo | Registro de consola |
| AudioOut iniciado y bloques enviados | Registro de consola, silencio observado |
| Guardado PAL | Prueba local de 8192 bytes, pendiente en consola |
| Sonido audible y películas completas | Pendientes en R7 |
| Menú interactivo, selección y carrera completa | Pendientes en R7 |
| 60 FPS en carrera a ambas resoluciones | Pendiente en R7 |

# Parte II · R8–R28 (Claude)

## 12. Continuación desde R7

Claude partió del paquete R7 recuperado de Codex. Antes de cambiar nada se reprodujo R7 bit a bit (ExeFS SHA-256 `e4c67f34…`, idéntico al original), se guardó un respaldo completo y se mantuvieron los requisitos: ARM32, deko3d y libnx32, sin emulación ni stubs silenciosos. Todas las versiones pasaron, antes de entregarse, la compilación completa y `audit.py`, `verify_game.py`, `verify.py`, `test_services`, `test_mesh` y `test_gx`. Nada se dio por verificado sin la prueba del probador en su Switch OLED (firmware 23.5.0, Atmosphère 1.12.3).

Orden de compilación histórico de R7 (contenedor `r7`, dependencias en `/refs`):

~~~sh
docker exec r7 bash -lc 'bash nx/build.sh && bash nx/gx.sh && bash nx/abi.sh && bash nx/services.sh'
python3 nx/resolve.py
docker exec r7 bash -lc 'bash nx/link.sh && PROGRAM_ID=0x017DF99724620000 bash nx/package_game.sh'
python3 nx/check_link.py && python3 nx/verify_game.py && python3 nx/audit_r5.py && python3 nx/test_script.py
bash nx/test_services.sh && bash nx/test_mesh.sh && bash nx/test_gx.sh && python3 nx/verify.py
~~~

### 12.1 · R8–R13: del silencio a la partida completa

| Versión | Problema observado en consola | Cambio |
|---|---|---|
| R8 | Sin sonido; cierre tras las dos primeras películas | Anillo de texturas de película y liberación al terminar; audio en el núcleo 2; `crash.log` con manejador AArch32 |
| R9 | `crash.log`: fallo en el núcleo 1 (IntraPixPart) | `port_split2` con semáforos: el LEvent autoclear de libnx32 no se borra si ya estaba señalado |
| R10 | Cierre al entrar a la carrera | Iluminación GX por vértice (COLOR0/ALPHA0) y niebla lineal en deko3d, como el backend de Vita |
| R11 | Estados GX no soportados abortaban | Se omiten y registran; texturas con mipmaps usan el nivel base |
| R12 | Cortes al acumular datos de dibujo | 16 MB por banco, bloque de luces compartido, `boot.log` en anillo con hilo escritor |
| R13 | `crash.log`: IA de Burns usaba un radio (10.0) como puntero | Orden de argumentos ABI softfp de `cScaledVolume::Test` |

Resultado R13 en consola: **partida completa jugable**, guardado y desbloqueo de un vehículo.

### 12.2 · R14–R17: plataforma Switch y estabilidad

- **R14:** tiempos de GPU por fotograma en el log, `env.txt`, modos de cinemática, botones y textos de Switch.
- **R15:** el secuenciador de la GUI recibía sus argumentos en otro orden en ARM: la foto del destino quedaba fija.
- **R16:** el cierre al cargar la pista venía de subir cada nivel de mip con la altura del nivel base.
- **R17:** las texturas en mosaico se quedaban en "Loading" sin `crash.log`; se desactivaron por defecto (`PORT_TILED=1`). Causa sin encontrar.

### 12.3 · R18–R19: 60 FPS

R12–R17 corrían a 20–30 FPS en carrera. R18 midió en consola tres variantes del mismo recorrido:

| Prueba | Shader de fragmentos | GPU por imagen | FPS |
|---|---|---:|---:|
| A | Intérprete TEV genérico | 30–45 ms | 20–30 |
| B | Color plano | 2–3 ms | 60 |
| C | Solo textura | 3–4,5 ms | 60 |

El intérprete TEV ocupaba más del 85 % del tiempo de GPU. **R19** genera al compilar un programa de fragmentos por cada forma TEV medida en consola (4 formas), con el intérprete como respaldo. Resultado en consola: carrera a **57–60 FPS**, GPU 3,5–7 ms, CPU 7–14 ms, 0 dibujos interpretados, imagen idéntica según el probador. La distancia de dibujado de Vita (1,4 / 1,25) pasó a ser la predeterminada.

### 12.4 · R20–R28: audio, mandos, 16:9 e idioma

| Versión | Cambio | Evidencia |
|---|---|---|
| R20 | Audio 4 × 5 ms (20 ms en cola, antes 40) | El probador dejó de notar retraso |
| R21 | Menús 16:9: 3D ensanchado (Hor+), 2D centrado, fondos a pantalla completa | Fotos del probador |
| R22 | Mandos configurados al arrancar; el mensaje "conecta un mando" se cerraba antes de cargar fuentes | `crash.log` R20 |
| R23 | `PORT_UNLOCK_ALL=1` sin tocar la partida | Desbloqueo visto en consola |
| R24 | Tipo de sujeción horizontal después de activar Npad; fondos 3D 4:3 ampliados; cinemáticas recortadas a 16:9 | Cinemáticas a pantalla completa en consola |
| R25 | Joy-Con sueltos: el juego declaraba `NpadFullCtrl` (sin JoyLeft/JoyRight) y el sistema los volvía a unir; ahora `NpadStandard` | Log R27: estilos 0x8 y 0x10 |
| R26 | Stick de un Joy-Con girado; stick como cruceta en menús | Carrera con dirección correcta |
| R27 | `PORT_LANGUAGE=es`: el disco PAL ya trae menús y textos en español; el registro de diagnóstico de R25 causaba los tirones del menú | Log R27: `sfe1–3.rcf`, 2 jugadores, 7,5 min sin cierres |
| R28 | Stick en menús con pulsación única y repetición (0,45 s / 0,18 s) | Pendiente en consola |

### 12.5 · Estado al terminar R28

| Hito | Evidencia |
|---|---|
| Juego completo, todas las ubicaciones, guardado | Consola |
| 60 FPS en carrera a 720p portátil | Consola (R19, R27) |
| Audio sin retraso apreciable | Consola (R20) |
| Mando Pro, portátil, par de Joy-Con, Joy-Con sueltos, 2 jugadores | Consola (R27) |
| 16:9 en carreras, menú principal y cinemáticas | Consola |
| Español | Consola (R27) |
| 1080p en dock | Pendiente |
| Sesiones largas, modos Sunday Drive / Misiones / Head to Head | Pendiente |
| Caídas breves a 50–55 FPS en tramos pesados (CPU 17–20 ms) | Log R27 |

Detalle en [nx/ESTADO.md](nx/ESTADO.md), opciones en [nx/OPCIONES.md](nx/OPCIONES.md) y registros de consola en `nx/logs/`.

## 13. Créditos

- **zaicko04** dirigió el proyecto, coordinó el trabajo y realizó las pruebas en hardware.
- **elmnt22 y colaboradores** aportaron la decompilación y el port de Vita utilizados como base.
- **OpenAI ChatGPT / Codex** asistió en investigación, desarrollo inicial, integración y depuración hasta R7.
- **Anthropic Claude** asistió en la continuación desde R7 hasta R28 (estabilidad, rendimiento, mandos, 16:9, idioma y documentación).
- **devkitPro, aks796, los colaboradores de vita2hos y la comunidad homebrew de Switch** aportaron herramientas, bibliotecas y referencias técnicas.

## 14. Licencias y aviso legal

Required Notice: Copyright The Simpsons Road Rage decomp and Vita port contributors (https://github.com/elmnt22/vita-roadrage)

El proyecto base incluye PolyForm Noncommercial License 1.0.0. Conservar LICENSE, los avisos obligatorios y las licencias de terceros aplicables. Proyecto independiente sin afiliación con Nintendo, Electronic Arts, Radical Entertainment, Disney ni los titulares de The Simpsons. Excluir de la publicación ROM, main.dol, los paquetes ExeFS compilados (contienen datos derivados de main.dol), archivos comerciales de audio, vídeo y demás recursos sin permiso de redistribución.
