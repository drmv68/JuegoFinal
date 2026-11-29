# Interfaz base

Primer incremento independiente de la interfaz, basado en la guía de la rama interfaz.

- ProyeccionIsometrica: transformación plana/isométrica y su inversa; rombos de 64 × 32.
- AnimadorDeSprites: carga y caché de hojas, recorte por regiones, consulta por tiempo, sprint.
- VentanaPrincipal: pila de pantallas y señales de entrada, pausa, libreta y solicitud de guardado.

La cuadrícula que aparece al iniciar es exclusivamente una vista técnica, no un nivel. No se implementan reglas de juego en la interfaz. La entrada de partida está deshabilitada hasta conectar el controlador. No hay sprites registrados ni persistencia todavía.

## Comprobación manual

Abrir CMakeLists.txt en Qt Creator con un kit de Qt 6 que incluya Widgets y Multimedia, configurar un directorio de compilación nuevo, compilar y ejecutar. Debe aparecer una ventana con una cuadrícula isométrica de 8 × 8 y el botón Salir. La lógica ya está integrada en el repositorio; su conexión con la ventana se realizará en un incremento posterior.
