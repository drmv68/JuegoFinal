#include "animador_de_sprites.h"
#include <cmath>

bool AnimadorDeSprites::precargarAnimacion(const QString& clave, const QString& rutaDeHoja,
                                          const QVector<QRect>& regionesDeCuadros,
                                          double segundosPorCuadro)
{
    if (clave.isEmpty() || rutaDeHoja.isEmpty() || regionesDeCuadros.isEmpty()
        || !std::isfinite(segundosPorCuadro) || segundosPorCuadro <= 0.0)
        return false;

    auto hoja = hojasPrecargadas.constFind(rutaDeHoja);
    if (hoja == hojasPrecargadas.cend()) {
        QPixmap imagen(rutaDeHoja);
        if (imagen.isNull())
            return false;
        hojasPrecargadas.insert(rutaDeHoja, imagen);
        hoja = hojasPrecargadas.constFind(rutaDeHoja);
    }

    Animacion animacion;
    animacion.segundosPorCuadro = segundosPorCuadro;
    animacion.cuadros.reserve(regionesDeCuadros.size());

    for (const QRect& region : regionesDeCuadros) {
        if (!region.isValid() || !hoja.value().rect().contains(region))
            return false;
        animacion.cuadros.append(hoja.value().copy(region));
    }

    animaciones.insert(clave, animacion);
    return true;
}

bool AnimadorDeSprites::tieneAnimacion(const QString& clave) const
{
    return animaciones.contains(clave);
}

const QPixmap& AnimadorDeSprites::obtenerCuadro(const QString& clave, double tiempoAcumulado,
                                               bool sprintActivo) const
{
    const auto animacion = animaciones.constFind(clave);
    if (animacion == animaciones.cend() || animacion.value().cuadros.isEmpty()
        || !std::isfinite(tiempoAcumulado))
        return cuadroVacio;

    const auto& datos = animacion.value();
    const double duracion = datos.segundosPorCuadro
                            * (sprintActivo ? factorDuracionSprint : 1.0);
    const double duracionTotal = duracion * datos.cuadros.size();
    if (!std::isfinite(duracionTotal) || duracionTotal <= 0.0)
        return cuadroVacio;
    const double tiempoValido = tiempoAcumulado < 0.0 ? 0.0 : tiempoAcumulado;
    const auto indice = static_cast<qsizetype>(std::fmod(tiempoValido, duracionTotal) / duracion);
    return datos.cuadros.at(indice < datos.cuadros.size() ? indice : datos.cuadros.size() - 1);
}

void AnimadorDeSprites::eliminarAnimacion(const QString& clave)
{
    animaciones.remove(clave);
}

void AnimadorDeSprites::limpiarAnimaciones()
{
    animaciones.clear();
    hojasPrecargadas.clear();
}
