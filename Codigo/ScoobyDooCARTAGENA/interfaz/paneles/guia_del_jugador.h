#ifndef GUIA_DEL_JUGADOR_H
#define GUIA_DEL_JUGADOR_H

#include <QString>
#include "herramientas/tipos_espaciales.h"

class ControladorDelJuego;

enum class TipoObjetivoDeGuia : uint8_t { Ninguno, Personaje, Lampara, Almacen, Trampa };

struct ObjetivoDeGuia {
    TipoObjetivoDeGuia tipo = TipoObjetivoDeGuia::Ninguno;
    QString clave;
    QString rotulo;
    CoordenadaCasilla casilla{-1,-1};
};

struct EstadoDeGuia {
    QString titulo;
    QString instruccion;
    QString progreso;
    ObjetivoDeGuia objetivo;
};

class GuiaDelJugador final {
public:
    static EstadoDeGuia consultarEstado(const ControladorDelJuego& controlador);
    static QString textoDeAyuda();
};

#endif
