# RoadRage-NX — recuperación de código para continuar R7

**Estado: reconstrucción a partir de dos ZIP originales, no copia exacta del árbol de trabajo R7.**

- Base: RoadRage-NX-ARM32-experimental.zip (compilación anterior).
- Superposición: todos los 16 archivos de fuente/configuración del ZIP RoadRage-NX-R7-PAL.zip (12 reemplazados, 2 nuevos, 2 idénticos).
- Se recuperaron los cinco archivos solicitados. `resolve.py` es de R7; `save_views.cpp`, `statics.cpp`, `runtime.c` y `link.sh` provienen de la versión experimental anterior. El registro R7 menciona los tres primeros archivos compilados, pero no prueba que su contenido fuera idéntico. No se modificó el contenido de ningún archivo original.
- El resto del proyecto incluye src/, include/, port/, config/, tools/, docs/, nx/ y las licencias. La variante solo nx no contiene el árbol de juego necesario para compilar.
- El ejecutable original R7 está en `atmosphere/contents/017DF99724620000/exefs.nsp`; SHA256 `e4c67f34ef5480a8bf18393bcba58cde9662f6a67a59bd1ab2d24c22ce5f6a9e` coincide con el LEEME original.
- `logs/r7-build.log` es el registro original de R7. El log reporta R7-OK, 685 correspondencias y ELF32 ARM con cero símbolos indefinidos al enlace final.
- IMPORTANTE: los artefactos `nx/out/` (incluidos ELF, NSO, NSP, archivos .a, logs, cache y SHA256SUMS) son históricos de ARM32 experimental, excepto `nx/out/RoadRage-NX.json` que fue recuperado de R7. El manifiesto histórico SHA256SUMS no corresponde al JSON actualizado. No uses `nx/out/RoadRage-NX.nsp` como R7. Los archivos reemplazados están en `recuperacion/version_anterior/` para comparar.
- No se incluyó `orig/GSPP69/sys/main.dol` ni los datos originales del disco; son insumos locales que debe aportar el usuario. `nx/out/local/`, los árboles de dependencias y los archivos generados de ABI, datos PAL y PIC no están en los paquetes originales. Se deben regenerar según `nx/README.md`, `nx/EXEFS.md` y los scripts, en un árbol limpio. No se ejecutó una recompilación de esta recuperación.

## Continuidad en Claude

El objetivo es continuar el port nativo ARM32 de The Simpsons Road Rage PAL GSPP69, con deko3d y libnx32, sin migrar a AArch64, OpenGL ni Vulkan. Preservar la decompilación y Pure3D/Radcore/Scrooby/PDDI. Revisar el manifiesto `PROCEDENCIA_SHA256.csv`, las licencias y `logs/r7-build.log` antes de editar. No declarar que los archivos de la versión anterior son idénticos a R7. Reproducir primero el enlace con el DOL legítimo del usuario; guardar los binarios y registros con la revisión y no sobrescribir R7 original.

Prueba reportada en Nintendo Switch OLED, firmware 23.5.0 / Atmosphère 1.12.3 / sysMMC. R7 arranca y llega al procesamiento de radlogo.h4m; las cinemáticas no tienen sonido y el juego se cierra. El log reporta `audout started stereo 48000`, `AX queued=600 peak=0`, cabecera H4M 640x528, 103 frames de vídeo y 103 de audio, estéreo 44100 Hz, retorno de primera decodificación de audio y de vídeo y último registro `record type=0 format=2 size=1768 frame=1764`. No hay todavía diagnóstico definitivo. Investigar el manejo de ese registro, límites y memoria del decodificador, transición del reproductor y origen del silencio AX por separado; no introducir stubs silenciosos ni afirmar que se corrigió sin hardware. Los ~60 FPS del arranque no prueban el rendimiento en carrera.

Fuentes originales: ZIP experimental y ZIP R7 entregados por el usuario. Registro de conversación: https://chatgpt.com/s/cx_6b22c03d7e3c819187c47d3cea805749
