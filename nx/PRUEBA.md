# RoadRage-NX · dibujo con textura

El archivo nx/out/checker.nsp es un ExeFS de diagnóstico ARM32. No contiene el juego. No instalar con un gestor de títulos. Para la prueba con un forwarder de desarrollo dedicado, seguir README.md y elegir checker.nsp en lugar de triangle.nsp tras reconstruir para el identificador propio. No se requiere modificar la consola para revisar los resultados de compilación.

La escena prevista es un tablero de 8 por 8 cuadros turquesa y amarillos sobre fondo azul. El botón + solicita salir. La resolución se escoge al arrancar. No se ha observado esta escena en Switch. El triángulo anterior sirve para separar problemas de presentación de problemas de textura.

## Qué se comprobó

- draw.c carga una textura RGBA8 por filas, enlaza dos descriptores de textura y registra un cuadrilátero indexado con la interfaz de port/gfx.h. El programa de prueba genera sus propios vértices. Solo se ha comprobado la compilación y el enlace.
- La prueba independiente de enlace parcial en gx.sh sí incluye el gx_state.cpp aportado. Quedan 16 símbolos gfx_ pendientes en ese conjunto. Consultar out/draw-link.log y out/draw-pending.txt. La biblioteca PAL local no se redistribuye.
- params.c empaqueta 512 bytes de parámetros. pddi.vert y pddi.frag usan un shader común configurable de una a tres etapas TEV. UAM generó ambos DKSH. Los tests de CPU comprueban el empaquetado, no el resultado de ejecutar GLSL.
- El primer enlace detectó dos reubicaciones de solo lectura de ef_sqrt.o. pic.sh recompila ese objeto de libm con PIC. La versión final conserva la comprobación del enlazador. Ver out/checker-first.log, out/checker.log y out/verify-next.log.

## Límites

La grabación de prueba usa una reserva de 1 MiB y 128 descriptores para hasta 64 dibujos, sujeta al espacio del búfer de comandos. La lista es inmutable y se reutiliza hasta esperar el fin de la cola. Las texturas tienen un nivel y pitch alineado a 64 bytes. No escribir ni destruir recursos mientras estén en uso. La grabación todavía no gestiona frames dinámicos, mallas persistentes, luces, niebla ni un segundo canal raster. La escena no tiene adjunto de profundidad y usa el test de profundidad desactivado. Los estados fuera del subconjunto implementado provocan errores explícitos. No se ha medido rendimiento.

Ejecutar la secuencia de README.md desde la raíz con REFS exportado. nx/build.sh produce ambas pruebas. nx/gx.sh necesita los objetos de checker además de la biblioteca y tablas locales. Para validar después de la compilación:

    python3 nx/verify.py
    bash nx/test_gx.sh

## Prueba con mallas

checker ahora crea una malla indexada mediante gfx_mesh_create y graba gfx_draw_mesh. mesh.c conserva la geometría en CPU y gfx_draw la copia al bloque de grabación. Todavía falta almacenamiento persistente de mallas en GPU. bash nx/test_mesh.sh comprueba en Linux las copias, los índices, las posiciones y normales dinámicas, la matriz compartida y el descarte de caras con ASan y UBSan. La prueba intercepta gfx_draw para inspeccionar los argumentos. El mensaje de geometría inválida es la prueba negativa intencionada. El enlace parcial actual deja ocho funciones gfx_ pendientes según out/mesh.log. out/draw-link.log corresponde a la fase anterior. La presentación en Switch sigue sin probarse.
