# RoadRage-NX R20 (PAL GSPP69)

Base: R19, verificada en consola (60 FPS en carrera a 720p portátil, sin cambios visuales).

## Cambios
- Audio con menos retardo: bloques de 5 ms (el tamaño de trama AX de GameCube), 4 en cola = 20 ms
  (antes 4 x 10 ms = 40 ms). env.txt: `PORT_AUDIO_MS=10` vuelve al tamaño anterior;
  `PORT_AUDIO_BLOCKS=n` (2-8) cambia la cola. El log indica `[R20] audio thread ... ms queued`.
  Si se oyen chasquidos o cortes: `PORT_AUDIO_BLOCKS=6`.
- Joy-Con individuales en horizontal (riel hacia arriba): botones girados como en un mando completo
  (izquierdo: abajo=A, izquierda=B, derecha=X, arriba=Y, - = START; derecho: X=A, A=B, Y=X, B=Y,
  + = START; SL/SR = gatillos L/R). El log indica `[R20] pad N style 0x...` al conectar.

No probado aún en consola.
