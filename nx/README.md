**Primera compilación del juego** · [ExeFS ARM32, instalación experimental y pruebas](EXEFS.md). Las notas anteriores son históricas.

**Avance ARM32** · [Bibliotecas, ABI y enlace estricto](ARM32.md)

**Integración más reciente** · [Servicios ARM32, datos PAL y enlace](ENLACE.md)

**Revisión actual** · Consultar [Fotogramas dinámicos](FOTOGRAMAS.md) para el estado de checker y los resultados vigentes.

# RoadRage-NX · prueba técnica AArch32

Los dos programas independientes son triangle y checker. Ninguno incluye el juego completo. El código aportado se conserva sin cambios fuera de nx/. Uso no comercial según LICENSE en la raíz. La base de presentación y los dos GLSL proceden de switchbrew/switch-examples, graphics/deko3d/deko_basic, revisión 669786898205b7beb25ff1731e72982e6d0397d3, dominio público. Avisos de bibliotecas en licenses/. refs.lock recoge las nueve referencias.

## Construir

En Linux x86-64 con Docker, Git, curl, patch, binutils y Python 3, desde la raíz del ZIP extraído y con espacio libre suficiente para Docker (preferir overlay2):

    export REFS="$(mktemp -d)"
    bash nx/fetch.sh
    bash nx/run 'bash nx/sdk.sh && bash nx/game.sh'
    python3 nx/verify.py

Para reconstruir sin restos utilizar un árbol limpio. La imagen de vita2hos se fija por digest. La máquina de pruebas agotó espacio con el controlador vfs y se usó una imagen local compactada de las capas verificadas de esa distribución, sin cachés, manuales ni locales. Las fases se ejecutaron por separado. El flujo combinado desde cero no se ha repetido. La compilación escribe en REFS y nx/out. Los .log de obj conservan los avisos de GCC. stock.log y diag.log son diagnósticos del enlace preliminar fallido. El enlace final en sdk.log conserva -z text. No se distribuye el ELF de diagnóstico.

## Datos PAL

    python3 nx/pal.py /ruta/copia.zip

Admite una ISO/GCM o main.dol directamente o dentro de ZIP. Para RVZ extraer sys/main.dol con Dolphin. Comprueba el ID de la imagen y el SHA-1 de config/GSPP69/config.yml antes de guardar orig/GSPP69/sys/main.dol y generar nx/out/local/gx_tables.c. No redistribuir los datos generados. La prueba sintética sólo valida lectura y rechazo de hash. La resolución de símbolos del juego requiere además los objetos de referencia de GameCube para port/tools/gcrefs.py y linkmap.py.

## Carga experimental

triangle.nsp es un contenedor PFS0 de ExeFS con main y main.npdm, no un título instalable. No copiarlo como NRO al Homebrew Menu. Sin verificar en hardware. Para probar con Atmosphère y un forwarder propio dedicado, reconstruir con el ID de ese forwarder sustituyendo el marcador:

    bash nx/run 'PROGRAM_ID=0xTU_ID_DE_16_DIGITOS bash nx/sdk.sh'

Conservar cualquier override anterior. Copiar nx/out/triangle.nsp como sd:/atmosphere/contents/<ID de 16 dígitos>/exefs.nsp sólo en el forwarder dedicado. Iniciar el forwarder. Se espera un triángulo RGB, con salida mediante +. Retirar el override y restaurar el anterior para revertir. El ID de ejemplo del paquete incluido no se ha validado para tu consola. No se ha comprobado que los servicios, permisos y firmware permitan el arranque. La prueba no necesita datos del juego.

## Evidencia y límites

- devkitARM 16.1, ARMv8-A, softfp, NEON, TLS local-exec, enums cortos, punteros de 4 bytes. DkImageLayoutMaker ocupa 36 bytes frente a 40 con enums largos. Se usó Makefile.32, libnx32 y switch32.specs. pic.sh recompila módulos de newlib y libsysbase en PIC para evitar escrituras sobre código. verify.py comprueba las reubicaciones restantes. pack.py comprueba el contenido y las marcas de los dos ficheros empaquetados.
- 238 unidades game, 90 Pure3D, 74 Radcore, 33 Scrooby y 4 PDDI. Se respetan las exclusiones originales. Se registraron 874 avisos en estas unidades y 8 de deko3d. El archivo estático admite referencias pendientes. La compilación no prueba la ABI de todas las clases ni la ejecución.
- Siguiendo HowToDeko3d.md de LM-NX se aislaron shaders y presentación. shaders.sh serializa UAM, usa SHA-256 del compilador, etapa y fuente, comprueba la integridad al reutilizar DKSH y los integra en el ejecutable. Dos compilaciones y dos aciertos en uam.log. La caché es del host. Falta traducir los generadores del juego.
- Se reutilizan listas de comandos, dos imágenes con compresión de hardware y una cola gráfica. La espera de cola vacía se reserva al cierre. La resolución se elige al inicio según el modo, 1280×720 o 1920×1080. No se ha medido rendimiento ni probado cambios de modo. La compilación en paralelo no implica ejecución multicore del juego.
- Pendientes de hardware la inicialización y el triángulo. Pendientes de integración gfx.h, texturas y descriptores, menú, selección, carrera, controles del juego, audio, HVQM4, streaming, guardado y diagnóstico CPU/GPU. Sin cifras verificadas de FPS o consumo. Ningún resultado de esta prueba acredita 60 FPS.

## Actualización PAL

Desde la raíz, tras construir librr.a y el SDK, ejecutar con el mismo REFS:

    python3 nx/pal.py /ruta/main.dol
    bash nx/run 'bash nx/gx.sh'
    bash nx/test_gx.sh

Se requiere GCC en Linux para el test de host. Los datos del disco y librr-pal.a quedan en el equipo del usuario y se excluyen del ZIP. El archivo nx/out/local/librr-pal.a agrega las nueve tablas y gx_output.o. El enlace parcial de los seis consumidores resolvió 18 referencias a tablas. Sus 297 símbolos externos restantes no representan un recuento de errores del enlace completo. Se verificaron los 1098 valores contra los segmentos originales tras invertir el orden de bytes por elemento.

nx_output traduce GfxState para mezcla, profundidad, máscara de escritura y stencil. La lógica GX de tipo 2 devuelve NX_LOGIC_UNSUPPORTED explícitamente. El test de host cubre siete configuraciones de mezcla por ocho comparaciones PAL, una prueba de stencil y errores. nx_bind_output se enlazó parcialmente con deko3d para comprobar las llamadas dkCmdBuf. La siguiente fase incorpora esta traducción a gfx_draw. El archivo triangle.nsp sigue siendo sólo la prueba anterior.
