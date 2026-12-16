Versión anterior. Para compilar y probar la versión actual, consultar [EXEFS.md](EXEFS.md).

# RoadRage-NX · enlace de desarrollo

El juego todavía no arranca. No se ha generado un NRO ni un ExeFS del juego. Los binarios triangle y checker siguen siendo pruebas independientes de deko3d. Ver PRUEBA.md para esas pruebas. No instalar los NSP como títulos.

## Reproducción

En un host Linux x86-64 con Docker, Python y binutils, completar la preparación del motor y del DOL propio descrita en README.md, FOTOGRAMAS.md y ENLACE.md hasta gx.sh. Conservar el mismo directorio REFS. Desde la raíz ejecutar en orden

    bash nx/deps.sh
    bash nx/run 'bash nx/pic.sh && bash nx/codecs.sh && bash nx/services.sh'
    python3 nx/resolve.py
    bash nx/run 'bash nx/link.sh'
    python3 nx/check_link.py
    bash nx/test_services.sh
    bash nx/test_mesh.sh
    bash nx/test_gx.sh
    python3 nx/verify.py
    bash nx/run 'bash nx/game_link.sh' > nx/out/game-link.log 2>&1

El último comando devuelve error. Después ejecutar por separado

    python3 nx/audit.py
    (cd nx/out && sha256sum -c SHA256SUMS)

Las sumas corresponden al paquete distribuido. El archivo out/unresolved.tsv muestra los 102 nombres distintos reportados por ld. El objeto parcial aún tiene 124 referencias fuertes y 14 débiles. Tres nombres C++ adicionales del parcial no aparecen en ese diagnóstico final. Quedan métodos de vehículos, menús, física y Pure3D, entre otros. El intento de generar referencias PPC con wibo 1.0.3 y MWCC 1.2.5 terminó por fallo de segmentación. No se usaron sus resultados para resolver nombres.

## Cambios y límites

FreeType 2.13.3, libpng 1.6.44 y zlib 1.3.1 se compilan para ARM32. Los adaptadores conservan los indicadores de mando GameCube. Partes de este software utilizan FreeType Project (www.freetype.org). Consultar licenses/FTL.TXT y los avisos de cada biblioteca en licenses. No se redistribuyen el DOL ni las tablas extraídas.

Se recompilaron con -fPIC módulos de newlib, libsysbase y libm que requerían modificar páginas de solo lectura. El error de reubicación desapareció del enlace estricto. Para auditar el mapa se produjo por separado un ELF inválido con --noinhibit-exec, excluido del ZIP. audit.py admite como argumento opcional la ruta a ese ELF. Se comprobaron 18 495 reubicaciones activas en memoria escribible. Las 75 entradas R_ARM_NONE no realizan escrituras. Repetir la auditoría cuando se resuelvan los símbolos.

check_link.py comprobó 587 direcciones, 59 tamaños de datos, 1575 referencias a cadenas y cuatro punteros de recursos. La igualdad de direcciones no garantiza la compatibilidad de llamadas. Los nueve adaptadores de destructores usan el destructor completo y liberan con delete global solo con bandera positiva. El ensayo de host usa un destructor de prueba para verificar esa decisión. No se ha comprobado el asignador durante una partida.

Consultar out/regression.log para pruebas de host y verificaciones estáticas. Falta ejecutar en Switch OLED desde la inicialización hasta la carrera, incluidas cinemáticas, sonido y guardado. No hay mediciones de rendimiento en consola.
