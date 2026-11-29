#ifndef ANIMADOR_DE_SPRITES_H
#define ANIMADOR_DE_SPRITES_H

#include <QHash>
#include <QPixmap>
#include <QRect>
#include <QString>
#include <QVector>

class AnimadorDeSprites final {
public:
    static constexpr double duracionPredeterminadaDeCuadro = 0.12;
    static constexpr double factorDuracionSprint = 0.5;

    bool precargarAnimacion(const QString& clave, const QString& rutaDeHoja,
                            const QVector<QRect>& regionesDeCuadros,
                            double segundosPorCuadro = duracionPredeterminadaDeCuadro);
    bool tieneAnimacion(const QString& clave) const;
    const QPixmap& obtenerCuadro(const QString& clave, double tiempoAcumulado,
                                bool sprintActivo = false) const;
    void eliminarAnimacion(const QString& clave);
    void limpiarAnimaciones();

private:
    struct Animacion {
        QVector<QPixmap> cuadros;
        double segundosPorCuadro = duracionPredeterminadaDeCuadro;
    };

    QHash<QString, Animacion> animaciones;
    QHash<QString, QPixmap> hojasPrecargadas;
    QPixmap cuadroVacio;
};

#endif
