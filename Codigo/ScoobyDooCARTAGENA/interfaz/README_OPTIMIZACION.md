# Optimización de la interfaz

Referencia: guía de construcción, páginas 26–31 y 35. Este incremento conserva la demostración y no modifica lógica.

- Terreno: una pasada por casillas candidatas (máximo 19 × 15 = 285), frente a dos pasadas anteriores. Se emplean cuatro vértices en almacenamiento automático y un recorte reutilizable. El velo se dibuja en la misma pasada. No se afirma que Qt internamente no asigne memoria.
- Profundidad: se conserva una instantánea de presentación hasta que exista el controlador. Se filtran los elementos visibles antes de ordenarlos; el vector de índices reserva capacidad al recibir datos y se reutiliza. Coste O(n + v log v) por repintado para n elementos y v visibles; antes se ordenaban n en cada recepción. No implica una mejora de tiempo en todos los escenarios: medir en Release.
- Panel: comparar valores numéricos antes de formatear etiquetas. Cuatro formatos evitados si nada cambia; las barras conservan su comprobación.
- Proyección: añadir CoordenadaEnPantalla y los nombres de conversión establecidos. convertirCasillaAPantalla queda pendiente del tipo compartido de mapa.
- Prueba automática en Release: compilación y arranque sin pantalla. No mide FPS ni valida visualmente el juego. Pendientes contrato real con el controlador, pruebas de interacción y mediciones.

El mapa y los personajes de prueba no son contenido final. Los recursos originales no se modificaron.
