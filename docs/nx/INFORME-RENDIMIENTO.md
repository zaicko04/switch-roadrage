# Informe de rendimiento · RoadRage-NX

## Antes (medido en tu consola con R12; R13 no cambia nada de esto)

Datos de `boot.log`, en carrera a 1280×720 (modo portátil según tu configuración):

| Escena | FPS | Dibujos/fotograma | Vértices/fotograma | CPU del juego (ms) | Espera de imagen (`acquire`, ms) |
|---|---|---|---|---|---|
| Menú | 60 | 6-8 | <50 | 0,4-1,3 | 0,1-15 |
| Escena previa (NIS) | 30 | 170-250 | 2900-5000 | 2,4-3,7 | 29-30 |
| Carrera | 19-26 | 350-1090 | 64 000-198 000 | 9-18 | 26-44 |
| Zona de datos por fotograma | — | >6000 dibujos acumulados superaron el 50 % de 16 MB | — | — | — |

### Lectura

- Los FPS caen en múltiplos de la sincronización vertical (60 → 30 → 20): los fotogramas pierden su turno de presentación.
- La CPU del juego (9-18 ms) cabe en 16,7 ms casi siempre. El resto del tiempo se va en esperar a que la GPU libere la imagen. Con esos datos el cuello de botella más probable es la GPU, pero R12 no medía la GPU directamente.
- Causas candidatas en GPU, según el código (sin medir):
  1. Texturas lineales sin mipmaps: poca localidad de caché y lecturas dispersas a distancia (lo cambia R14).
  2. Shader de fragmentos genérico que interpreta hasta 3 etapas TEV en cada píxel con bucles y saltos (pendiente).
  3. Iluminación de 8 luces con saltos en el shader de vértices (pendiente).
- CPU: copiar todos los vértices de las mallas estáticas en cada dibujo (hasta ~8 MB por fotograma) cuesta tiempo de CPU y ancho de banda (pendiente: mallas residentes).

## Después (R14)

**Sin medir.** R14 añade la medición directa de GPU (`GPU avg/max` en las líneas `[time]`) e introduce las texturas en mosaico con mipmaps, que se pueden desactivar con `PORT_TILED=0` para comparar en la misma consola. Las cifras de "después" se completarán con tus dos `boot.log` (ver LEEME-R14.md). Hasta entonces no se declara ninguna mejora.
