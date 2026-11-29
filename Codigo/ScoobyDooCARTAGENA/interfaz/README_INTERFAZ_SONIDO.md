# Sonido

Siete efectos PCM y tres bucles musicales originales sintetizados para este proyecto, sin muestras ni melodías de terceros. Se ofrecen bajo CC0 1.0 en la medida aplicable. Audio mono, 16 kHz, 16 bits. Los archivos son provisionales de ambientación y deben escucharse antes de la entrega.

GestorDeSonido precarga siete QSoundEffect una vez, usa un QMediaPlayer y una salida de audio reutilizables, no reinicia música al recibir la misma clave y evita superponer un efecto consigo mismo. Los objetos Qt tienen dueño por jerarquía de padres. Las búsquedas de efectos por clave tienen coste promedio constante. El volumen solo se aplica cuando cambia.

La demostración conecta el menú y exploración con música, el botón de temblor con explosión y el botón de acertijo con redoble. No hay eventos reales de partida conectados aún. La firma cambiarMusicaSegunEtapa queda pendiente porque EtapaDelJuego todavía no existe en la lógica de esta rama. No se afirma que el audio funcione en Windows hasta probarlo allí.
