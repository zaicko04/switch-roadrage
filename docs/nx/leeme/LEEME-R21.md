# RoadRage-NX R21 (PAL GSPP69): menús en 16:9 (primera etapa)

Incluye R20 (audio 20 ms, Joy-Con individuales; ver LEEME-R20-audio-mandos.md).

Menús, carga, selección y resultados ahora llenan la pantalla ("ampliar"):
- Escenas 3D de los menús: más vista a los lados, sin deformar (como en carrera).
- Botones, textos, fotos e iconos: tamaño y forma originales, en su posición del diseño 4:3
  (centrados en la pantalla ancha).
- Barras de ancho completo: se estiran a lo ancho.
- Imágenes de pantalla completa (fondos, pantallas de carga, fundidos), `PORT_MENU_FILL` en env.txt:
  - `zoom` (por defecto): se amplían sin deformar; se recorta algo arriba y abajo.
  - `stretch`: se estiran a lo ancho (deforman un poco).
  - `4:3`: se quedan en 4:3 con bandas.
- `PORT_WIDESCREEN_MENUS=0`: menús como antes (4:3 con bandas).
El log indica `[R21] wide front end on, full-screen pictures: zoom`.

No probado aún en consola. Es la primera etapa: se ajustará pantalla por pantalla según lo que se vea.
