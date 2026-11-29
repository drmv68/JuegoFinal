#include "proyeccion_isometrica.h"

QPolygonF ProyeccionIsometrica::obtenerRomboDeCasilla(int columna, int fila) const
{
    constexpr int siguienteCasilla = 1;
    QPolygonF rombo;
    rombo << proyectar(columna, fila)
          << proyectar(columna + siguienteCasilla, fila)
          << proyectar(columna + siguienteCasilla, fila + siguienteCasilla)
          << proyectar(columna, fila + siguienteCasilla);
    return rombo;
}
