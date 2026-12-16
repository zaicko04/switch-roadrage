# RoadRage-NX · fotogramas dinámicos

Esta revisión sustituye la descripción de la prueba estática de PRUEBA.md. Los binarios son diagnósticos ExeFS ARM32. No instalar como títulos. No contienen el juego. La revisión no está probada en Switch OLED ni en otra consola. El identificador del NPDM es de ejemplo. Para una prueba controlada con forwarder propio, consultar README.md y reconstruir con su identificador. No se necesita la ROM para estos diagnósticos.

## Resultado previsto en checker

Un tablero de cuadros amarillos y turquesas se desplaza horizontalmente. Cada 180 fotogramas el fondo azul alterna entre 4:3 con franjas negras laterales y 16:9. El botón + solicita la salida. Se elige 1280 × 720 o 1920 × 1080 al arrancar. No hay cambio de tamaño en caliente. El triángulo de control sigue disponible en triangle.nsp.

## Implementación

- Cada imagen de la cadena tiene profundidad y stencil Z24S8, 512 KiB para comandos y 4 MiB para datos y descriptores. La CPU espera la señal de finalización del banco que se va a reutilizar. La prueba sólo espera el reposo de la cola al salir.
- Se comparten hasta 2048 combinaciones de almacenamiento y muestreador por banco. Las referencias se liberan al recuperar el banco. Una nueva carga completa desde la primera fila crea otro almacenamiento si el anterior sigue en uso. Sólo se admite RGBA8 de un nivel.
- Las tareas diferidas se ejecutan en orden en el mismo hilo antes de consumir geometría. La reserva temporal de 16384 vértices se reinicia por fotograma. No se ha probado ejecución multicore. Los contadores de llamadas y vértices y los tiempos CPU de adquisición y envío están disponibles mediante la interfaz del motor. La memoria consultada es la disponible para el proceso. No hay medición de tiempo GPU ni menú de diagnóstico.
- Se conservan los límites de iluminación, niebla y etapas TEV descritos en PRUEBA.md. La ruta de dibujo aborta ante estados incompatibles. La resolución de símbolos no certifica soporte de todos los materiales.

## Repetir las pruebas

Usar las instrucciones de compilación de README.md con un directorio REFS limpio. A continuación, desde la raíz y con la copia PAL local:

    python3 nx/pal.py /ruta/main.dol
    bash nx/run 'bash nx/gx.sh'
    bash nx/test_mesh.sh
    bash nx/test_gx.sh
    python3 nx/verify.py

Los resultados actuales están en nx/out/final-frame.log y nx/out/frame-tests.log. El aviso de índice inválido corresponde al test negativo. out/required.txt y out/provided.txt identifican las 26 funciones gfx_ requeridas por este conjunto de objetos. El enlace reubicable de los cuatro módulos PDDI y el de todo el archivo estático pasan sin referencias gfx_ pendientes. out/whole_pending.txt enumera 1076 referencias externas antes del enlace final, incluidas 712 fn_ y 59 lbl_. Se necesitan los alias y datos de GameCube, la capa de plataforma, los módulos SDK y bibliotecas de destino. Los vídeos, el audio, el guardado, los menús y las carreras no se han probado. Los resultados anteriores se conservan como historial.
