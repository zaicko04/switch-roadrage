Versión anterior. Para compilar y probar la versión actual, consultar [EXEFS.md](EXEFS.md).

# RoadRage-NX · integración ARM32 de servicios y datos PAL

El enlace ejecutable del juego falla. Los únicos ExeFS del ZIP son las pruebas gráficas anteriores. No instalar como títulos. No se incluye el disco, el DOL, los textos, las tablas PAL extraídas ni los objetos que los contienen. El archivo libservices.a es una biblioteca de desarrollo.

## Reproducción

Completar primero README.md y FOTOGRAMAS.md con la copia PAL propia, nx/gx.sh y el mismo REFS. Con GNU binutils y Python 3.10 o posterior en el host, desde la raíz:

    bash nx/deps.sh
    bash nx/run 'bash nx/pic.sh && bash nx/codecs.sh && bash nx/services.sh'
    python3 nx/resolve.py
    bash nx/run 'bash nx/link.sh'
    python3 nx/check_link.py
    bash nx/test_services.sh
    bash nx/run 'bash nx/game_link.sh'

El último comando muestra el fallo pendiente. No se utiliza una opción para permitir reubicaciones de texto ni se generan funciones vacías para forzar el enlace. Los módulos SDK heredados conservan limitaciones, entre ellas PADInit, PADReset, PADRecalibrate y VIConfigure sin efecto. Los diagnósticos del enlace parcial y final están en nx/out/link-final.log, check-link.log, linked_pending.txt y game-link.log.

## Evidencia

| Etapa | Referencias externas de nm |
|---|---:|
| Motor y PDDI | 1076 |
| Módulos SDK, plataforma y entrada | 973 |
| Alias y datos PAL | 402 |
| Bibliotecas de destino | 258 |

Son conjuntos sucesivos que pueden introducir dependencias nuevas. Quedan 244 referencias fuertes y 14 débiles. Algunas corresponden al script del enlazador. Esta cifra no es el número de errores ni una medida del porcentaje jugable. El enlace final informa de referencias sin resolver y reubicaciones dinámicas en segmentos de solo lectura.

resolve.py cruza las anotaciones de función del código con la lista PAL y nombres desmanglados. aliases.tsv conserva 512 decisiones. check_link.py comprueba direcciones de los símbolos ARM, sin certificar las firmas, la convención de llamada ni la identidad funcional. Para validarlas faltan las reubicaciones de los objetos de referencia de GameCube. Los 59 símbolos de datos tienen el tamaño previsto. Se contrastaron con el DOL 1575 referencias a cadenas de TextBible y cuatro punteros a recursos de GCNErrorScreen. Se excluyen de la entrega los datos reconstruidos localmente.

## Servicios

- La entrada comprueba longitud y CRC de always.rcf. Se prevé usar sdmc:/switch/RoadRage-NX/GSPP69/files y sdmc:/switch/RoadRage-NX/save. Nunca se ejecutó esta entrada en consola.
- Se mapearon hasta cuatro mandos completos. A, B, X e Y conservan la letra. + corresponde a START, R o − a Z, L o ZL a L y ZR a R. La vibración requiere hardware compatible.
- Audio estéreo AX de 32 a 48 kHz mediante interpolación lineal. Tres búferes de 10 ms. El futuro ExeFS del juego necesitará audout:u y permisos de almacenamiento adecuados. Los permisos de las pruebas gráficas no están preparados para ello.
- El decodificador HVQM4 compila y puede repartir luma y croma mediante un hilo auxiliar. El vídeo convierte YUV420 o YUY2 a RGBA8 en CPU. La carga por filas y la creación de textura en cada fotograma necesitan mediciones. El cierre de los hilos y servicios al salir del juego sigue pendiente.
- Pruebas de host con ASan y UBSan en test-services.log. Audio sintético, ejes, conversión de píxeles y orden de llamadas mediante interceptores de prueba. CARD escribió y leyó un bloque en procesos separados con directorio temporal y sin callbacks. No se probó una tarjeta SD, una cinemática completa, sonido real ni una carrera.
