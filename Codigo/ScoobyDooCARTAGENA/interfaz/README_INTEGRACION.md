# Integracion de interfaz y logica

La ventana es propietaria del controlador mediante QObject. La escena observa exclusivamente el estado del controlador, consulta las casillas visibles y dibuja en orden de profundidad. El temporizador de simulacion se detiene al pausar. El temporizador visual solo se activa durante la partida o una transicion. Los controles se traducen a EstadoDeTeclado y las reglas permanecen en logica/.

Los cinco bancos y los mapas se mantienen en recursos.qrc. Los diez sonidos existentes se incorporan desde interfaz-sonido. El paquete grafico aprobado se incorpora mediante recursos_graficos.qrc separado; no se reemplaza recursos.qrc. La vista carga los nueve atlas y recorta una sola vez los cuadros de 96 x 96 con anclaje (48,88). Mientras no se incorpore el paquete de PNG, hay marcadores provisionales. Las texturas, anclajes y rutas no deben cambiarse sin revisar los recursos aprobados.

Controles: WASD, Espacio, E, Tab y Escape. La libreta pausa la simulacion. Los acertijos reciben y descartan respuestas por senales del controlador.

Pendientes: incorporar los archivos graficos binarios aprobados, verificar la posicion y escala de la decoracion, validar la jugabilidad completa y medir el rendimiento en Release. No se han medido aun 60 FPS.

## Incorporacion de graficos aprobados

Desde la raiz del repositorio, en la rama integracion-final:

    py Codigo/ScoobyDooCARTAGENA/utilidades/importar_recursos_graficos.py "ruta/al/Recursos_graficos_integracion_final.zip"

El importador verifica SHA-256, manifiesto, dimensiones, anclajes y cantidad de cuadros, y rechaza sobrescribir recursos distintos. Requiere Python 3.9 o posterior. Solo incorpora las imagenes y su QRC separado; no altera mapas, bancos ni audio. Para la entrega definitiva, configurar CMake con -DEXIGIR_RECURSOS_GRAFICOS=ON -DCMAKE_BUILD_TYPE=Release. La prueba de interfaz comprueba que se carguen los nueve atlas y las texturas de la escena cuando el QRC grafico este presente.

## Importacion desde GitHub sin instalar Python

En la rama integracion-final, subir el archivo Recursos_graficos_integracion_final.zip sin descomprimirlo y con ese nombre en la raiz del repositorio. El workflow Importar graficos aprobados valida la huella y los recursos, compila en Release con graficos obligatorios, ejecuta las pruebas de interfaz y, solo si todo sale bien, registra las imagenes y el QRC en la misma rama y retira el ZIP del arbol de trabajo. No modifica principal. Si falla, conserva el ZIP para diagnosticar el fallo. No requiere claves personales.

## Guia del jugador
Panel de objetivo, instruccion y progreso visible durante el juego. Los indicadores señalan interlocutores conocidos, la lampara, el almacen y la trampa deducida. No revelan al culpable, las respuestas correctas ni las posiciones exactas de las evidencias ocultas. El lector de ayuda F1 pausa y reanuda la partida. La guia consulta estados existentes; no cambia reglas, fisicas ni azar. La ventana actualiza texto ante eventos y cambios de recursos, sin temporizador adicional.
