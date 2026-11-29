#ifndef TEMBLOR_Y_TRANSICIONES_H
#define TEMBLOR_Y_TRANSICIONES_H
#include <QPointF>
#include <QElapsedTimer>

class TemblorYTransiciones final {
public:
    static constexpr double duracionDeTemblor = 0.35;
    static constexpr double duracionDeTransicion = 0.4;
    void iniciarTemblor();
    void iniciarTransicion();
    QPointF obtenerDesplazamiento() const;
    double obtenerOscurecimiento() const;
    bool hayEfectosActivos() const;
private:
    QElapsedTimer relojDeTemblor;
    QElapsedTimer relojDeTransicion;
};
#endif
