#ifndef TECLADO_H
#define TECLADO_H

struct EstadoDeTeclado {
    bool arriba = false;
    bool abajo = false;
    bool izquierda = false;
    bool derecha = false;
    bool correrActivo = false;
    bool interactuarPresionado = false;
    bool interactuarRecienPulsado = false;
};

#endif
