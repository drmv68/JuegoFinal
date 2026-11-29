#ifndef PROYECCION_ISOMETRICA_H
#define PROYECCION_ISOMETRICA_H

#include <QPointF>
#include <QPolygonF>

struct CoordenadaEnPantalla {
    double pixelX;
    double pixelY;
};

class ProyeccionIsometrica final {
public:
    static constexpr double anchoDelRomboEnPixeles = 64.0;
    static constexpr double altoDelRomboEnPixeles = 32.0;
    static constexpr double anchoDeCasillaEnPixeles = anchoDelRomboEnPixeles;
    static constexpr double altoDeCasillaEnPixeles = altoDelRomboEnPixeles;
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

    inline CoordenadaEnPantalla convertirLogicaAPantalla(double posicionLogicaX,
            double posicionLogicaY, double alturaZ = alturaDelSuelo) const {
        const QPointF pixel = proyectar(posicionLogicaX, posicionLogicaY, alturaZ);
        return {pixel.x(), pixel.y()};
    }

    inline QPointF convertirPantallaALogica(double pixelX, double pixelY) const {
        return desproyectar(QPointF(pixelX, pixelY));
    }

    QPolygonF obtenerRomboDeCasilla(int columna, int fila) const;

private:
    QPointF origenEnPixeles;
};

#endif
