# RoadRage-NX R22 (PAL GSPP69)

Incluye R20 (audio, Joy-Con) y R21 (menús 16:9; ver LEEME-R21.md).

Corrige el cierre al arrancar con Joy-Con separados en horizontal (R20 crash.log):
el port configuraba los mandos en la primera lectura del juego; al cambiar a horizontal la consola
reconectaba los Joy-Con, el juego no encontraba mando en su comprobación de arranque y el mensaje
"conecta un mando" (que se dibuja antes de cargar las fuentes) cerraba el juego.
- Los mandos se configuran al inicio del programa, antes de que el juego los lea.
- Si no hay mando al arrancar, el juego espera sin ese mensaje (log: `[R22] no controller connected`).

No probado aún en consola.
