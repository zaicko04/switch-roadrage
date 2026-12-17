# RoadRage-NX R24 (PAL GSPP69)

Incluye R20-R23.
- Joy-Con en horizontal: se desconectaban al empezar el juego. El modo horizontal se fijaba antes
  de activar los mandos, y la activación lo devolvía a vertical. Ahora se fija después.
- Menús: el fondo de cielo y edificios es una "tarjeta" 3D del tamaño exacto 4:3; al ensanchar la
  vista quedaba negro a los lados (fotos de consola en docs/). Ahora esa tarjeta se amplía hasta
  llenar la pantalla sin deformarse (se recorta un poco arriba y abajo); el resto de la escena 3D
  (calle, coches) sigue ensanchándose.
- Cinemáticas y pantalla de título: a pantalla completa por defecto (`crop`, recortadas arriba y
  abajo). `PORT_MOVIE_ASPECT=4:3` o `stretch` en env.txt para cambiarlo.
No probado aún en consola.
