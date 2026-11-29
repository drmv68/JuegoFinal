#ifndef PROYECCION_ISOMETRICA_H
#define PROYECCION_ISOMETRICA_H

#include <QPointF>
#include <QPolygonF>

class ProyeccionIsometrica final {
public:
    static constexpr double anchoDeCasillaEnPixeles = 64.0;
    static constexpr double altoDeCasillaEnPixeles = 32.0;
    static constexpr double mitadDeCasilla = 0.5;
    static constexpr double alturaDelSuelo = 0.0;

    explicit ProyeccionIsometrica(const QPointF& origen = QPointF()) : origenEnPixeles(origen) {}

    void establecerOrigen(const QPointF& origen) { origenEnPixeles = origen; }
    QPointF obtenerOrigen() const { return origenEnPixeles; }

    inline QPointF proyectar(double posicionX, double posicionY,
                             double alturaZ = alturaDelSuelo) const {
        return origenEnPixeles + QPointF(
            (posicionX - posicionY) * anchoDeCasillaEnPixeles * mitadDeCasilla,
            (posicionX + posicionY) * altoDeCasillaEnPixeles * mitadDeCasilla
            - alturaZ * altoDeCasillaEnPixeles);
    }

    inline QPointF desproyectar(const QPointF& pixel,
                                double alturaZ = alturaDelSuelo) const {
        const QPointF desplazamiento = pixel - origenEnPixeles;
        const double diferencia = desplazamiento.x() / (anchoDeCasillaEnPixeles * mitadDeCasilla);
        const double suma = (desplazamiento.y() + alturaZ * altoDeCasillaEnPixeles)
                            / (altoDeCasillaEnPixeles * mitadDeCasilla);
        return QPointF((suma + diferencia) * mitadDeCasilla,
                       (suma - diferencia) * mitadDeCasilla);
    }

    QPolygonF obtenerRomboDeCasilla(int columna, int fila) const;

private:
    QPointF origenEnPixeles;
};

#endif
