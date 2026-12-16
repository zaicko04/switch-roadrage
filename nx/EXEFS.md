# RoadRage-NX · primera compilación experimental del juego

Se generó un ExeFS ARM32 con el motor, deko3d y tablas derivadas del DOL PAL aportado. Uso privado de desarrollo. El disco y el DOL completo quedan fuera del paquete. Conservar LICENSE y los avisos de nx/licenses. No se ha probado en Switch ni se ha validado la compatibilidad del firmware.

## Carga experimental

1. Extraer la carpeta files completa del disco GameCube **GSPP69** propio mediante Dolphin. Conservar subdirectorios y nombres. Copiar su contenido en sd:/switch/RoadRage-NX/GSPP69/files/. El archivo always.rcf debe quedar directamente dentro de files, tener 161792 bytes y CRC32 2D18FE93. La versión estadounidense tiene otro identificador.
2. El archivo nx/out/RoadRage-NX.nsp es un PFS0 de ExeFS para un lanzador de desarrollo dedicado compatible con aplicaciones ARM32. No instalarlo con un gestor de títulos ni abrirlo en hbmenu. El ID 0100F12345678000 es un ejemplo sin validar. Sin un lanzador dedicado, detenerse aquí. No sustituir un título del sistema.
3. Para adaptar el paquete a un lanzador propio, ejecutar la secuencia de construcción con su identificador. Si ya se dispone del SDK y del NSO, basta con ejecutar desde la raíz el siguiente comando sustituyendo el ID de ejemplo.

       bash nx/run 'export PATH="$DEVKITARM/bin:$PATH"; PROBE=RoadRage-NX PROGRAM_ID=0x0100F12345678000 python3 nx/pack.py'

4. Respaldar cualquier override y guardado previo. Solo para ese lanzador, copiar el ExeFS reconstruido a sd:/atmosphere/contents/<ID de 16 dígitos>/exefs.nsp. Probar primero triangle y checker reconstruidos para el mismo ID según README.md. Después lanzar la compilación del juego. Para revertir, retirar el override y restaurar la copia anterior.
5. Si entra en main y puede escribir en la SD, se crea sd:/switch/RoadRage-NX/boot.log. Copiarlo antes del siguiente intento, que lo reemplaza. Si no aparece, registrar el error de Atmosphère, ID, firmware y versión exacta de Atmosphère. El directorio save queda separado de files.

## Reconstrucción desde la raíz

Linux x86-64 con Docker, Python 3.10+, GNU binutils, Git, curl y patch. Se usó la imagen compactada indicada en README.md. Se probaron las etapas por separado. No se repitió todo desde cero en otro equipo.

    export REFS="$(mktemp -d)"
    bash nx/fetch.sh
    bash nx/deps.sh
    python3 nx/pal.py /ruta/main.dol
    bash nx/run 'bash nx/sdk.sh && bash nx/game.sh && bash nx/gx.sh && bash nx/abi.sh && bash nx/codecs.sh && bash nx/services.sh'
    python3 nx/resolve.py
    bash nx/run 'bash nx/link.sh'
    python3 nx/check_link.py
    bash nx/run 'PROGRAM_ID=0x0100F12345678000 bash nx/package_game.sh' >nx/out/game-link.log 2>&1
    python3 nx/audit.py nx/out/RoadRage-NX.elf
    python3 nx/verify_game.py
    python3 nx/verify.py
    bash nx/test_services.sh && bash nx/test_mesh.sh && bash nx/test_gx.sh

## Evidencia y riesgos

- El enlace estricto produjo ELF32 ARM sin símbolos indefinidos. Se verificaron 18494 reubicaciones relativas en memoria escribible y 677 correspondencias de direcciones. El informe check-link.log corresponde al objeto parcial previo al enlace final. El log de ld vacío es normal en caso de éxito. Consultar audit.log, package-game.log y regression.log en nx/out.
- abi.sh compila copias temporales conservando los originales. La llamada PAL 80086650 transmite un UID de animación de 64 bits. Se conserva el slot nulo de tSequencerLoader en 80255278 + 14 hexadecimal. verify_game.py comprueba que siga nulo sin reubicación en ARM. No hay implementación para llamar a ese slot.
- views.tsv y slots.py relacionan nombres provisionales y entradas virtuales con direcciones PAL. Se requieren pruebas de ejecución para verificar los tipos reales. Riesgos concretos incluyen la cadena de caracteres que Pure2D entrega como puntero de 16 bits, el propietario del vehículo recibido en un parámetro entero y las firmas provisionales de llamadas virtuales. Persisten advertencias de GCC sobre declaraciones MSL en abi.log.
- La inicialización añade registros de arranque y permisos de SD y audout:u. Se recompiló freopen con PIC tras el error documentado en freopen-first.log. No se midieron FPS ni tiempos GPU. Quedan pendientes arranque, triángulo y texturas en consola, menú, selección de escenario, carrera, audio, HVQM4 y guardado real. No hay prueba de 60 FPS ni de estabilidad.
