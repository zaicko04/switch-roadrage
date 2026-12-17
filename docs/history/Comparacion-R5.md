# RoadRage-NX R5 · revisión comparativa

La consola del usuario presentó el triángulo R2 y el tablero animado R3. El registro R4 llegó al intérprete tras comprobar always.rcf. La revisión R5 descrita aquí se ejecutó en Linux sobre el ELF ARM32 y con pruebas de CPU. El resultado de R5 en consola está pendiente.

## Riesgos por orden de prueba

1. **Scripts.** Las ocho claves de Radcore y el puntero de resolución de Scrooby comparten las direcciones esperadas. Las 685 correspondencias coinciden tanto en el objeto parcial como en el ELF final. Entre 222 anotaciones de datos de 439 unidades no encontré otra dirección exacta que coincida con los 51 registros restaurados. El análisis no detecta globales sin anotar, desplazamientos internos ni incompatibilidades de tipos. El adaptador port/src/sdk/radcore_invoke.cpp admite hasta seis parámetros. Falta observar qué métodos solicita el disco real.
2. **Texturas.** src/pure3d/tTexture.cpp lee el número de niveles, tImageHandler.cpp lo transmite y port/src/pddi/gcTexture.cpp admite hasta seis niveles totales. En nx/draw.c la condición de creación rechaza desde dos. La prueba extrae esa condición y la evalúa con una textura RGBA8 de 256 × 256. No se ejecutó una subida de GPU. En R5 el rechazo llama a abort. El tablero R3 solo usa un nivel. Para cadenas completas conviene conservar la ruta lineal de un nivel y usar imágenes en bloques con carga por nivel y memoria temporal protegida por la señal de finalización. Validar con colores distintos por nivel y reducción gradual.
3. **Materiales.** Las pruebas de nx_params reproducen el rechazo de niebla, iluminación de canal raster y segundo canal. nx/draw.c aborta al recibir esos errores. nx/gx_output.c también rechaza mezcla lógica. Falta saber cuál aparece primero en una partida. Comparar con port/src/vita/gfx_gxm.c para niebla lineal y comprobar alfa antes y después. Mantener visibles los errores.
4. **Carga de GPU.** nx/present.inc espera por imagen antes de reutilizar los dos bancos. nx/draw.c retiene las texturas y evita sobrescribir las que siguen en uso. El límite de 4 MiB por banco incluye datos de dibujo y tablas. Un lote de 65 536 vértices ya usa 2 883 584 bytes antes de índices y uniformes. Hay 2048 combinaciones de textura y muestreo por banco y 512 KiB de comandos por imagen. Medir máximos, esperas y desbordamientos antes de cambiar el número de bancos. Los tiempos de CPU actuales no miden duración GPU.

## Referencias contrastadas

Las nueve revisiones están en refs.lock. Se consultaron código y documentación de forma selectiva. No se ejecutaron los otros juegos.

| Proyecto y archivo | Comparación y decisión |
|---|---|
| LM-NX · docs/HowToDeko3d.md §§1–3, 8 | R2 y R3 separan presentación y texturas. Falta lectura de color y profundidad tras completar la GPU. nx/shaders.sh incluye etapa, fuente y compilador en la clave. La caché reside en el equipo de compilación. |
| SwitchWaker · switch/deko/memory.cpp y docs/DEKO3D_MIGRATION_PLAN.md | También retira recursos por fotograma. Comparar su reutilización de samplers con la tabla de R5 que se reinicia por banco. |
| MKDD-NX · docs/DEKO3D_MIGRATION.md, líneas 64–69 y 96 | Tres bancos con crecimiento y mipmaps para reducir parpadeo a distancia. R5 tiene dos bancos fijos. Sus tiempos no se extrapolan a Road Rage. |
| MP2-NX · docs/deko3d-phase1-design.md | Separa conversión de estado y generación DKSH. R5 empaqueta parámetros TEV en 512 bytes con un par de shaders PDDI. Falta cobertura de estados. |
| Aurora · lib/gfx/pipeline_cache.cpp | Mantiene identificadores, versión de configuración y compilaciones pendientes. R5 integra DKSH al compilar. Si se agregan variantes hay que versionar también la disposición de uniformes. |
| libnx32 · nx/source/services/applet.c y apm.c | Las aplicaciones solicitan apm antes de appletOE. El paquete R5 mantiene el permiso que funcionó en R2. |
| deko3d · source/dk_image.cpp, líneas 406–411, e include/deko3d.h | El formato pitch-linear exige un solo nivel y el sampler predeterminado desactiva el filtrado entre niveles. Quitar la comprobación de R5 sería insuficiente. |
| vita2hos · vita2hos.json | Coincide el proceso de 32 bits con address_space_type 0. El motor ARM se enlaza directamente. |
| Xenosphere · README.md, líneas 130–132 | Los mapas especiales se seleccionan mediante prefijos del proceso. RoadRage-NX no los solicita. Sin evidencia de que se necesite cambiar Atmosphère. |

## Reproducción

Desde la raíz del proyecto R5 con las referencias disponibles, ejecutar python3 nx/audit_r5.py y python3 nx/probe_limits.py. El primero necesita los objetos locales y el ELF generados al compilar. El segundo usa GCC y las cabeceras de deko3d en REFS. Los archivos de registro incluyen los resultados anteriores de verificación y las pruebas de límites. Esta revisión no modifica el ejecutable de la consola.
