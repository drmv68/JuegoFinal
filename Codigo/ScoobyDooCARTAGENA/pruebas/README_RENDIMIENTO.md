# Medicion de rendimiento

Se mide la compilacion Release con recursos graficos obligatorios y semilla 12345. Se generan capturas del menu, del tutorial y de los escenarios diurnos y nocturnos del nivel 2 para las cuatro dificultades. No se alteran las reglas del juego.

Cada escenario tiene 30 cuadros de calentamiento y 240 cuadros medidos con un paso fijo de 1/60 s. El temporizador automatico se detiene durante esa parte. Se mide el costo de la logica y del renderizado completo de la ventana en un QImage reutilizado, y se reporta media, percentil 95, maximo y cuadros por encima del presupuesto de 16,67 ms.

Una segunda medicion de dos segundos deja activos los temporizadores normales y cuenta los repintados de la escena por segundo. /usr/bin/time registra el pico de memoria residente del proceso completo de prueba. Las capturas y los CSV se publican como artefactos de GitHub Actions.

Limitaciones: el entorno offscreen de Linux no mide sincronizacion vertical, monitor, GPU de Windows ni la latencia de entrada real. Los repintados por segundo no son FPS presentados en pantalla. La memoria incluye Qt y el ejecutable de pruebas. Para certificar el objetivo de 60 FPS se necesita repetir la medicion en un equipo Windows y probar una partida completa. No se impone un umbral de velocidad a los runners compartidos.
